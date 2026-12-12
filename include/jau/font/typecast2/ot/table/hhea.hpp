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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_HHEA_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_HHEA_HPP_

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {
    /**
     * Horizontal Header Table
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/hhea
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class HheaTable final : public Table<HheaTable> {
      private:
        uint32_t m_version;
        int16_t m_ascender;
        int16_t m_descender;
        int16_t m_lineGap;
        uint16_t m_advanceWidthMax;
        int16_t m_minLeftSideBearing;
        int16_t m_minRightSideBearing;
        int16_t m_xMaxExtent;
        int16_t m_caretSlopeRise;
        int16_t m_caretSlopeRun;
        int16_t m_metricDataFormat;
        uint16_t m_numberOfHMetrics;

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
        constexpr HheaTable() noexcept = default;

        HheaTable(HheaTable &&) noexcept = default;
        HheaTable &operator=(HheaTable &&) noexcept = default;

        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_version) ||
                !in.readS16(m_ascender) ||
                !in.readS16(m_descender) ||
                !in.readS16(m_lineGap) ||
                !in.readU16(m_advanceWidthMax) ||
                !in.readS16(m_minLeftSideBearing) ||
                !in.readS16(m_minRightSideBearing) ||
                !in.readS16(m_xMaxExtent) ||
                !in.readS16(m_caretSlopeRise) ||
                !in.readS16(m_caretSlopeRun) ||
                !readReserved(in) ||
                !in.readS16(m_metricDataFormat) ||
                !in.readU16(m_numberOfHMetrics))
            {
                invalidate();
                return false;
            }
            return setValid();
        }

      public:
        constexpr uint32_t type() const noexcept final { return HHEA; }

        float version() const noexcept { return fixed::floatValue(m_version); }

        constexpr int32_t ascender() const noexcept { return m_ascender; }
        constexpr int32_t descender() const noexcept { return m_descender; }
        constexpr int32_t lineGap() const noexcept { return m_lineGap; }
        constexpr int32_t advanceWidthMax() const noexcept { return m_advanceWidthMax; }
        constexpr int32_t minLeftSideBearing() const noexcept { return m_minLeftSideBearing; }
        constexpr int32_t minRightSideBearing() const noexcept { return m_minRightSideBearing; }
        constexpr int32_t xMaxExtent() const noexcept { return m_xMaxExtent; }
        constexpr int32_t caretSlopeRise() const noexcept { return m_caretSlopeRise; }
        constexpr int32_t caretSlopeRun() const noexcept { return m_caretSlopeRun; }
        constexpr int32_t metricDataFormat() const noexcept { return m_metricDataFormat; }
        constexpr uint16_t numberOfHMetrics() const noexcept { return m_numberOfHMetrics; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity+1);
            jau_append_string(sb, "'hhea' Table - Horizontal Header\n--------------------------------");
            jau_append_string(sb, "\n        'hhea' version:       %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n        yAscender:            %d", m_ascender);
            jau_append_string(sb, "\n        yDescender:           %d", m_descender);
            jau_append_string(sb, "\n        yLineGap:             %d", m_lineGap);
            jau_append_string(sb, "\n        advanceWidthMax:      %u", m_advanceWidthMax);
            jau_append_string(sb, "\n        minLeftSideBearing:   %d", m_minLeftSideBearing);
            jau_append_string(sb, "\n        minRightSideBearing:  %d", m_minRightSideBearing);
            jau_append_string(sb, "\n        xMaxExtent:           %d", m_xMaxExtent);
            jau_append_string(sb, "\n        horizCaretSlopeNum:   %d", m_caretSlopeRise);
            jau_append_string(sb, "\n        horizCaretSlopeDenom: %d", m_caretSlopeRun);
            jau_append_string(sb, "\n        metricDataFormat:     %d", m_metricDataFormat);
            jau_append_string(sb, "\n        numOf_LongHorMetrics: %u", m_numberOfHMetrics);
            return sb;
        }
    };

} // namespace jau::font::typecast2::ot::table

#endif // JAU_FONT_TYPECAST_OT_TABLE_HHEA_HPP_
