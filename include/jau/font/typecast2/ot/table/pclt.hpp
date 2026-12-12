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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_PCLT_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_PCLT_HPP_

#include <array>
#include <cstdint>
#include <string>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * PCL 5 Table - 'PCLT'
     *
     * The PCL 5 table contains font metrics and style information for the
     * HP Printer Command Language.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/pclt
     */
    class PcltTable final : public Table<PcltTable> {
      private:
        uint32_t m_version;
        uint32_t m_fontNumber;
        uint16_t m_pitch;
        uint16_t m_xHeight;
        uint16_t m_style;
        uint16_t m_typeFamily;
        uint16_t m_capHeight;
        uint16_t m_symbolSet;
        std::array<uint8_t, 16> m_typeface;
        std::array<uint8_t, 8> m_characterComplement;
        std::array<uint8_t, 6> m_fileName;
        uint8_t m_strokeWeight;
        uint8_t m_widthType;
        int8_t m_serifStyle;
        int8_t m_reserved;

      public:
        constexpr PcltTable() noexcept = default;

        PcltTable(PcltTable &&) noexcept = default;
        PcltTable &operator=(PcltTable &&) noexcept = default;

        /**
         * Creates a 'PCLT' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_version) ||
                !in.readU32(m_fontNumber) ||
                !in.readU16(m_pitch) ||
                !in.readU16(m_xHeight) ||
                !in.readU16(m_style) ||
                !in.readU16(m_typeFamily) ||
                !in.readU16(m_capHeight) ||
                !in.readU16(m_symbolSet)) {
                invalidate();
                return false;
            }
            if (m_typeface.size() != in.read(m_typeface.data(), m_typeface.size())) {
                invalidate();
                return false;
            }
            if (m_characterComplement.size() != in.read(m_characterComplement.data(), m_characterComplement.size())) {
                invalidate();
                return false;
            }
            if (m_fileName.size() != in.read(m_fileName.data(), m_fileName.size())) {
                invalidate();
                return false;
            }
            if (!in.readU8(m_strokeWeight) ||
                !in.readU8(m_widthType) ||
                !in.readS8(m_serifStyle) ||
                !in.readS8(m_reserved)) {
                invalidate();
                return false;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_fontNumber = 0;
        }

      public:
        constexpr uint32_t type() const noexcept final { return PCLT; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'PCLT' Table - Printer Command Language Table\n---------------------------------------------");
            jau_append_string(sb, "\n        version:             0x%X", m_version);
            jau_append_string(sb, "\n        fontNumber:          %u (0x%X)", m_fontNumber, m_fontNumber);
            jau_append_string(sb, "\n        pitch:               %u", m_pitch);
            jau_append_string(sb, "\n        xHeight:             %u", m_xHeight);
            jau_append_string(sb, "\n        style:               0x%X", m_style);
            jau_append_string(sb, "\n        typeFamily:          0x%X %u", m_typeFamily >> 12, m_typeFamily & 0xfffu);
            jau_append_string(sb, "\n        capHeight:           %u", m_capHeight);
            jau_append_string(sb, "\n        symbolSet:           %u", m_symbolSet);
            jau_append_string(sb, "\n        typeFace:            %s", std::string(m_typeface.begin(), m_typeface.end()));
            jau_append_string(sb, "\n        characterComplement  0x%X", m_characterComplement[0]);
            jau_append_string(sb, "\n        fileName:            %s", std::string(m_fileName.begin(), m_fileName.end()));
            jau_append_string(sb, "\n        strokeWeight:        %u", m_strokeWeight);
            jau_append_string(sb, "\n        widthType:           %u", m_widthType);
            jau_append_string(sb, "\n        serifStyle:          %d", m_serifStyle);
            jau_append_string(sb, "\n        reserved:            %d", m_reserved);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_PCLT_HPP_
