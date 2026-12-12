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
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LOCA_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LOCA_HPP_

#include <cstdio>
#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/head.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Index to Location table
     *
     * The indexToLoc table stores the offsets to the locations of the glyphs in the
     * font, relative to the beginning of the glyphData table. In order to compute
     * the length of the last glyph element, there is an extra entry after the last
     * valid index.
     *
     * By definition, index zero points to the “missing character”, which is the
     * character that appears if a character is not found in the font. The missing
     * character is commonly represented by a blank box or a space. If the font does
     * not contain an outline for the missing character, then the first and second
     * offsets should have the same value. This also applies to any other characters
     * without an outline, such as the space character. If a glyph has no outline,
     * then loca[n] = loca[n+1]. In the particular case of the last glyph(s),
     * loca[n] will be equal the length of the glyph data ('glyf') table. The
     * offsets must be in ascending order with loca[n] <= loca[n+1].
     *
     * Most routines will look at the 'maxp' table to determine the number of glyphs
     * in the font, but the value in the 'loca' table must agree.
     *
     * There are two versions of this table: a short version, and a long version.
     * The version is specified in the indexToLocFormat entry in the 'head' table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/loca
     * @see Head::useShortEntries()
     * @see Maxp::numGlyphs()
     */
    class LocaTable final : public Table<LocaTable> {
      private:
        uint32_t m_length;
        std::vector<uint32_t> m_offsets; ///< long format

      public:
        constexpr LocaTable() noexcept = default;

        LocaTable(LocaTable &&) noexcept = default;
        LocaTable &operator=(LocaTable &&) noexcept = default;

        /**
         * Creates a Loca table.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length the size of the table in bytes
         * @param head the corresponding Head table, for @see Head::useShortEntries()
         * @param maxp the corresponding Maxp table, for @see Maxp::numGlyphs()
         */
        bool read(jau::io::ByteStream &in, const uint32_t length, const HeadTable &fht, const MaxpTable &mpt) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            m_length = length;
            const size_t numEntries = static_cast<size_t>(mpt.numGlyphs()) + 1;
            if (!reserve_noexcept(numEntries, m_offsets)) {
                invalidate();
                return false;
            }
            // FIXME boolean shortEntries = head.getIndexToLocFormat() == 0;
            if (fht.useShortEntries()) {
                for (size_t i = 0; i < numEntries; ++i) {
                    uint16_t offset;
                    if (!in.readU16(offset)) {
                        invalidate();
                        return false;
                    }
                    m_offsets.push_back(2u * offset);
                }
            } else {
                for (size_t i = 0; i < numEntries; ++i) {
                    uint32_t offset;
                    if (!in.readU32(offset)) {
                        invalidate();
                        return false;
                    }
                    m_offsets.push_back(offset);
                }
            }
            // Check the validity of the offsets
            uint32_t lastOffset = 0u;
            size_t index = 0;
            for (const uint32_t offset : m_offsets) {
                if (offset < lastOffset) {
                    jau::fprintf_sc(stderr, "Loca: Offset at index %zu is bad (%u < %u)\n", index, offset, lastOffset);
                }
                lastOffset = offset;
                ++index;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_length = 0;
            m_offsets.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return LOCA; }

        /// Offset of glyph i into the 'glyf' table, 0 if out of range.
        constexpr uint32_t offset(const size_t i) const noexcept {
            return i < m_offsets.size() ? m_offsets[i] : 0u;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'loca' Table - Index To Location Table\n--------------------------------------\n");
            const size_t len = m_offsets.size();
            jau_append_string(sb, "Size = %u bytes, %zu entries\n", m_length, len);
            for (size_t i = 0; i < len; ++i) {
                jau_append_string(sb, "        Idx %zu -> glyfOff 0x%X\n", i, m_offsets[i]);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LOCA_HPP_
