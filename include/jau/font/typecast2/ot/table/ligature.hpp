/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright © 2023-2026 Gothel Software e.K.
 *
 * Author: David Schweinsberg <david.schweinsberg@gmail.com>
 * Copyright © 2004-2019 David Schweinsberg
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 * This Source Code Form is subject to the terms of the MIT or Apache-2.0 License.
 * - A copy of the MIT License can be obtained at https://opensource.org/license/mit/
 * - A copy of the Apache-2.0 License can be obtained at http://www.apache.org/licenses/LICENSE-2.0
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LIGATURE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LIGATURE_HPP_

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/font/typecast2/ot/table/coverage.hpp>
#include <jau/font/typecast2/ot/table/lookupsub.hpp>
#include <jau/io/byte_stream.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Ligature table of the ligature substitution subtable
     *
     * A ligature is defined by the ligature glyph to substitute to and the
     * sequence of component glyphs to substitute from.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#ligature-substitution-subtable
     */
    class Ligature final : public Validity<Ligature> {
      private:
        uint16_t m_ligGlyph;                 ///< LigatureGlyph, glyph ID of the ligature to substitute to
        uint16_t m_compCount;                ///< ComponentCount, total number of glyphs in the ligature, including the ligature glyph
        std::vector<uint16_t> m_components;  ///< ComponentGlyphIDs, glyph IDs of the components, excluding the ligature glyph

      public:
        Ligature() noexcept = default;

        Ligature(const Ligature &) = default;
        Ligature &operator=(const Ligature &) = default;
        Ligature(Ligature &&) noexcept = default;
        Ligature &operator=(Ligature &&) noexcept = default;

        /**
         * Creates a Ligature from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        Ligature(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_ligGlyph) ||
                !in.readU16(m_compCount))
            {
                invalidate();
                return;
            }
            if (m_compCount > 1u) {
                // ComponentCount includes the ligature glyph itself
                const size_t count = m_compCount - 1u;
                if(!reserve_noexcept(count, m_components)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t component;
                    if (!in.readU16(component)) {
                        invalidate();
                        return;
                    }
                    m_components.push_back(component);
                }
            } else {
                // a ligature requires at least two glyphs
                invalidate();
                return;
            }
            setValid();
        }

    protected:
        void invalidate_impl() noexcept override {
            m_ligGlyph = 0;
            m_compCount = 0;
            m_components.clear();
        }

    public:
        /// ComponentCount, total number of glyphs in the ligature, including the ligature glyph.
        constexpr uint16_t glyphCount() const noexcept { return m_compCount; }

        /// Returns the i-th glyph ID of the ligature, 0 if out of range.
        constexpr uint16_t glyphId(const size_t i) const noexcept {
            if (0u == i) {
                return m_ligGlyph;
            }
            const size_t j = i - 1u;
            return j < m_components.size() ? m_components[j] : 0u;
        }
    };

    /**
     * LigatureSet table of the ligature substitution subtable
     *
     * A ligature set defines the ligatures to substitute for one specific
     * component sequence, referenced via Offset16 array.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#ligature-substitution-subtable
     * @see Ligature
     */
    class LigatureSet final : public Validity<LigatureSet> {
      private:
        uint16_t m_ligatureCount;                 ///< Number of ligature records in this set
        std::vector<uint16_t> m_ligatureOffsets;  ///< Offset16 array to ligature records, from beginning of LigatureSet table
        std::vector<Ligature> m_ligatures;        ///< Ligature records

      public:
        LigatureSet() noexcept = default;

        LigatureSet(const LigatureSet &) = default;
        LigatureSet &operator=(const LigatureSet &) = default;
        LigatureSet(LigatureSet &&) noexcept = default;
        LigatureSet &operator=(LigatureSet &&) noexcept = default;

        /**
         * Creates a LigatureSet from binary encoding.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to LigatureSet table, from beginning of 'GSUB' table
         */
        LigatureSet(jau::io::ByteStream &in, const size_t offset) noexcept {
            // Ensure we're in the right place
            if (in.seek(offset) != offset || !in.readU16(m_ligatureCount)) {
                invalidate();
                return;
            }
            if (m_ligatureCount > 0u) {
                const size_t count = m_ligatureCount;
                if(!reserve_noexcept(count, m_ligatureOffsets, m_ligatures)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t ligatureOffset;
                    if (!in.readU16(ligatureOffset)) {
                        invalidate();
                        return;
                    }
                    m_ligatureOffsets.push_back(ligatureOffset);
                }
                for (size_t i = 0; i < count; ++i) {
                    const size_t ligatureOffset = offset + m_ligatureOffsets[i];
                    if (in.seek(ligatureOffset) != ligatureOffset) {
                        invalidate();
                        return;
                    }
                    Ligature ligature(in);
                    if (!ligature.isValid()) {
                        invalidate();
                        return;
                    }
                    m_ligatures.push_back(std::move(ligature));
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_ligatureCount = 0;
            m_ligatureOffsets.clear();
            m_ligatures.clear();
        }
      public:
        /// Number of ligature records in this set.
        constexpr uint16_t ligatureCount() const noexcept { return m_ligatureCount; }

        /// Offset16 array to ligature records, from beginning of LigatureSet table.
        constexpr const std::vector<uint16_t> &ligatureOffsets() const noexcept { return m_ligatureOffsets; }

        /// Ligature records.
        constexpr const std::vector<Ligature> &ligatures() const noexcept { return m_ligatures; }

        /// Returns the i-th ligature record, invalid if out of range.
        const Ligature &ligature(const size_t i) const noexcept {
            static const Ligature emptyLigature{};
            return i < m_ligatures.size() ? m_ligatures[i] : emptyLigature;
        }
    };

    /**
     * Ligature substitution subtable of the 'GSUB' table
     *
     * Abstract base class for the ligature substitution subtable formats,
     * substituting a sequence of glyphs with a single ligature glyph.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#ligature-substitution-subtable
     * @see LookupSubtable
     */
    class LigatureSubst : public LookupSubtable {
      public:
        LigatureSubst() noexcept = default;

        LigatureSubst(const LigatureSubst &) = default;
        LigatureSubst &operator=(const LigatureSubst &) = default;
        LigatureSubst(LigatureSubst &&) noexcept = default;
        LigatureSubst &operator=(LigatureSubst &&) noexcept = default;

        /// Returns the ligature substitution subtable format, 1.
        virtual uint16_t format() const noexcept = 0;

        /**
         * Reads a LigatureSubst subtable from binary encoding.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to the subtable, from beginning of 'GSUB' table
         * @return the LigatureSubst instance, or nullptr on unsupported format or read failure
         */
        static std::shared_ptr<LigatureSubst> read(jau::io::ByteStream &in, const size_t offset) noexcept;
    };

    /**
     * Ligature substitution subtable, Format 1
     *
     * The coverage table defines the first glyph of the glyph sequences to
     * be replaced, the LigatureSet tables define the ligatures.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#ligature-substitution-subtable-format-1
     * @see LigatureSubst
     */
    class LigatureSubstFormat1 final : public LigatureSubst {
      private:
        uint16_t m_coverageOffset;                   ///< Offset16 to coverage table, from beginning of subtable
        uint16_t m_ligSetCount;                      ///< Number of LigatureSet tables
        std::vector<uint16_t> m_ligatureSetOffsets;  ///< Offset16 array to LigatureSet tables, from beginning of subtable
        std::shared_ptr<Coverage> m_coverage;        ///< Coverage table of covered first glyphs
        std::vector<LigatureSet> m_ligatureSets;     ///< LigatureSet tables

      public:
        LigatureSubstFormat1(const LigatureSubstFormat1 &) = default;
        LigatureSubstFormat1 &operator=(const LigatureSubstFormat1 &) = default;
        LigatureSubstFormat1(LigatureSubstFormat1 &&) noexcept = default;
        LigatureSubstFormat1 &operator=(LigatureSubstFormat1 &&) noexcept = default;

        /**
         * Creates a LigatureSubstFormat1 from binary encoding.
         *
         * The byte-stream must be positioned at the first field after the
         * subtable format, i.e. at offset+2 from the beginning of the subtable.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to the subtable, from beginning of 'GSUB' table
         */
        LigatureSubstFormat1(jau::io::ByteStream &in, const size_t offset) noexcept {
            if (!in.readU16(m_coverageOffset) ||
                !in.readU16(m_ligSetCount))
            {
                invalidate();
                return;
            }
            if (m_ligSetCount > 0u) {
                const size_t count = m_ligSetCount;
                if(!reserve_noexcept(count, m_ligatureSetOffsets, m_ligatureSets)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t ligatureSetOffset;
                    if (!in.readU16(ligatureSetOffset)) {
                        invalidate();
                        return;
                    }
                    m_ligatureSetOffsets.push_back(ligatureSetOffset);
                }
            }
            const size_t coverageOffset = offset + m_coverageOffset;
            if (in.seek(coverageOffset) != coverageOffset) {
                invalidate();
                return;
            }
            m_coverage = Coverage::read(in);
            if (nullptr == m_coverage || !m_coverage->isValid()) {
                invalidate();
                return;
            }
            if (m_ligSetCount > 0u) {
                for (size_t i = 0; i < m_ligSetCount; ++i) {
                    LigatureSet set(in, offset + m_ligatureSetOffsets[i]);
                    if (!set.isValid()) {
                        invalidate();
                        return;
                    }
                    m_ligatureSets.push_back(std::move(set));
                }
            }
            setValid();
        }

    protected:
        void invalidate_impl() noexcept override {
            m_coverageOffset = 0;
            m_ligSetCount = 0;
            m_ligatureSetOffsets.clear();
            m_coverage = nullptr;
            m_ligatureSets.clear();
        }
    public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<LigatureSubstFormat1>(); }

        constexpr uint16_t format() const noexcept override { return 1; }

        std::string getTypeAsString() const noexcept override { return "LigatureSubstFormat1"; }

        /// Offset16 to coverage table, from beginning of subtable.
        constexpr uint16_t coverageOffset() const noexcept { return m_coverageOffset; }

        /// Number of LigatureSet tables.
        constexpr uint16_t ligatureSetCount() const noexcept { return m_ligSetCount; }

        /// Offset16 array to LigatureSet tables, from beginning of subtable.
        constexpr const std::vector<uint16_t> &ligatureSetOffsets() const noexcept { return m_ligatureSetOffsets; }

        /// Coverage table of covered first glyphs.
        constexpr const std::shared_ptr<Coverage> &coverage() const noexcept { return m_coverage; }

        /// LigatureSet tables.
        constexpr const std::vector<LigatureSet> &ligatureSets() const noexcept { return m_ligatureSets; }

        /// Returns the i-th LigatureSet table, invalid if out of range.
        const LigatureSet &ligatureSet(const size_t i) const noexcept {
            static const LigatureSet emptyLigatureSet{};
            return i < m_ligatureSets.size() ? m_ligatureSets[i] : emptyLigatureSet;
        }
    };

    inline std::shared_ptr<LigatureSubst> LigatureSubst::read(jau::io::ByteStream &in, const size_t offset) noexcept {
        // Ensure we're in the right place
        if (in.seek(offset) != offset) {
            return nullptr;
        }
        uint16_t format;
        if (!in.readU16(format)) {
            return nullptr;
        }
        std::shared_ptr<LigatureSubst> subst = nullptr;
        if (1u == format) {
            std::shared_ptr<LigatureSubstFormat1> s1 = nullptr;
            if (do_noexcept([&]() { s1 = std::make_shared<LigatureSubstFormat1>(in, offset); }) && s1->isValid()) {
                subst = s1;
            }
        }
        return subst;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LIGATURE_HPP_
