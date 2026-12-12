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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_OS2_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_OS2_HPP_

#include <string>

#include <jau/font/typecast2/ot/table/panose.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * OS/2 and Windows specific metrics (Up to version 4)
     *
     * The OS/2 table supplies metrics required by the OS/2 operating system
     * and the Windows character mapping APIs, plus OpenType specific information.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/os2
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class Os2Table final : public Table<Os2Table> {
      private:
        uint16_t m_version;
        int16_t m_xAvgCharWidth;
        uint16_t m_usWeightClass;
        uint16_t m_usWidthClass;
        uint16_t m_fsType;
        int16_t m_ySubscriptXSize;
        int16_t m_ySubscriptYSize;
        int16_t m_ySubscriptXOffset;
        int16_t m_ySubscriptYOffset;
        int16_t m_ySuperscriptXSize;
        int16_t m_ySuperscriptYSize;
        int16_t m_ySuperscriptXOffset;
        int16_t m_ySuperscriptYOffset;
        int16_t m_yStrikeoutSize;
        int16_t m_yStrikeoutPosition;
        int16_t m_sFamilyClass;
        Panose m_panose;
        uint32_t m_ulUnicodeRange1;
        uint32_t m_ulUnicodeRange2;
        uint32_t m_ulUnicodeRange3;
        uint32_t m_ulUnicodeRange4;
        uint32_t m_achVendorID; ///< Tag
        uint16_t m_fsSelection;
        uint16_t m_usFirstCharIndex;
        uint16_t m_usLastCharIndex;
        int16_t m_sTypoAscender;
        int16_t m_sTypoDescender;
        int16_t m_sTypoLineGap;
        uint16_t m_usWinAscent;
        uint16_t m_usWinDescent;
        uint32_t m_ulCodePageRange1;
        uint32_t m_ulCodePageRange2;
        int16_t m_sxHeight;
        int16_t m_sCapHeight;
        uint16_t m_usDefaultChar;
        uint16_t m_usBreakChar;
        uint16_t m_usMaxContext;

      public:
        constexpr Os2Table() noexcept = default;

        Os2Table(Os2Table &&) noexcept = default;
        Os2Table &operator=(Os2Table &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big ||
                !in.readU16(m_version) ||
                !in.readS16(m_xAvgCharWidth) ||
                !in.readU16(m_usWeightClass) ||
                !in.readU16(m_usWidthClass) ||
                !in.readU16(m_fsType) ||
                !in.readS16(m_ySubscriptXSize) ||
                !in.readS16(m_ySubscriptYSize) ||
                !in.readS16(m_ySubscriptXOffset) ||
                !in.readS16(m_ySubscriptYOffset) ||
                !in.readS16(m_ySuperscriptXSize) ||
                !in.readS16(m_ySuperscriptYSize) ||
                !in.readS16(m_ySuperscriptXOffset) ||
                !in.readS16(m_ySuperscriptYOffset) ||
                !in.readS16(m_yStrikeoutSize) ||
                !in.readS16(m_yStrikeoutPosition) ||
                !in.readS16(m_sFamilyClass))
            {
                invalidate();
                return false;
            }
            {
                uint8_t buf[10];
                if (10 != in.read(buf, 10)) {
                    invalidate();
                    return false;
                }
                m_panose = Panose(buf);
            }
            if (!in.readU32(m_ulUnicodeRange1) ||
                !in.readU32(m_ulUnicodeRange2) ||
                !in.readU32(m_ulUnicodeRange3) ||
                !in.readU32(m_ulUnicodeRange4) ||
                !in.readU32Raw(m_achVendorID) ||
                !in.readU16(m_fsSelection) ||
                !in.readU16(m_usFirstCharIndex) ||
                !in.readU16(m_usLastCharIndex) ||
                !in.readS16(m_sTypoAscender) ||
                !in.readS16(m_sTypoDescender) ||
                !in.readS16(m_sTypoLineGap) ||
                !in.readU16(m_usWinAscent) ||
                !in.readU16(m_usWinDescent) ||
                !in.readU32(m_ulCodePageRange1) ||
                !in.readU32(m_ulCodePageRange2))
            {
                invalidate();
                return false;
            }
            // OpenType 1.3
            if (m_version == 2) {
                if (!in.readS16(m_sxHeight) ||
                    !in.readS16(m_sCapHeight) ||
                    !in.readU16(m_usDefaultChar) ||
                    !in.readU16(m_usBreakChar) ||
                    !in.readU16(m_usMaxContext))
                {
                    invalidate();
                    return false;
                }
            }
            return setValid();
        }

      public:
        constexpr uint32_t type() const noexcept override { return OS_2; }

        constexpr uint16_t version() const noexcept { return m_version; }
        constexpr int32_t avgCharWidth() const noexcept { return m_xAvgCharWidth; }
        constexpr uint16_t weightClass() const noexcept { return m_usWeightClass; }
        constexpr uint16_t widthClass() const noexcept { return m_usWidthClass; }
        constexpr uint16_t licenseType() const noexcept { return m_fsType; }
        constexpr int32_t subscriptXSize() const noexcept { return m_ySubscriptXSize; }
        constexpr int32_t subscriptYSize() const noexcept { return m_ySubscriptYSize; }
        constexpr int32_t subscriptXOffset() const noexcept { return m_ySubscriptXOffset; }
        constexpr int32_t subscriptYOffset() const noexcept { return m_ySubscriptYOffset; }
        constexpr int32_t superscriptXSize() const noexcept { return m_ySuperscriptXSize; }
        constexpr int32_t superscriptYSize() const noexcept { return m_ySuperscriptYSize; }
        constexpr int32_t superscriptXOffset() const noexcept { return m_ySuperscriptXOffset; }
        constexpr int32_t superscriptYOffset() const noexcept { return m_ySuperscriptYOffset; }
        constexpr int32_t strikeoutSize() const noexcept { return m_yStrikeoutSize; }
        constexpr int32_t strikeoutPosition() const noexcept { return m_yStrikeoutPosition; }
        constexpr int32_t familyClass() const noexcept { return m_sFamilyClass; }
        constexpr const Panose &panose() const noexcept { return m_panose; }
        constexpr uint32_t unicodeRange1() const noexcept { return m_ulUnicodeRange1; }
        constexpr uint32_t unicodeRange2() const noexcept { return m_ulUnicodeRange2; }
        constexpr uint32_t unicodeRange3() const noexcept { return m_ulUnicodeRange3; }
        constexpr uint32_t unicodeRange4() const noexcept { return m_ulUnicodeRange4; }
        constexpr uint32_t vendorID() const noexcept { return m_achVendorID; }
        constexpr uint16_t selection() const noexcept { return m_fsSelection; }
        constexpr uint16_t firstCharIndex() const noexcept { return m_usFirstCharIndex; }
        constexpr uint16_t lastCharIndex() const noexcept { return m_usLastCharIndex; }
        constexpr int32_t typoAscender() const noexcept { return m_sTypoAscender; }
        constexpr int32_t typoDescender() const noexcept { return m_sTypoDescender; }
        constexpr int32_t typoLineGap() const noexcept { return m_sTypoLineGap; }
        constexpr int32_t winAscent() const noexcept { return m_usWinAscent; }
        constexpr int32_t winDescent() const noexcept { return m_usWinDescent; }
        constexpr uint32_t codePageRange1() const noexcept { return m_ulCodePageRange1; }
        constexpr uint32_t codePageRange2() const noexcept { return m_ulCodePageRange2; }
        constexpr int32_t xHeight() const noexcept { return m_sxHeight; }
        constexpr int32_t capHeight() const noexcept { return m_sCapHeight; }
        constexpr uint16_t defaultChar() const noexcept { return m_usDefaultChar; }
        constexpr uint16_t breakChar() const noexcept { return m_usBreakChar; }
        constexpr uint16_t maxContext() const noexcept { return m_usMaxContext; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2*jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'OS/2' Table - OS/2 and Windows Metrics\n---------------------------------------\n");
            jau_append_string(sb, "  'OS/2' version:      %u\n", m_version);
            jau_append_string(sb, "  xAvgCharWidth:       %d\n", m_xAvgCharWidth);
            jau_append_string(sb, "  usWeightClass:       %u\n", m_usWeightClass);
            jau_append_string(sb, "  usWidthClass:        %u\n", m_usWidthClass);
            jau_append_string(sb, "  fsType:              0x%04X\n", m_fsType);
            jau_append_string(sb, "  ySubscriptXSize:     %d\n", m_ySubscriptXSize);
            jau_append_string(sb, "  ySubscriptYSize:     %d\n", m_ySubscriptYSize);
            jau_append_string(sb, "  ySubscriptXOffset:   %d\n", m_ySubscriptXOffset);
            jau_append_string(sb, "  ySubscriptYOffset:   %d\n", m_ySubscriptYOffset);
            jau_append_string(sb, "  ySuperscriptXSize:   %d\n", m_ySuperscriptXSize);
            jau_append_string(sb, "  ySuperscriptYSize:   %d\n", m_ySuperscriptYSize);
            jau_append_string(sb, "  ySuperscriptXOffset: %d\n", m_ySuperscriptXOffset);
            jau_append_string(sb, "  ySuperscriptYOffset: %d\n", m_ySuperscriptYOffset);
            jau_append_string(sb, "  yStrikeoutSize:      %d\n", m_yStrikeoutSize);
            jau_append_string(sb, "  yStrikeoutPosition:  %d\n", m_yStrikeoutPosition);
            jau_append_string(sb, "  sFamilyClass:        %d    subclass = %d\n",
                              m_sFamilyClass >> 8, m_sFamilyClass & 0xff);
            jau_append_string(sb, "  PANOSE:              %s\n", m_panose.toString());
            jau_append_string(sb, "  Unicode Range 1( Bits 0 - 31 ): %08X\n", m_ulUnicodeRange1);
            jau_append_string(sb, "  Unicode Range 2( Bits 32- 63 ): %08X\n", m_ulUnicodeRange2);
            jau_append_string(sb, "  Unicode Range 3( Bits 64- 95 ): %08X\n", m_ulUnicodeRange3);
            jau_append_string(sb, "  Unicode Range 4( Bits 96-127 ): %08X\n", m_ulUnicodeRange4);
            jau_append_string(sb, "  achVendID:           '%s'\n", misc::toStringTag(m_achVendorID));
            jau_append_string(sb, "  fsSelection:         0x%04X\n", m_fsSelection);
            jau_append_string(sb, "  usFirstCharIndex:    0x%04X\n", m_usFirstCharIndex);
            jau_append_string(sb, "  usLastCharIndex:     0x%04X\n", m_usLastCharIndex);
            jau_append_string(sb, "  sTypoAscender:       %d\n", m_sTypoAscender);
            jau_append_string(sb, "  sTypoDescender:      %d\n", m_sTypoDescender);
            jau_append_string(sb, "  sTypoLineGap:        %d\n", m_sTypoLineGap);
            jau_append_string(sb, "  usWinAscent:         %u\n", m_usWinAscent);
            jau_append_string(sb, "  usWinDescent:        %u\n", m_usWinDescent);
            jau_append_string(sb, "  CodePage Range 1( Bits 0 - 31 ): %08X\n", m_ulCodePageRange1);
            jau_append_string(sb, "  CodePage Range 2( Bits 32- 63 ): %08X\n", m_ulCodePageRange2);
            if (m_version == 2) {
                jau_append_string(sb, "  sxHeight:            %d\n", m_sxHeight);
                jau_append_string(sb, "  sCapHeight:           %d\n", m_sCapHeight);
                jau_append_string(sb, "  usDefaultChar:       %u\n", m_usDefaultChar);
                jau_append_string(sb, "  usBreakChar:         %u\n", m_usBreakChar);
                jau_append_string(sb, "  usMaxContext:        %u\n", m_usMaxContext);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_OS2_HPP_
