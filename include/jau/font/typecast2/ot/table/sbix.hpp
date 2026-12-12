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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_SBIX_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_SBIX_HPP_

#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "jau/debug.hpp"
#include "jau/font/typecast2/misc/typetools.hpp"

#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Standard Bitmap Graphics table - 'sbix'
     *
     * This table provides access to bitmap data in a standard graphics format
     * (such as PNG, JPEG, TIFF).
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/sbix
     */
    class SbixTable final : public Table<SbixTable> {
      public:
        /**
         * Single glyph image data record of a strike
         *
         * @see Strike
         */
        class GlyphDataRecord final {
          private:
            bool m_valid = false;
            int16_t m_originOffsetX;
            int16_t m_originOffsetY;
            uint32_t m_graphicType;
            std::vector<uint8_t> m_data;

          public:
            /**
             * PNG graphic type 'png '
             * @see graphicType()
             */
            static constexpr uint32_t PNG = 0x706E6720u;

            GlyphDataRecord() noexcept = default;

            GlyphDataRecord(const GlyphDataRecord &) noexcept = default;
            GlyphDataRecord &operator=(const GlyphDataRecord &) noexcept = default;
            GlyphDataRecord(GlyphDataRecord &&) noexcept = default;
            GlyphDataRecord &operator=(GlyphDataRecord &&) noexcept = default;

            /**
             * Creates a glyph data record from binary encoding.
             *
             * @param in byte-stream positioned at the start of this record, must be in big-endian mode
             * @param dataLength number of graphic data bytes to read
             */
            GlyphDataRecord(jau::io::ByteStream &in, const size_t dataLength) noexcept {
                if (!in.readS16(m_originOffsetX) ||
                    !in.readS16(m_originOffsetY) ||
                    !in.readU32Raw(m_graphicType)) {
                    return;
                }

                // Check the graphicType is valid
                if (m_graphicType != PNG) {
                    jau::fprintf_sc(stderr, "Sbix: Invalid graphicType: 0x%08X '%s'\n", m_graphicType, misc::toStringTag(m_graphicType));
                    if( dataLength != in.discard(dataLength)) {
                        return; // I/O
                    }
                    m_valid = true; // keep going
                    return;
                }

                if (dataLength > 0) {
                    if (!resize_noexcept(dataLength, m_data)) {
                        return;
                    }
                    if (dataLength != in.read(m_data.data(), dataLength)) {
                        jau::fprintf_sc(stderr, "Sbix: Reading too much data\n");
                        return;
                    }
                }
                m_valid = true;
            }

            bool isValid() const noexcept { return m_valid; }

            constexpr int16_t originOffsetX() const noexcept { return m_originOffsetX; }
            constexpr int16_t originOffsetY() const noexcept { return m_originOffsetY; }

            /// Graphic type as four-character code, currently only PNG is supported.
            constexpr uint32_t graphicType() const noexcept { return m_graphicType; }

            constexpr const std::vector<uint8_t> &data() const noexcept { return m_data; }
        };

        /**
         * Single strike of the 'sbix' table, i.e. all glyph images of one PPEM/resolution pair
         *
         * @see Sbix
         */
        class Strike final {
          private:
            static constexpr bool DEBUG_PRINT = false;

            bool m_valid = false;
            uint32_t m_baseOffset;  ///< Absolute offset of this strike within the table
            uint16_t m_ppem;
            uint16_t m_resolution;
            std::vector<uint32_t> m_glyphDataOffsets;  ///< numGlyphs + 1 offsets, relative to m_baseOffset
            std::vector<GlyphDataRecord> m_glyphDataRecords;

          public:
            Strike() noexcept = default;

            Strike(const Strike &) = default;
            Strike &operator=(const Strike &) = default;
            Strike(Strike &&) noexcept = default;
            Strike &operator=(Strike &&) noexcept = default;

            /**
             * Creates a strike from binary encoding.
             *
             * @param in byte-stream positioned at the start of this strike, must be in big-endian mode
             * @param strikeOffset absolute offset of this strike within the 'sbix' table,
             *                   all glyph data offsets are relative to it
             * @param numGlyphs number of glyphs of the corresponding font
             */
            Strike(jau::io::ByteStream &in, const uint32_t strikeOffset, const uint16_t numGlyphs) noexcept
            : m_baseOffset(strikeOffset)
            {
                if (!in.readU16(m_ppem) ||
                    !in.readU16(m_resolution)) {
                    return;
                }
                const size_t numOffsets = numGlyphs + 1;
                if (!reserve_noexcept(numOffsets, m_glyphDataOffsets) ||
                    !reserve_noexcept(numGlyphs, m_glyphDataRecords)) {
                    return;
                }
                for (size_t i = 0; i < numOffsets; ++i) {
                    uint32_t offset;
                    if (!in.readU32(offset)) {
                        return;
                    }
                    m_glyphDataOffsets.push_back(offset);
                }

                if (!resize_noexcept(numGlyphs, m_glyphDataRecords)) {
                    return;
                }
                for (size_t i = 0; i < numGlyphs; ++i) {
                    const uint32_t off0 = m_glyphDataOffsets[i];
                    const uint32_t off1 = m_glyphDataOffsets[i + 1];
                    if (off1 > off0) {
                        const size_t dataLength = off1 - off0;
                        if constexpr (DEBUG_PRINT) {
                            jau::fprintf_sc(stderr, "Sbix: Skip: %u\n", off0);
                        }
                        if (off0 != in.seek(strikeOffset + off0)) {
                            return;
                        }
                        GlyphDataRecord record(in, dataLength);
                        if (!record.isValid()) {
                            return;
                        }
                        m_glyphDataRecords[i] = std::move(record);
                    }
                }
                if constexpr (DEBUG_PRINT) {
                    jau::fprintf_sc(stderr, "Sbix: Loaded Strike: ppem = %u, resolution = %u\n", m_ppem, m_resolution);
                }
                m_valid = true;
            }

            bool isValid() const noexcept { return m_valid; }

            /// Pixels per EM of this strike.
            constexpr uint16_t ppem() const noexcept { return m_ppem; }

            /// Resolution of this strike in PPI.
            constexpr uint16_t resolution() const noexcept { return m_resolution; }

            /// Absolute offset of this strike within the `sbix` table
            constexpr uint32_t baseOffset() const noexcept { return m_baseOffset; }

            /// Number of glyphs
            constexpr uint16_t numGlyphs() const noexcept { return uint16_t(m_glyphDataRecords.size()); }

            /// Return glyph data offsets, i.e.: numGlyphs() + 1 offsets, relative to baseOffset()
            constexpr const std::vector<uint32_t> & glyphDataOffsets() const noexcept { return m_glyphDataOffsets; }

            /// Return numGlyphs() glyph data records
            constexpr const std::vector<GlyphDataRecord> & glyphDataRecords() const noexcept { return m_glyphDataRecords; }

            /**
             * Returns the glyph data record of glyph i,
             * nullptr if out of range or if the glyph has no image data.
             */
            const GlyphDataRecord *glyphDataRecord(const uint32_t i) const noexcept {
                if (i < m_glyphDataRecords.size()) {
                    const GlyphDataRecord &r = m_glyphDataRecords[i];
                    return r.isValid() ? &r : nullptr;
                }
                return nullptr;
            }

            std::string toString() const noexcept {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "ppem: %u, resolution: %u", m_ppem, m_resolution);
                return sb;
            }
        };

      private:
        uint16_t m_version;
        uint16_t m_flags;
        uint32_t m_numStrikes;
        std::vector<uint32_t> m_strikeOffsets;
        std::vector<Strike> m_strikes;

      public:
        constexpr SbixTable() noexcept = default;

        SbixTable(SbixTable &&) noexcept = default;
        SbixTable &operator=(SbixTable &&) noexcept = default;

        /**
         * Creates an 'sbix' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length total table length in bytes
         * @param maxp 'maxp' table, providing numGlyphs for the strike glyph data records
         */
        bool read(jau::io::ByteStream &in, const uint32_t length, const MaxpTable &mptl) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            // Load entire table into a buffer, since the strikes are accessed via absolute offsets
            io::secure_vector<uint8_t> buffer;
            if (!resize_noexcept(length, buffer) || length != in.read(buffer.data(), length)) {
                invalidate();
                return false;
            }
            jau::io::ByteStream_SecMemory dis(std::move(buffer), jau::io::iomode_t::read, lb_endian_t::big);

            if (!dis.readU16(m_version) ||
                !dis.readU16(m_flags) ||
                !dis.readU32(m_numStrikes)) {
                invalidate();
                return false;
            }
            const uint32_t numStrikes = m_numStrikes;
            if (!reserve_noexcept(numStrikes, m_strikeOffsets) ||
                !reserve_noexcept(numStrikes, m_strikes)) {
                invalidate();
                return false;
            }
            for (uint32_t i = 0; i < numStrikes; ++i) {
                uint32_t offset;
                if (!dis.readU32(offset)) {
                    invalidate();
                    return false;
                }
                m_strikeOffsets.push_back(offset);
            }

            for (uint32_t i = 0; i < numStrikes; ++i) {
                const uint32_t offset = m_strikeOffsets[i];
                if (dis.seek(offset) != offset) {
                    invalidate();
                    return false;
                }
                Strike strike(dis, offset, mptl.numGlyphs());
                if (!strike.isValid()) {
                    invalidate();
                    return false;
                }
                m_strikes.push_back(std::move(strike));
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numStrikes = 0;
            m_strikeOffsets.clear();
            m_strikes.clear();
        }

      public:
        constexpr uint32_t type() const noexcept final { return SBIX; }

        /// Number of strikes.
        constexpr uint32_t numStrikes() const noexcept { return m_numStrikes; }

        constexpr const std::vector<Strike> &strikes() const noexcept { return m_strikes; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'sbix' Table - Standard Bitmap Graphics\n---------------------------------------");
            jau_append_string(sb, "\n        version:    %u", m_version);
            jau_append_string(sb, "\n        flags:      0x%X", m_flags);
            jau_append_string(sb, "\n        strikes:    %u", m_numStrikes);
            for (size_t i = 0; i < m_strikes.size(); ++i) {
                jau_append_string(sb, "\n\n  Strike %u\n  %s", uint32_t(i), m_strikes[i].toString());
                const std::vector<GlyphDataRecord> & records = m_strikes[i].glyphDataRecords();
                for (size_t j = 0; j < records.size(); ++j) {
                    jau_append_string(sb, "\n    glyph %u: %zu bytes", uint32_t(j), records[j].data().size());
                }
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_SBIX_HPP_
