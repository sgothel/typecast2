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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_SINGLESUBST_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_SINGLESUBST_HPP_

#include <memory>
#include <string>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/coverage.hpp>
#include <jau/font/typecast2/ot/table/lookupsub.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Single substitution subtable of the 'GSUB' table
     *
     * Abstract base class for the single substitution subtable formats,
     * replacing one glyph with a single glyph.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#single-substitution-subtable
     * @see LookupSubtable
     */
    class SingleSubst : public LookupSubtable {
      public:
        SingleSubst() noexcept = default;

        SingleSubst(const SingleSubst &) = default;
        SingleSubst &operator=(const SingleSubst &) = default;
        SingleSubst(SingleSubst &&) noexcept = default;
        SingleSubst &operator=(SingleSubst &&) noexcept = default;

        /// Returns the single substitution subtable format, 1 or 2.
        virtual uint16_t format() const noexcept = 0;

        /**
         * Substitutes the given glyph ID, if covered by the coverage table.
         *
         * @param glyphId the glyph ID to substitute
         * @return the substituted glyph ID, or the original glyph ID if not covered
         */
        virtual uint16_t substitute(const uint16_t glyphId) const noexcept = 0;

        /**
         * Reads a SingleSubst subtable from binary encoding.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to the subtable, from beginning of 'GSUB' table
         * @return the SingleSubst instance, or nullptr on unsupported format or read failure
         */
        static std::shared_ptr<SingleSubst> read(jau::io::ByteStream &in, const size_t offset) noexcept;
    };

    /**
     * Single substitution subtable, Format 1
     *
     * A single glyph ID is substituted by summing the delta glyph ID to the
     * original glyph ID.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#single-substitution-subtable-format-1
     * @see SingleSubst
     */
    class SingleSubstFormat1 final : public SingleSubst {
      private:
        bool m_valid = false;
        uint16_t m_coverageOffset;             ///< Offset16 to coverage table, from beginning of subtable
        int16_t m_deltaGlyphID;                ///< Delta glyph ID (signed), added to covered glyph IDs
        std::shared_ptr<Coverage> m_coverage;  ///< Coverage table of covered glyph IDs

      public:
        SingleSubstFormat1(const SingleSubstFormat1 &) = default;
        SingleSubstFormat1 &operator=(const SingleSubstFormat1 &) = default;
        SingleSubstFormat1(SingleSubstFormat1 &&) noexcept = default;
        SingleSubstFormat1 &operator=(SingleSubstFormat1 &&) noexcept = default;

        /**
         * Creates a SingleSubstFormat1 from binary encoding.
         *
         * The byte-stream must be positioned at the first field after the
         * subtable format, i.e. at offset+2 from the beginning of the subtable.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to the subtable, from beginning of 'GSUB' table
         */
        SingleSubstFormat1(jau::io::ByteStream &in, const size_t offset) noexcept {
            if (!in.readU16(m_coverageOffset) ||
                !in.readS16(m_deltaGlyphID))
            {
                invalidate();
                return;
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
            m_valid = true;
        }

    protected:
        void invalidate_impl() noexcept override {
            m_valid = false;
            m_coverageOffset = 0;
            m_deltaGlyphID = 0;
            m_coverage = nullptr;
        }
    public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<SingleSubstFormat1>(); }

        constexpr uint16_t format() const noexcept override { return 1; }

        std::string getTypeAsString() const noexcept override { return "SingleSubstFormat1"; }

        uint16_t substitute(const uint16_t glyphId) const noexcept override {
            if (nullptr != m_coverage &&
                misc::npos != m_coverage->findGlyph(glyphId)) {
                return static_cast<uint16_t>(glyphId + m_deltaGlyphID);
            }
            return glyphId;
        }

        /// Offset16 to coverage table, from beginning of subtable.
        constexpr uint16_t coverageOffset() const noexcept { return m_coverageOffset; }

        /// Delta glyph ID (signed), added to covered glyph IDs.
        constexpr int16_t deltaGlyphID() const noexcept { return m_deltaGlyphID; }

        /// Coverage table of covered glyph IDs.
        constexpr const std::shared_ptr<Coverage> &coverage() const noexcept { return m_coverage; }
    };

    /**
     * Single substitution subtable, Format 2
     *
     * A glyph ID is substituted by the respective glyph substitute from the
     * GlyphIDArray, using the coverage table index.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#single-substitution-subtable-format-2
     * @see SingleSubst
     */
    class SingleSubstFormat2 final : public SingleSubst {
      private:
        bool m_valid = false;
        uint16_t m_coverageOffset;             ///< Offset16 to coverage table, from beginning of subtable
        uint16_t m_glyphCount;                 ///< Number of glyph substitutes in GlyphIDArray
        std::vector<uint16_t> m_substitutes;   ///< GlyphIDArray, glyph substitutes indexed by coverage index
        std::shared_ptr<Coverage> m_coverage;  ///< Coverage table of covered glyph IDs

      public:
        SingleSubstFormat2(const SingleSubstFormat2 &) = default;
        SingleSubstFormat2 &operator=(const SingleSubstFormat2 &) = default;
        SingleSubstFormat2(SingleSubstFormat2 &&) noexcept = default;
        SingleSubstFormat2 &operator=(SingleSubstFormat2 &&) noexcept = default;

        /**
         * Creates a SingleSubstFormat2 from binary encoding.
         *
         * The byte-stream must be positioned at the first field after the
         * subtable format, i.e. at offset+2 from the beginning of the subtable.
         *
         * @param in byte-stream covering the complete 'GSUB' table, must be in big-endian mode
         * @param offset offset to the subtable, from beginning of 'GSUB' table
         */
        SingleSubstFormat2(jau::io::ByteStream &in, const size_t offset) noexcept {
            if (!in.readU16(m_coverageOffset) || !in.readU16(m_glyphCount)) {
                invalidate();
                return;
            }
            if (m_glyphCount > 0u) {
                const size_t count = m_glyphCount;
                if (!reserve_noexcept(count, m_substitutes)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t substitute;
                    if (!in.readU16(substitute)) {
                        invalidate();
                        return;
                    }
                    m_substitutes.push_back(substitute);
                }
            }
            if (m_substitutes.size() != m_glyphCount) {
                invalidate();
                return;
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
            m_valid = true;
        }

    protected:
        void invalidate_impl() noexcept override {
            m_valid = false;
            m_coverageOffset = 0;
            m_glyphCount = 0;
            m_coverage = nullptr;
        }

    public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<SingleSubstFormat2>(); }

        constexpr uint16_t format() const noexcept override { return 2; }

        std::string getTypeAsString() const noexcept override { return "SingleSubstFormat2"; }

        uint16_t substitute(const uint16_t glyphId) const noexcept override {
            if (nullptr != m_coverage) {
                const uint32_t i = m_coverage->findGlyph(glyphId);
                if (misc::npos != i) {
                    return m_substitutes[static_cast<size_t>(i)];
                }
            }
            return glyphId;
        }

        /// Offset16 to coverage table, from beginning of subtable.
        constexpr uint16_t coverageOffset() const noexcept { return m_coverageOffset; }

        /// Number of glyph substitutes in the GlyphIDArray.
        constexpr uint16_t glyphCount() const noexcept { return m_glyphCount; }

        /// GlyphIDArray, glyph substitutes indexed by coverage index.
        constexpr const std::vector<uint16_t> &substitutes() const noexcept { return m_substitutes; }

        /// Returns the i-th glyph substitute, 0 if out of range.
        constexpr uint16_t substituteIndex(const size_t i) const noexcept {
            return i < m_substitutes.size() ? m_substitutes[i] : 0u;
        }

        /// Coverage table of covered glyph IDs.
        constexpr const std::shared_ptr<Coverage> &coverage() const noexcept { return m_coverage; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            if (nullptr != m_coverage) {
                const auto &glyphIds = m_coverage->glyphIds();
                for (const uint16_t glyphId : glyphIds) {
                    const uint32_t i = m_coverage->findGlyph(glyphId);
                    if (misc::npos != i) {
                        jau_append_string(sb, "%u = %u\n", glyphId, m_substitutes[static_cast<size_t>(i)]);
                    }
                }
            }
            return sb;
        }
    };

    inline std::shared_ptr<SingleSubst> SingleSubst::read(jau::io::ByteStream &in, const size_t offset) noexcept {
        // Ensure we're in the right place
        if (in.seek(offset) != offset) {
            return nullptr;
        }
        uint16_t format;
        if (!in.readU16(format)) {
            return nullptr;
        }
        std::shared_ptr<SingleSubst> subst = nullptr;
        if (1u == format) {
            std::shared_ptr<SingleSubstFormat1> s1 = nullptr;
            if (do_noexcept([&]() { s1 = std::make_shared<SingleSubstFormat1>(in, offset); }) && s1->isValid()) {
                subst = s1;
            }
        } else if (2u == format) {
            std::shared_ptr<SingleSubstFormat2> s2 = nullptr;
            if (do_noexcept([&]() { s2 = std::make_shared<SingleSubstFormat2>(in, offset); }) && s2->isValid()) {
                subst = s2;
            }
        }
        return subst;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_SINGLESUBST_HPP_
