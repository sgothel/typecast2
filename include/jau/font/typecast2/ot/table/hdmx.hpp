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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_HDMX_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_HDMX_HPP_

#include <string>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * The Horizontal Device Metrics table for TrueType outlines.
     *
     * This stores integer advance widths scaled to specific pixel sizes.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/hdmx
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class HdmxTable final : public Table<HdmxTable> {
      public:
        /// Single 'hdmx' device record: pixel size, max width and per-glyph widths
        class DeviceRecord {
          private:
            bool m_valid = false;
            uint8_t m_pixelSize;
            uint8_t m_maxWidth;
            std::vector<uint8_t> m_widths;

          public:
            DeviceRecord() noexcept = default;

            DeviceRecord(const DeviceRecord &) = default;
            DeviceRecord &operator=(const DeviceRecord &) = default;
            DeviceRecord(DeviceRecord &&) noexcept = default;
            DeviceRecord &operator=(DeviceRecord &&) noexcept = default;

            bool read(jau::io::ByteStream &in, const size_t numGlyphs) noexcept {
                if (!in.readU8(m_pixelSize) || !in.readU8(m_maxWidth)) {
                    return false;
                }
                if (numGlyphs>0) {
                    if (!resize_noexcept(numGlyphs, m_widths)) {
                        return false;
                    }
                    if (numGlyphs != in.read(&m_widths[0], numGlyphs)) {
                        return false;
                    }
                }
                m_valid = true;
                return true;
            }

            bool isValid() const noexcept { return m_valid; }

            constexpr uint8_t pixelSize() const noexcept { return m_pixelSize; }
            constexpr uint8_t maxWidth() const noexcept { return m_maxWidth; }
            constexpr const std::vector<uint8_t> &widths() const noexcept { return m_widths; }
            constexpr uint8_t width(const size_t glyphidx) const noexcept {
                return glyphidx < m_widths.size() ? m_widths[glyphidx] : 0;
            }
        };

      private:
        uint16_t m_version;
        uint16_t m_numRecords;
        uint32_t m_sizeDeviceRecords;
        std::vector<DeviceRecord> m_records;
        uint32_t m_length;

      public:
        constexpr HdmxTable() noexcept = default;

        HdmxTable(HdmxTable &&) noexcept = default;
        HdmxTable &operator=(HdmxTable &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         * @param length total table length in bytes, used for toString() only
         * @param maxp 'maxp' table, providing numGlyphs for the device record widths
         */
        bool read(jau::io::ByteStream &in, const uint32_t length, const MaxpTable &mptl) noexcept
        {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            m_length = length;
            if (!in.readU16(m_version) ||
                !in.readU16(m_numRecords) ||
                !in.readU32(m_sizeDeviceRecords))
            {
                invalidate();
                return false;
            }
            if (m_numRecords > 0) {
                const size_t numGlyphs = mptl.numGlyphs();
                const size_t numRecords = m_numRecords;
                if (!resize_noexcept(numRecords, m_records)) {
                    invalidate();
                    return false;
                }
                for (DeviceRecord & r : m_records) {
                    r.read(in, numGlyphs);
                    if (!r.isValid()) {
                        invalidate();
                        return false;
                    }
                }
            }
            return setValid();
        }

      protected:
        constexpr void invalidate_impl() noexcept final {
            m_length = 0;
            m_numRecords = 0;
            m_sizeDeviceRecords = 0;
            m_records.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return HDMX; }

        constexpr uint16_t numberOfRecords() const noexcept { return m_numRecords; }
        constexpr uint32_t sizeDeviceRecords() const noexcept { return m_sizeDeviceRecords; }
        constexpr const std::vector<DeviceRecord> &records() const noexcept { return m_records; }
        const DeviceRecord &record(const size_t i) const noexcept {
            static const DeviceRecord emptyDeviceRecord{};
            return i < m_records.size() ? m_records[i] : emptyDeviceRecord;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'hdmx' Table - Horizontal Device Metrics\n----------------------------------------\n");
            jau_append_string(sb, "Size = %u bytes\n", m_length);
            jau_append_string(sb, "\t'hdmx' version:         %u\n", m_version);
            jau_append_string(sb, "\t# device records:       %u\n", m_numRecords);
            jau_append_string(sb, "\tRecord length:          %u\n", m_sizeDeviceRecords);
            for (size_t i = 0; i < m_records.size(); ++i) {
                const DeviceRecord &rec = m_records[i];
                jau_append_string(sb, "\tDevRec %u: ppem = %d, maxWid = %d\n",
                                  i, rec.pixelSize(), rec.maxWidth());
                const auto &widths = rec.widths();
                for (size_t j = 0; j < widths.size(); ++j) {
                    jau_append_string(sb, "    %u.   %d\n", j, widths[j]);
                }
                jau_append_string(sb, "\n\n");
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_HDMX_HPP_
