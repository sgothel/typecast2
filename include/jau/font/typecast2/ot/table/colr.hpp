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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_COLR_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_COLR_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Color table - 'COLR'
     *
     * The COLR table stores the color layers of glyphs, referencing color
     * palettes, e.g. provided by the 'CPAL' table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/color
     * @see Cpal
     */
    class ColrTable final : public Table<ColrTable> {
      public:
        /**
         * Base glyph record of the 'COLR' table
         *
         * Associates a glyph with a contiguous range of layer records.
         * @see Colr
         */
        class BaseGlyphRecord final {
          private:
            bool m_valid = false;
            uint16_t m_gid;
            uint16_t m_firstLayerIndex;
            uint16_t m_numLayers;

          public:
            BaseGlyphRecord() noexcept = default;

            BaseGlyphRecord(const BaseGlyphRecord &) noexcept = default;
            BaseGlyphRecord &operator=(const BaseGlyphRecord &) noexcept = default;
            BaseGlyphRecord(BaseGlyphRecord &&) noexcept = default;
            BaseGlyphRecord &operator=(BaseGlyphRecord &&) noexcept = default;

            /**
             * Creates a base glyph record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseGlyphRecord(jau::io::ByteStream &in) noexcept {
                m_valid = in.readU16(m_gid) &&
                          in.readU16(m_firstLayerIndex) &&
                          in.readU16(m_numLayers);
            }

            bool isValid() const noexcept { return m_valid; }

            constexpr uint16_t gid() const noexcept { return m_gid; }
            constexpr uint16_t firstLayerIndex() const noexcept { return m_firstLayerIndex; }
            constexpr uint16_t numLayers() const noexcept { return m_numLayers; }
        };

        /**
         * Layer record of the 'COLR' table
         *
         * @see Colr
         */
        class LayerRecord final {
          private:
            bool m_valid = false;
            uint16_t m_gid;
            uint16_t m_paletteIndex;

          public:
            LayerRecord() noexcept = default;

            LayerRecord(const LayerRecord &) noexcept = default;
            LayerRecord &operator=(const LayerRecord &) noexcept = default;
            LayerRecord(LayerRecord &&) noexcept = default;
            LayerRecord &operator=(LayerRecord &&) noexcept = default;

            /**
             * Creates a layer record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            LayerRecord(jau::io::ByteStream &in) noexcept {
                m_valid = in.readU16(m_gid) &&
                          in.readU16(m_paletteIndex);
            }

            bool isValid() const noexcept { return m_valid; }

            constexpr uint16_t gid() const noexcept { return m_gid; }
            constexpr uint16_t paletteIndex() const noexcept { return m_paletteIndex; }
        };

      private:
        uint16_t m_version;
        uint16_t m_numBaseGlyphRecords;
        uint32_t m_offsetBaseGlyphRecord;
        uint32_t m_offsetLayerRecord;
        uint16_t m_numLayerRecords;
        std::vector<BaseGlyphRecord> m_baseGlyphRecords;
        std::vector<LayerRecord> m_layerRecords;

      public:
        constexpr ColrTable() noexcept = default;

        ColrTable(ColrTable &&) noexcept = default;
        ColrTable &operator=(ColrTable &&) noexcept = default;

        /**
         * Creates a 'COLR' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_numBaseGlyphRecords) ||
                !in.readU32(m_offsetBaseGlyphRecord) ||
                !in.readU32(m_offsetLayerRecord) ||
                !in.readU16(m_numLayerRecords)) {
                invalidate();
                return false;
            }

            size_t byteCount = 14;
            if (byteCount < m_offsetBaseGlyphRecord) {
                const size_t skip = m_offsetBaseGlyphRecord - byteCount;
                if (skip != in.discard(skip)) {
                    invalidate();
                    return false;
                }
            }
            const size_t numBaseGlyphRecords = m_numBaseGlyphRecords;
            if (!reserve_noexcept(numBaseGlyphRecords, m_baseGlyphRecords)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < numBaseGlyphRecords; ++i) {
                BaseGlyphRecord record(in);
                if (!record.isValid()) {
                    invalidate();
                    return false;
                }
                m_baseGlyphRecords.push_back(record);
                byteCount += 6;
            }
            if (byteCount < m_offsetLayerRecord) {
                const size_t skip = m_offsetLayerRecord - byteCount;
                if (skip != in.discard(skip)) {
                    invalidate();
                    return false;
                }
            }
            const size_t numLayerRecords = m_numLayerRecords;
            if (!reserve_noexcept(numLayerRecords, m_layerRecords)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < numLayerRecords; ++i) {
                LayerRecord record(in);
                if (!record.isValid()) {
                    invalidate();
                    return false;
                }
                m_layerRecords.push_back(record);
            }
            return setValid();
        }

      protected:
        constexpr void invalidate_impl() noexcept final {
            m_numBaseGlyphRecords = 0;
            m_numLayerRecords = 0;
            m_baseGlyphRecords.clear();
            m_layerRecords.clear();
        }

      public:
        constexpr uint32_t type() const noexcept override { return COLR; }

        /// uint16 version number
        constexpr uint16_t version() const noexcept { return m_version; }

        constexpr const std::vector<BaseGlyphRecord> &baseGlyphRecords() const noexcept { return m_baseGlyphRecords; }

        constexpr const std::vector<LayerRecord> &layerRecords() const noexcept { return m_layerRecords; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'COLR' Table\n------------\nBase Glyph Records\n");
            for (const BaseGlyphRecord &record : m_baseGlyphRecords) {
                jau_append_string(sb, "%u : %u, %u\n", record.gid(), record.firstLayerIndex(), record.numLayers());
            }
            jau_append_string(sb, "\nLayer Records\n");
            for (const LayerRecord &record : m_layerRecords) {
                jau_append_string(sb, "%u : %u\n", record.gid(), record.paletteIndex());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_COLR_HPP_
