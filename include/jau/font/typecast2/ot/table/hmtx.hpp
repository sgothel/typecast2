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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_HMTX_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_HMTX_HPP_

#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/hhea.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Horizontal Metrics Table
     *
     * Glyph metrics used for horizontal text layout include glyph advance widths,
     * side bearings and X-direction min and max values (xMin, xMax). These are
     * derived using a combination of the glyph outline data ('glyf', 'CFF ' or
     * CFF2) and the horizontal metrics table. The horizontal metrics ('hmtx') table
     * provides glyph advance widths and left side bearings.
     *
     * In a font with TrueType outline data, the 'glyf' table provides xMin and xMax
     * values, but not advance widths or side bearings. The advance width is always
     * obtained from the 'hmtx' table. In some fonts, depending on the state of
     * flags in the 'head' table, the left side bearings may be the same as the xMin
     * values in the 'glyf' table, though this is not true for all fonts. (See the
     * description of bit 1 of the Head::flags() field in the
     * 'head' table.) For this reason, left side bearings are provided in the 'hmtx'
     * table. The right side bearing is always derived using advance width and left
     * side bearing values from the 'hmtx' table, plus bounding-box information in
     * the glyph description — see below for more details.
     *
     * In a variable font with TrueType outline data, the left side bearing value in
     * the 'hmtx' table must always be equal to xMin (bit 1 of the 'head'
     * Head::flags() field must be set). Hence, these values
     * can also be derived directly from the 'glyf' table. Note that these values
     * apply only to the default instance of the variable font: non-default
     * instances may have different side bearing values. These can be derived from
     * interpolated “phantom point” coordinates using the 'gvar' table (see below
     * for additional details), or by applying variation data in the HVAR table to
     * default-instance values from the 'glyf' or 'hmtx' table.
     *
     * In a font with CFF version 1 outline data, the 'CFF ' table does include
     * advance widths. These values are used by PostScript processors, but are not
     * used in OpenType layout. In an OpenType context, the 'hmtx' table is required
     * and must be used for advance widths. Note that fonts in a Font Collection
     * file that share a 'CFF ' table may specify different advance widths in
     * font-specific 'hmtx' tables for a particular glyph index. Also note that the
     * CFF2 table does not include advance widths. In addition, for either CFF or
     * CFF2 data, there are no explicit xMin and xMax values; side bearings are
     * implicitly contained within the CharString data, and can be obtained from the
     * the CFF / CFF2 rasterizer. Some layout engines may use left side bearing
     * values in the 'hmtx' table, however; hence, font production tools should
     * ensure that the lsb values in the 'hmtx' table match the implicit xMin values
     * reflected in the CharString data. In a variable font with CFF2 outline data,
     * left side bearing and advance width values for non-default instances should
     * be obtained by combining information from the 'hmtx' and HVAR tables.
     *
     * The table uses a longHorMetric record to give the advance width and left side
     * bearing of a glyph. Records are indexed by glyph ID. As an optimization, the
     * number of records can be less than the number of glyphs, in which case the
     * advance width value of the last record applies to all remaining glyph IDs.
     * This can be useful in monospaced fonts, or in fonts that have a large number
     * of glyphs with the same advance width (provided the glyphs are ordered
     * appropriately). The number of longHorMetric records is determined by the
     * numberOfHMetrics field in the 'hhea' table.
     *
     * If the longHorMetric array is less than the total number of glyphs, then that
     * array is followed by an array for the left side bearing values of the
     * remaining glyphs. The number of elements in the left side bearing will be
     * derived from numberOfHMetrics plus the numGlyphs field in the 'maxp' table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/hmtx
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class HmtxTable final : public Table<HmtxTable> {
      private:
        std::vector<uint16_t> m_advanceWidths;
        std::vector<int16_t> m_leftSideBearings;
        uint32_t m_length;

      public:
        constexpr HmtxTable() noexcept = default;

        HmtxTable(HmtxTable &&) noexcept = default;
        HmtxTable &operator=(HmtxTable &&) noexcept = default;

        /**
         * Reads a Hmtx table.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length the length of the table in bytes, used for toString() only
         * @param hhea the corresponding Hhea table
         * @param maxp the corresponding Maxp table
         */
        bool read(jau::io::ByteStream &in, const uint32_t length, const HheaTable &hht, const MaxpTable &mpt) noexcept
        {
            m_length = length;
            const size_t numberOfHMetrics = hht.numberOfHMetrics();
            const size_t numGlyphs = mpt.numGlyphs();
            if (numberOfHMetrics > numGlyphs) {
                invalidate();
                return false;
            }
            if (!reserve_noexcept(numberOfHMetrics, m_advanceWidths) || !reserve_noexcept(numGlyphs, m_leftSideBearings)) {
                invalidate();
                return false;
            }
            // Paired advance width and left side bearing values for each glyph.
            // Records are indexed by glyph ID.
            for (size_t i = 0; i < numberOfHMetrics; ++i) {
                uint16_t advanceWidth;
                int16_t leftSideBearing;
                if (!in.readU16(advanceWidth) || !in.readS16(leftSideBearing)) {
                    invalidate();
                    return false;
                }
                m_advanceWidths.push_back(advanceWidth);
                m_leftSideBearings.push_back(leftSideBearing);
            }
            // Left side bearings for glyph IDs greater than or equal to
            // numberOfHMetrics.
            for (size_t i = numberOfHMetrics; i < numGlyphs; ++i) {
                int16_t leftSideBearing;
                if (!in.readS16(leftSideBearing)) {
                    invalidate();
                    return false;
                }
                m_leftSideBearings.push_back(leftSideBearing);
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_length= 0;
            m_advanceWidths.clear();
            m_leftSideBearings.clear();
        }
      public:
        constexpr uint32_t type() const noexcept override { return HMTX; }

        /**
         * uint16
         *
         * Advance width, in font design units.
         *
         * The baseline is an imaginary line that is used to ‘guide’ glyphs when
         * rendering text. It can be horizontal (e.g., Latin, Cyrillic, Arabic) or
         * vertical (e.g., Chinese, Japanese, Mongolian). Moreover, to render text,
         * a virtual point, located on the baseline, called the pen position or
         * origin, is used to locate glyphs.
         *
         * The distance between two successive pen positions is glyph-specific and
         * is called the advance width. Note that its value is always positive, even
         * for right-to-left oriented scripts like Arabic. This introduces some
         * differences in the way text is rendered.
         *
         * @param i the glyph index, see Glyf::numGlyphs()
         * @see https://www.freetype.org/freetype2/docs/glyphs/glyphs-3.html
         */
        constexpr uint16_t advanceWidth(const size_t i) const noexcept {
            return i < m_advanceWidths.size() ? m_advanceWidths[i] : (m_advanceWidths.empty() ? 0 : m_advanceWidths.back());
        }

        /**
         * int16
         *
         * Glyph left side bearing, in font design units.
         *
         * The horizontal distance from the current pen position to the glyph's left
         * bbox edge. It is positive for horizontal layouts, and in most cases
         * negative for vertical ones.
         *
         * @param i the glyph index, see Glyf::numGlyphs()
         * @see https://www.freetype.org/freetype2/docs/glyphs/glyphs-3.html
         */
        constexpr int16_t leftSideBearing(const size_t i) const noexcept {
            return i < m_leftSideBearings.size() ? m_leftSideBearings[i] : 0;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'hmtx' Table - Horizontal Metrics\n---------------------------------\n");
            jau_append_string(sb, "        Size:   %d bytes\n", m_length);
            const size_t numMetrics = m_advanceWidths.size();
            jau_append_string(sb, "        Length: %u entries\n", numMetrics);
            for (size_t i = 0; i < numMetrics; ++i) {
                jau_append_string(sb, "        %6u: adv=%u, lsb=%d\n",
                    i, m_advanceWidths[i], m_leftSideBearings[i]);
            }
            for (size_t i = numMetrics; i < m_leftSideBearings.size(); ++i) {
                jau_append_string(sb, "        %6u: lsb=%d\n",
                    i, m_leftSideBearings[i]);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_HMTX_HPP_
