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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_VHEA_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_VHEA_HPP_

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {
    /**
     * Vertical Header Table
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/vhea
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class VheaTable final : public Table<VheaTable> {
      private:
        uint32_t m_version;
        int16_t m_ascent;
        int16_t m_descent;
        int16_t m_lineGap;
        uint16_t m_advanceHeightMax;
        int16_t m_minTopSideBearing;
        int16_t m_minBottomSideBearing;
        int16_t m_yMaxExtent;
        int16_t m_caretSlopeRise;
        int16_t m_caretSlopeRun;
        int16_t m_metricDataFormat;
        uint16_t m_numberOfLongVerMetrics;

        bool readReserved(jau::io::ByteStream &in) noexcept {
            int16_t dummy;
            for (int i = 0; i < 5; ++i) {
                if (!in.readS16(dummy)) {
                    return false;
                }
            }
            return true;
        }

      public:
        constexpr VheaTable() noexcept = default;

        VheaTable(VheaTable &&) noexcept = default;
        VheaTable &operator=(VheaTable &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_version) ||
                !in.readS16(m_ascent) ||
                !in.readS16(m_descent) ||
                !in.readS16(m_lineGap) ||
                !in.readU16(m_advanceHeightMax) ||
                !in.readS16(m_minTopSideBearing) ||
                !in.readS16(m_minBottomSideBearing) ||
                !in.readS16(m_yMaxExtent) ||
                !in.readS16(m_caretSlopeRise) ||
                !in.readS16(m_caretSlopeRun) ||
                !readReserved(in) ||
                !in.readS16(m_metricDataFormat) ||
                !in.readU16(m_numberOfLongVerMetrics))
            {
                invalidate();
                return false;
            }
            return setValid();
        }

      public:
        constexpr uint32_t type() const noexcept final { return VHEA; }

        float version() const noexcept { return fixed::floatValue(m_version); }

        constexpr int32_t ascent() const noexcept { return m_ascent; }
        constexpr int32_t descent() const noexcept { return m_descent; }
        constexpr int32_t lineGap() const noexcept { return m_lineGap; }
        constexpr int32_t advanceHeightMax() const noexcept { return m_advanceHeightMax; }
        constexpr int32_t minTopSideBearing() const noexcept { return m_minTopSideBearing; }
        constexpr int32_t minBottomSideBearing() const noexcept { return m_minBottomSideBearing; }
        constexpr int32_t yMaxExtent() const noexcept { return m_yMaxExtent; }
        constexpr int32_t caretSlopeRise() const noexcept { return m_caretSlopeRise; }
        constexpr int32_t caretSlopeRun() const noexcept { return m_caretSlopeRun; }
        constexpr int32_t metricDataFormat() const noexcept { return m_metricDataFormat; }
        constexpr uint16_t numberOfLongVerMetrics() const noexcept { return m_numberOfLongVerMetrics; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'vhea' Table - Vertical Header\n------------------------------");
            jau_append_string(sb, "\n        'vhea' version:       %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n        xAscender:            %d", m_ascent);
            jau_append_string(sb, "\n        xDescender:           %d", m_descent);
            jau_append_string(sb, "\n        xLineGap:             %d", m_lineGap);
            jau_append_string(sb, "\n        advanceHeightMax:     %u", m_advanceHeightMax);
            jau_append_string(sb, "\n        minTopSideBearing:    %d", m_minTopSideBearing);
            jau_append_string(sb, "\n        minBottomSideBearing: %d", m_minBottomSideBearing);
            jau_append_string(sb, "\n        yMaxExtent:           %d", m_yMaxExtent);
            jau_append_string(sb, "\n        horizCaretSlopeNum:   %d", m_caretSlopeRise);
            jau_append_string(sb, "\n        horizCaretSlopeDenom: %d", m_caretSlopeRun);
            jau_append_string(sb, "\n        metricDataFormat:     %d", m_metricDataFormat);
            jau_append_string(sb, "\n        numOf_LongVerMetrics: %u", m_numberOfLongVerMetrics);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_VHEA_HPP_
