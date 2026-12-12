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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_CPAL_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_CPAL_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Color Palette table - 'CPAL'
     *
     * The CPAL table defines a set of color palettes, each palette referencing
     * a set of color records.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/cpal
     */
    class CpalTable final : public Table<CpalTable> {
      public:
        /**
         * Single color record of the 'CPAL' table
         *
         * @see Cpal
         */
        class ColorRecord final : public Validity<ColorRecord> {
          private:
            uint8_t m_blue;
            uint8_t m_green;
            uint8_t m_red;
            uint8_t m_alpha;

          public:
            ColorRecord() noexcept = default;

            ColorRecord(const ColorRecord &) noexcept = default;
            ColorRecord &operator=(const ColorRecord &) noexcept = default;
            ColorRecord(ColorRecord &&) noexcept = default;
            ColorRecord &operator=(ColorRecord &&) noexcept = default;

            /**
             * Creates a color record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            ColorRecord(jau::io::ByteStream &in) noexcept {
                if (4 == in.read(&m_blue, 4)) { // BGRA
                    setValid();
                }
            }

          public:
            constexpr uint8_t blue() const noexcept { return m_blue; }
            constexpr uint8_t green() const noexcept { return m_green; }
            constexpr uint8_t red() const noexcept { return m_red; }
            constexpr uint8_t alpha() const noexcept { return m_alpha; }
        };

      private:
        uint16_t m_version;
        uint16_t m_numPaletteEntries;
        uint16_t m_numPalette;
        uint16_t m_numColorRecords;
        uint32_t m_offsetFirstColorRecord = misc::npos;
        std::vector<uint16_t> m_colorRecordIndices;
        uint32_t m_offsetPaletteTypeArray = misc::npos;        ///< misc::npos if not present, i.e. version 0
        uint32_t m_offsetPaletteLabelArray = misc::npos;       ///< misc::npos if not present, i.e. version 0
        uint32_t m_offsetPaletteEntryLabelArray = misc::npos;  ///< misc::npos if not present, i.e. version 0
        std::vector<ColorRecord> m_colorRecords;

      public:
        CpalTable() noexcept = default;

        CpalTable(CpalTable &&) noexcept = default;
        CpalTable &operator=(CpalTable &&) noexcept = default;

        /**
         * Creates a 'CPAL' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            invalidate("read start");
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_numPaletteEntries) ||
                !in.readU16(m_numPalette) ||
                !in.readU16(m_numColorRecords) ||
                !in.readU32(m_offsetFirstColorRecord)) {
                invalidate();
                return false;
            }

            uint32_t byteCount = 12;
            const size_t numPalette = m_numPalette;
            if (!reserve_noexcept(numPalette, m_colorRecordIndices)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < numPalette; ++i) {
                uint16_t index;
                if (!in.readU16(index)) {
                    invalidate();
                    return false;
                }
                m_colorRecordIndices.push_back(index);
                byteCount += 2;
            }
            if (1 == m_version) {
                if (!in.readU32(m_offsetPaletteTypeArray) ||
                    !in.readU32(m_offsetPaletteLabelArray) ||
                    !in.readU32(m_offsetPaletteEntryLabelArray)) {
                    invalidate();
                    return false;
                }
                byteCount += 12;
            }

            if (byteCount < m_offsetFirstColorRecord) {
                const uint32_t skip = m_offsetFirstColorRecord - byteCount;
                if (skip != in.discard(skip)) {
                    invalidate();
                    return false;
                }
            }

            if (m_numColorRecords > 0u) {
                const size_t numColorRecords = m_numColorRecords;
                if (!reserve_noexcept(numColorRecords, m_colorRecords)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numColorRecords; ++i) {
                    ColorRecord record(in);
                    if (!record.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_colorRecords.push_back(record);
                }
            }

            if (1 == m_version) {
                // TODO find some sample version 1 content
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numPaletteEntries = 0;
            m_numPalette = 0;
            m_numColorRecords = 0;
            m_offsetFirstColorRecord = misc::npos;
            m_colorRecordIndices.clear();
            m_offsetPaletteTypeArray = misc::npos;
            m_offsetPaletteLabelArray = misc::npos;
            m_offsetPaletteEntryLabelArray = misc::npos;
            m_colorRecords.clear();
        }

      public:
        constexpr uint32_t type() const noexcept override { return CPAL; }

        /// Number of palette entries, i.e. the number of color records per palette.
        constexpr uint16_t numPaletteEntries() const noexcept { return m_numPaletteEntries; }

        constexpr const std::vector<uint16_t> &colorRecordIndices() const noexcept { return m_colorRecordIndices; }

        constexpr const std::vector<ColorRecord> &colorRecords() const noexcept { return m_colorRecords; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'CPAL' Table\n------------\nColor Record Indices\n");
            for (size_t i = 0; i < m_colorRecordIndices.size(); ++i) {
                jau_append_string(sb, "%u: %u\n", uint32_t(i), m_colorRecordIndices[i]);
            }
            jau_append_string(sb, "\nColor Records\n");
            for (size_t i = 0; i < m_colorRecords.size(); ++i) {
                const ColorRecord &record = m_colorRecords[i];
                jau_append_string(sb, "%u: B: %3u, G: %3u, R: %3u, A: %3u\n",
                                  uint32_t(i), record.blue(), record.green(), record.red(), record.alpha());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_CPAL_HPP_
