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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_VMTX_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_VMTX_HPP_

#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/vhea.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Vertical Metrics Table
     *
     * The Vertical Metrics ('vmtx') table provides glyph advance heights and
     * top side bearings for vertical text layout.
     *
     * The table uses a longVerMetric record to give the advance height and top
     * side bearing of a glyph. Records are indexed by glyph ID. As an
     * optimization, the number of records can be less than the number of
     * glyphs, in which case the advance height value of the last record applies
     * to all remaining glyph IDs. This can be useful in monospaced fonts, or in
     * fonts that have a large number of glyphs with the same advance height
     * (provided the glyphs are ordered appropriately). The number of
     * longVerMetric records is determined by the numberOfLongVerMetrics field
     * in the 'vhea' table.
     *
     * If the longVerMetric array is less than the total number of glyphs, then
     * that array is followed by an array for the top side bearing values of the
     * remaining glyphs. The number of elements in the top side bearing array is
     * derived from numberOfLongVerMetrics plus the numGlyphs field in the
     * 'maxp' table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/vmtx
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class VmtxTable final : public Table<VmtxTable> {
      private:
        std::vector<uint16_t> m_advanceHeights;
        std::vector<int16_t> m_topSideBearings;

      public:
        constexpr VmtxTable() noexcept = default;

        VmtxTable(VmtxTable &&) noexcept = default;
        VmtxTable &operator=(VmtxTable &&) noexcept = default;

        /**
         * Creates a Vmtx table.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param vhea the corresponding Vhea table
         * @param maxp the corresponding Maxp table
         */
        bool read(jau::io::ByteStream &in, const VheaTable &vht, const MaxpTable &mpt) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            const size_t numberOfLongVerMetrics = vht.numberOfLongVerMetrics();
            const size_t numGlyphs = mpt.numGlyphs();
            if (numberOfLongVerMetrics > numGlyphs) {
                invalidate();
                return false;
            }
            if (!reserve_noexcept(numberOfLongVerMetrics, m_advanceHeights) || !reserve_noexcept(numGlyphs, m_topSideBearings)) {
                invalidate();
                return false;
            }
            // Paired advance height and top side bearing values for each glyph.
            // Records are indexed by glyph ID.
            for (size_t i = 0; i < numberOfLongVerMetrics; ++i) {
                uint16_t advanceHeight;
                int16_t topSideBearing;
                if (!in.readU16(advanceHeight) || !in.readS16(topSideBearing)) {
                    invalidate();
                    return false;
                }
                m_advanceHeights.push_back(advanceHeight);
                m_topSideBearings.push_back(topSideBearing);
            }
            // Top side bearings for glyph IDs greater than or equal to
            // numberOfLongVerMetrics.
            for (size_t i = numberOfLongVerMetrics; i < numGlyphs; ++i) {
                int16_t topSideBearing;
                if (!in.readS16(topSideBearing)) {
                    invalidate();
                    return false;
                }
                m_topSideBearings.push_back(topSideBearing);
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_advanceHeights.clear();
            m_topSideBearings.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return VMTX; }

        /// Glyph advance height in font design units, last record applies to all remaining glyph IDs.
        constexpr int32_t advanceHeight(const size_t i) const noexcept {
            return i < m_advanceHeights.size() ? m_advanceHeights[i] : (m_advanceHeights.empty() ? 0 : m_advanceHeights.back());
        }

        /// Glyph top side bearing in font design units, the vertical distance from the pen position to the glyph's top bbox edge.
        constexpr int32_t topSideBearing(const size_t i) const noexcept {
            return i < m_topSideBearings.size() ? m_topSideBearings[i] : 0;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'vmtx' Table - Vertical Metrics\n-------------------------------\n");
            const size_t numMetrics = m_advanceHeights.size();
            jau_append_string(sb, "%zu entries\n", numMetrics);
            for (size_t i = 0; i < numMetrics; ++i) {
                jau_append_string(sb, "        %u. advHeight: %u, TSdBear: %d\n",
                                  uint32_t(i), m_advanceHeights[i], m_topSideBearings[i]);
            }
            for (size_t i = numMetrics; i < m_topSideBearings.size(); ++i) {
                jau_append_string(sb, "        TSdBear %u: %d\n",
                                  uint32_t(i), m_topSideBearings[i]);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_VMTX_HPP_
