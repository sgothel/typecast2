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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_KERN_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_KERN_HPP_

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Kerning pair of the 'kern' table
     *
     * A kerning pair defines the kerning adjustment between two glyphs.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/kern
     */
    class KerningPair final : public Validity<KerningPair> {
      private:
        uint16_t m_left;   ///< left glyph index, uint16
        uint16_t m_right;  ///< right glyph index, uint16
        int16_t m_value;   ///< kerning value, sint16 in FUnits

      public:
        KerningPair(const KerningPair &) noexcept = default;
        KerningPair &operator=(const KerningPair &) noexcept = default;
        KerningPair(KerningPair &&) noexcept = default;
        KerningPair &operator=(KerningPair &&) noexcept = default;

        /**
         * Creates a KerningPair from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        KerningPair(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_left) ||
                !in.readU16(m_right) ||
                !in.readS16(m_value))
            {
                invalidate();
                return;
            }
            setValid();
        }

        /// left glyph index
        constexpr uint16_t left() const noexcept { return m_left; }

        /// right glyph index
        constexpr uint16_t right() const noexcept { return m_right; }

        /// sint16 in FUnits between left and right glyph within a word, promoted to int32_t for kerning arithmetic.
        constexpr int32_t value() const noexcept { return m_value; }
    };

    /**
     * Kern subtable of the 'kern' table
     *
     * Abstract base class for the kern subtable formats, only format 0 and 2
     * are supported here.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/kern
     */
    class KernSubtable : public Validity<KernSubtable> {
      private:
        uint16_t m_version;
        uint16_t m_length;
        uint16_t m_coverage;

      public:
        KernSubtable(const KernSubtable &) noexcept = default;
        KernSubtable &operator=(const KernSubtable &) noexcept = default;
        KernSubtable(KernSubtable &&) noexcept = default;
        KernSubtable &operator=(KernSubtable &&) noexcept = default;

        virtual std::shared_ptr<KernSubtable> clone() = 0;

        /**
         * Creates a KernSubtable.
         *
         * @param version kern subtable version number
         * @param length length of the subtable in bytes including the header
         * @param coverage type of subtable information
         */
        KernSubtable(const uint16_t version, const uint16_t length, const uint16_t coverage) noexcept
        : m_version(version), m_length(length), m_coverage(coverage) {
        }

      public:
        /// Kern subtable version number
        constexpr uint16_t version() const noexcept { return m_version; }

        /// Length of the subtable in bytes including the header
        constexpr uint16_t length() const noexcept { return m_length; }

        /// type of subtable information
        constexpr uint16_t coverage() const noexcept { return m_coverage; }

        /// Subtable format, i.e. 0 or 2 is supported here
        constexpr uint16_t subtableFormat() const noexcept { return m_coverage >> 8; }

        /// True if table is horizontal data, otherwise vertical
        constexpr bool isHorizontal() const noexcept { return 0 != (m_coverage & 0b0001); }

        /// True if table has kerning values, otherwise minimum values
        constexpr bool areKerningValues() const noexcept { return 0 == (m_coverage & 0b0010); }

        /// True if kerning is perpendicular to text flow, otherwise along with flow
        constexpr bool isCrossstream() const noexcept { return 0 != (m_coverage & 0b0100); }

        /// True if this table shall replace an accumulated value, otherwise keep
        constexpr bool isfinal() const noexcept { return 0 != (m_coverage & 0b1000); }

        /// Number of kerning pairs in this subtable.
        virtual uint16_t kerningPairCount() const noexcept = 0;

        /**
         * Returns the i-th kerning pair.
         *
         * @param i index of the kerning pair
         * @return the kerning pair, nullptr if out of range
         */
        virtual const KerningPair *kerningPair(const size_t i) const noexcept = 0;

        /// Release kerning pairs, if any.
        virtual void clearKerningPairs() noexcept = 0;

        /**
         * Reads a KernSubtable from binary encoding, including its header.
         *
         * @param in byte-stream, must be in big-endian mode
         * @return the KernSubtable instance, or nullptr on unsupported format or read failure
         */
        static std::shared_ptr<KernSubtable> read(jau::io::ByteStream &in) noexcept;

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'kern' Sub-Table\n--------------------------");
            jau_append_string(sb, "\n    version:  %u", m_version);
            jau_append_string(sb, "\n    length:   %u", m_length);
            jau_append_string(sb, "\n    coverage: 0x%x[", m_coverage);
            jau_append_string(sb, "\n      format: %u", subtableFormat());
            jau_append_string(sb, "\n      horizontal: %s", isHorizontal() ? "true" : "false");
            jau_append_string(sb, "\n      kerningVal: %s", areKerningValues() ? "true" : "false");
            jau_append_string(sb, "\n      crossstream: %s", isCrossstream() ? "true" : "false");
            jau_append_string(sb, "\n      final: %s]", isfinal() ? "true" : "false");
            return sb;
        }
    };

    /**
     * Kern subtable, Format 0
     *
     * A simple table of kerning pairs, using binary search on the
     * (left, right) glyph index pair.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/kern#format-0
     * @see KernSubtable
     */
    class KernSubtableFormat0 final : public KernSubtable {
      private:
        uint16_t m_nPairs;
        uint16_t m_searchRange;
        uint16_t m_entrySelector;
        uint16_t m_rangeShift;
        std::vector<KerningPair> m_kerningPairs;

      public:
        std::shared_ptr<KernSubtable> clone() final { return std::make_shared<KernSubtableFormat0>(*this); }

        /**
         * Creates a KernSubtableFormat0 from binary encoding.
         *
         * The byte-stream must be positioned at the first field after the
         * subtable header, i.e. after version, length and coverage.
         *
         * @param version kern subtable version number
         * @param length length of the subtable in bytes including the header
         * @param coverage type of subtable information
         * @param in byte-stream, must be in big-endian mode
         */
        KernSubtableFormat0(const uint16_t version, const uint16_t length, const uint16_t coverage,
                            jau::io::ByteStream &in) noexcept
        : KernSubtable(version, length, coverage) {
            if (!in.readU16(m_nPairs) ||
                !in.readU16(m_searchRange) ||
                !in.readU16(m_entrySelector) ||
                !in.readU16(m_rangeShift))
            {
                invalidate();
                return;
            }
            if (m_nPairs > 0u) {
                const size_t count = m_nPairs;
                if(!reserve_noexcept(count, m_kerningPairs)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    KerningPair pair(in);
                    if (!pair.isValid()) {
                        invalidate();
                        return;
                    }
                    m_kerningPairs.push_back(pair);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_nPairs = 0;
            m_searchRange = 0;
            m_entrySelector = 0;
            m_rangeShift = 0;
            m_kerningPairs.clear();
            KernSubtable::invalidate_impl();
        }

      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<KernSubtableFormat0>(); }

        uint16_t kerningPairCount() const noexcept final { return m_nPairs; }

        const KerningPair *kerningPair(const size_t i) const noexcept final {
            return i < m_kerningPairs.size() ? &m_kerningPairs[i] : nullptr;
        }

        void clearKerningPairs() noexcept final {
            m_nPairs = 0u;
            m_kerningPairs.clear();
        }

        /// searchRange, for binary search
        constexpr uint16_t searchRange() const noexcept { return m_searchRange; }

        /// entrySelector, for binary search
        constexpr uint16_t entrySelector() const noexcept { return m_entrySelector; }

        /// rangeShift, for binary search
        constexpr uint16_t rangeShift() const noexcept { return m_rangeShift; }
    };

    /**
     * Kern subtable, Format 2
     *
     * A more complex table using class-based kerning via left and right
     * class definitions; not supported for kerning pair retrieval here.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/kern#format-2
     * @see KernSubtable
     */
    class KernSubtableFormat2 final : public KernSubtable {
      private:
        uint16_t m_rowWidth;
        uint16_t m_leftClassTable;
        uint16_t m_rightClassTable;
        uint16_t m_array;

      public:
        std::shared_ptr<KernSubtable> clone() final { return std::make_shared<KernSubtableFormat2>(*this); }

        /**
         * Creates a KernSubtableFormat2 from binary encoding.
         *
         * The byte-stream must be positioned at the first field after the
         * subtable header, i.e. after version, length and coverage.
         *
         * @param version kern subtable version number
         * @param length length of the subtable in bytes including the header
         * @param coverage type of subtable information
         * @param in byte-stream, must be in big-endian mode
         */
        KernSubtableFormat2(const uint16_t version, const uint16_t length, const uint16_t coverage,
                            jau::io::ByteStream &in) noexcept
        : KernSubtable(version, length, coverage) {
            if (!in.readU16(m_rowWidth) ||
                !in.readU16(m_leftClassTable) ||
                !in.readU16(m_rightClassTable) ||
                !in.readU16(m_array))
            {
                invalidate();
                return;
            }
            setValid();
        }

      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<KernSubtableFormat2>(); }

        uint16_t kerningPairCount() const noexcept final { return 0u; }

        constexpr const KerningPair *kerningPair(const size_t) const noexcept final { return nullptr; }

        void clearKerningPairs() noexcept final {
            // no kerning pairs to release
        }

        /// rowWidth, for class-based kerning lookup
        constexpr uint16_t rowWidth() const noexcept { return m_rowWidth; }

        /// leftClassTable, offset to left class definitions
        constexpr uint16_t leftClassTable() const noexcept { return m_leftClassTable; }

        /// rightClassTable, offset to right class definitions
        constexpr uint16_t rightClassTable() const noexcept { return m_rightClassTable; }

        /// array, offset to the kerning array
        constexpr uint16_t array() const noexcept { return m_array; }
    };

    /**
     * The Kerning Table (`kern')
     *
     * The kerning table contains kerning pair data for horizontal and/or
     * vertical text flow, using subtable format 0 and 2.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/kern
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class KernTable final : public Table<KernTable> {
      private:
        uint16_t m_version;
        uint16_t m_nTables;
        std::vector<std::shared_ptr<KernSubtable>> m_tables;
        std::shared_ptr<KernSubtableFormat0> m_firstSubtable0;  ///< First format 0 subtable, if any

        // FIXME CLONE
#if 0
        KernTable(const KernTable &o) noexcept
        : Table<KernTable>(o, false), m_version(o.m_version),
          m_nTables(0), m_firstSubtable0(nullptr) { }

      protected:
        KernTable clone_table() final {
            KernTable t(*this); // partial
            if (!isValid()) {
                return t;
            }
            t.m_tables.reserve(m_nTables);
            for (const std::shared_ptr<KernSubtable> & s : m_tables) {
                if (t.m_firstSubtable0 || m_firstSubtable0 != s) {
                    t.m_tables.push_back(s->clone());
                } else {
                    t.m_tables.push_back(s->clone());
                    t.m_firstSubtable0 = std::static_pointer_cast<KernSubtableFormat0>(t.m_tables.back());
                }
                ++t.m_nTables;
            }
            setValid();
            return t;
        }
#endif

      public:
        constexpr KernTable() noexcept = default;

        KernTable(KernTable &&) noexcept = default;
        KernTable &operator=(KernTable &&) noexcept = default;

        /**
         * Reads a Kern from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_nTables))
            {
                invalidate();
                return false;
            }
            if (m_nTables > 0u) {
                const size_t count = m_nTables;
                if(!reserve_noexcept(count, m_tables)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    std::shared_ptr<KernSubtable> table = KernSubtable::read(in);
                    if (!table || !table->isValid()) {
                        invalidate();
                        return false;
                    }
                    if (!m_firstSubtable0 && 0u == table->subtableFormat()) {
                        do_noexcept([&]() {
                            m_firstSubtable0 = std::static_pointer_cast<KernSubtableFormat0>(table);
                        });
                    }
                    m_tables.push_back(std::move(table));
                }
            }
            return setValid();
        }

      protected:
        constexpr void invalidate_impl() noexcept final {
            m_nTables = 0;
            m_tables.clear();
            m_firstSubtable0 = nullptr;
        }
      public:
        constexpr uint32_t type() const noexcept final { return KERN; }

        /// Kern table version, upper byte indicates the format of following data.
        constexpr uint16_t version() const noexcept { return m_version; }

        /// Number of kern subtables.
        constexpr uint16_t subtableCount() const noexcept { return m_nTables; }

        /**
         * Returns the i-th kern subtable.
         *
         * @param i index of the kern subtable
         * @return the kern subtable, nullptr if out of range
         */
        const KernSubtable *subtable(const size_t i) const noexcept {
            return i < m_tables.size() ? m_tables[i].get() : nullptr;
        }

        /**
         * Returns the first format 0 kern subtable, if any.
         *
         * @return the first format 0 kern subtable, nullptr if none exists
         */
        const KernSubtableFormat0 *subtable0() const noexcept { return m_firstSubtable0.get(); }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'kern' Table\n--------------------------");
            jau_append_string(sb, "\n  version:   %u", m_version);
            jau_append_string(sb, "\n  subtables: %u", m_nTables);
            for (const auto & m_table : m_tables) {
                jau_append_string(sb, "\n  %s", m_table->toString());
            }
            return sb;
        }
    };

    inline std::shared_ptr<KernSubtable> KernSubtable::read(jau::io::ByteStream &in) noexcept {
        uint16_t version;
        uint16_t length;
        uint16_t coverage;
        if (!in.readU16(version) ||
            !in.readU16(length) ||
            !in.readU16(coverage)) {
            return nullptr;
        }
        const uint16_t format = coverage >> 8;
        std::shared_ptr<KernSubtable> table = nullptr;
        if (0u == format) {
            std::shared_ptr<KernSubtableFormat0> s0 = nullptr;
            if (do_noexcept([&]() { s0 = std::make_shared<KernSubtableFormat0>(version, length, coverage, in); }) && s0->isValid()) {
                table = s0;
            }
        } else if (2u == format) {
            std::shared_ptr<KernSubtableFormat2> s2 = nullptr;
            if (do_noexcept([&]() { s2 = std::make_shared<KernSubtableFormat2>(version, length, coverage, in); }) && s2->isValid()) {
                table = s2;
            }
        }
        return table;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_KERN_HPP_
