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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_HEAD_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_HEAD_HPP_

#include <string>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Font Header Table
     *
     * This table gives global information about the font. The bounding box values
     * (@see xMin(), @see xMax(), @see yMin(), @see yMax()) should be computed using
     * only glyphs that have contours. Glyphs with no contours should be ignored
     * for the purposes of these calculations.
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/head
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class HeadTable final : public Table<HeadTable> {
      private:
        uint16_t m_majorVersion;
        uint16_t m_minorVersion;
        int32_t m_fontRevision;
        uint32_t m_checkSumAdjustment;
        uint32_t m_magicNumber;
        uint16_t m_flags;
        uint16_t m_unitsPerEm;
        int64_t m_created;
        int64_t m_modified;
        int16_t m_xMin;
        int16_t m_yMin;
        int16_t m_xMax;
        int16_t m_yMax;
        uint16_t m_macStyle;
        uint16_t m_lowestRecPPEM;
        int16_t m_fontDirectionHint;
        int16_t m_indexToLocFormat;
        int16_t m_glyphDataFormat;

      public:
        /**
         * @see magicNumber()
         */
        static constexpr uint32_t MAGIC = 0x5F0F3CF5u;

        /**
         * @see majorVersion()
         */
        static constexpr uint16_t MAJOR_VERSION = 1;

        /**
         * @see minorVersion()
         */
        static constexpr uint16_t MINOR_VERSION = 0;

        /**
         * @see glyphDataFormat()
         */
        static constexpr int16_t GLYPH_DATA_FORMAT = 0;

        /**
         * 0: Fully mixed directional glyphs;
         * @see fontDirectionHint()
         */
        static constexpr int16_t FONT_DIRECTION_MIXED = 0;

        /**
         * 1: Only strongly left to right;
         * @see fontDirectionHint()
         */
        static constexpr int16_t FONT_DIRECTION_LEFT_TO_RIGHT = 1;

        /**
         * 2: Like 1 but also contains neutrals;
         * @see fontDirectionHint()
         */
        static constexpr int16_t FONT_DIRECTION_LEFT_TO_RIGHT_AND_NEUTRAL = 2;

        /**
         * -1: Only strongly right to left;
         * @see fontDirectionHint()
         */
        static constexpr int16_t FONT_DIRECTION_RIGHT_TO_LEFT = -1;

        /**
         * -2: Like -1 but also contains neutrals.
         * @see fontDirectionHint()
         */
        static constexpr int16_t FONT_DIRECTION_RIGHT_TO_LEFT_AND_NEUTRAL = -2;

        constexpr HeadTable() noexcept = default;

        HeadTable(HeadTable &&) noexcept = default;
        HeadTable &operator=(HeadTable &&) noexcept = default;

        /**
         * Reads a Head table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big ||
                !in.readU16(m_majorVersion) ||
                !in.readU16(m_minorVersion) ||
                !in.readS32(m_fontRevision) ||
                !in.readU32(m_checkSumAdjustment) ||
                !in.readU32(m_magicNumber) ||
                !in.readU16(m_flags) ||
                !in.readU16(m_unitsPerEm) ||
                !in.readS64(m_created) ||
                !in.readS64(m_modified) ||
                !in.readS16(m_xMin) ||
                !in.readS16(m_yMin) ||
                !in.readS16(m_xMax) ||
                !in.readS16(m_yMax) ||
                !in.readU16(m_macStyle) ||
                !in.readU16(m_lowestRecPPEM) ||
                !in.readS16(m_fontDirectionHint) ||
                !in.readS16(m_indexToLocFormat) ||
                !in.readS16(m_glyphDataFormat))
            {
                invalidate();
                return false;
            }
            return setValid();
        }

      public:
        constexpr uint32_t type() const noexcept final { return HEAD; }

        /**
         * uint16     majorVersion     Major version number of the font header table — set to @see MAJOR_VERSION.
         */
        constexpr uint16_t majorVersion() const noexcept { return m_majorVersion; }

        /**
         * uint16     minorVersion     Minor version number of the font header table — set to @see MINOR_VERSION.
         */
        constexpr uint16_t minorVersion() const noexcept { return m_minorVersion; }

        /**
         * Composed version number from majorVersion() and minorVersion().
         */
        constexpr uint32_t versionNumber() const noexcept {
            return (static_cast<uint32_t>(m_majorVersion) << 16) | m_minorVersion;
        }

        /**
         * Printable version number.
         *
         * @see majorVersion()
         * @see minorVersion()
         */
        std::string version() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "%u.%u", m_majorVersion, m_minorVersion);
            return sb;
        }

        /**
         * Fixed 16.16, set by font manufacturer.
         *
         * For historical reasons, the fontRevision value contained in this table is
         * not used by Windows to determine the version of a font. Instead, Windows
         * evaluates the version string (ID 5) in the 'name' table.
         */
        float fontRevision() const noexcept { return fixed::floatValue(m_fontRevision); }

        /**
         * uint32
         *
         * To compute: set it to 0, sum the entire font as uint32, then store
         * 0xB1B0AFBA - sum.
         *
         * If the font is used as a component in a font collection file, the value
         * of this field will be invalidated by changes to the file structure and
         * font table directory, and must be ignored.
         */
        constexpr uint32_t checkSumAdjustment() const noexcept { return m_checkSumAdjustment; }

        /**
         * uint32     Set to @see MAGIC.
         */
        constexpr uint32_t magicNumber() const noexcept { return m_magicNumber; }

        /**
         * uint16
         *
         * Bit 0: Baseline for font at y=0;
         *
         * Bit 1: Left sidebearing point at x=0 (relevant only for TrueType
         * rasterizers) — see isLeftSidebearingNormalized();
         *
         * Bit 2: Instructions may depend on point size;
         *
         * Bit 3: Force ppem to integer values for all internal scaler math; may use
         * fractional ppem sizes if this bit is clear;
         *
         * Bit 4: Instructions may alter advance width (the advance widths might not
         * scale linearly);
         *
         * Bit 5: This bit is not used in OpenType, and should not be set in order
         * to ensure compatible behavior on all platforms. If set, it may result in
         * different behavior for vertical layout in some platforms. (See Apple's
         * specification for details regarding behavior in Apple platforms.)
         *
         * Bits 6–10: These bits are not used in Opentype and should always be
         * cleared. (See Apple's specification for details regarding legacy used in
         * Apple platforms.)
         *
         * Bit 11: Font data is "lossless" as a result of having been subjected to
         * optimizing transformation and/or compression (such as e.g. compression
         * mechanisms defined by ISO/IEC 14496-18, MicroType Express, WOFF 2.0 or
         * similar) where the original font functionality and features are retained
         * but the binary compatibility between input and output font files is not
         * guaranteed. As a result of the applied transform, the DSIG table may also
         * be invalidated.
         *
         * Bit 12: Font converted (produce compatible metrics)
         *
         * Bit 13: Font optimized for ClearType™. Note, fonts that rely on embedded
         * bitmaps (EBDT) for rendering should not be considered optimized for
         * ClearType, and therefore should keep this bit cleared.
         *
         * Bit 14: Last Resort font. If set, indicates that the glyphs encoded in
         * the 'cmap' subtables are simply generic symbolic representations of code
         * point ranges and don't truly represent support for those code points. If
         * unset, indicates that the glyphs encoded in the 'cmap' subtables
         * represent proper support for those code points.
         *
         * Bit 15: Reserved, set to 0
         *
         * Note that, in a variable font with TrueType outlines, the left side
         * bearing for each glyph must equal xMin(), and bit 1 in the flags
         * field must be set.
         *
         * Also, bit 5 must be cleared in all variable fonts. For
         * general information on OpenType Font Variations, see the chapter,
         * OpenType Font Variations Overview.
         */
        constexpr uint16_t flags() const noexcept { return m_flags; }

        /**
         * The Left sidebearing point is at x=0 for all glyphs (relevant only for
         * TrueType rasterizers)
         *
         * Note: The scaler will perform better if the glyph coordinates have been
         * created such that the xMin is equal to the lsb. For example, if the lsb
         * is 123, then xMin for the glyph should be 123. If the lsb is -12 then the
         * xMin should be -12. If the lsb is 0 then xMin is 0. If all glyphs are
         * done like this, set bit 1 of flags field in the 'head' table.
         */
        constexpr bool isLeftSidebearingNormalized() const noexcept { return misc::bit(m_flags, 1); }

        /**
         * uint16
         *
         * Set to a value from 16 to 16384. Any value in this range is valid. In
         * fonts that have TrueType outlines, a power of 2 is recommended as this
         * allows performance optimizations in some rasterizers.
         */
        constexpr uint16_t unitsPerEm() const noexcept { return m_unitsPerEm; }

        /**
         * LONGDATETIME
         *
         * Number of seconds since 12:00 midnight that started January 1st 1904 in
         * GMT/UTC time zone. 64-bit integer
         */
        constexpr int64_t created() const noexcept { return m_created; }

        /**
         * LONGDATETIME
         *
         * Number of seconds since 12:00 midnight that started January 1st 1904 in
         * GMT/UTC time zone. 64-bit integer
         */
        constexpr int64_t modified() const noexcept { return m_modified; }

        /**
         * int16
         *
         * For all glyph bounding boxes.
         */
        constexpr int32_t xMin() const noexcept { return m_xMin; }

        /**
         * int16
         *
         * For all glyph bounding boxes.
         */
        constexpr int32_t yMin() const noexcept { return m_yMin; }

        /**
         * int16
         *
         * For all glyph bounding boxes.
         */
        constexpr int32_t xMax() const noexcept { return m_xMax; }

        /**
         * int16
         *
         * For all glyph bounding boxes.
         */
        constexpr int32_t yMax() const noexcept { return m_yMax; }

        /**
         * uint16
         *
         * Contains information concerning the nature of the font patterns.
         *
         * Bit 0: Bold (if set to 1);
         *
         * Bit 1: Italic (if set to 1)
         *
         * Bit 2: Underline (if set to 1)
         *
         * Bit 3: Outline (if set to 1)
         *
         * Bit 4: Shadow (if set to 1)
         *
         * Bit 5: Condensed (if set to 1)
         *
         * Bit 6: Extended (if set to 1)
         *
         * Bits 7–15: Reserved (set to 0).
         *
         * Note that the macStyle bits must agree with the OS/2 table
         * selection() bits. The fsSelection bits
         * are used over the macStyle bits in Microsoft Windows. The PANOSE values
         * and 'post' table values are ignored for determining bold or italic fonts.
         *
         * @see Os2::selection()
         */
        constexpr uint16_t macStyle() const noexcept { return m_macStyle; }

        /**
         * Whether the glyphs are emboldened.
         *
         * @see macStyle()
         */
        constexpr bool isMacBold() const noexcept { return misc::bit(m_macStyle, 0); }

        /**
         * Font contains italic or oblique glyphs, otherwise they are upright.
         *
         * @see macStyle()
         */
        constexpr bool isMacItalic() const noexcept { return misc::bit(m_macStyle, 1); }

        /**
         * Glyphs are underscored.
         *
         * @see macStyle()
         */
        constexpr bool isMacUnderline() const noexcept { return misc::bit(m_macStyle, 2); }

        /**
         * Outline (hollow) glyphs, otherwise they are solid.
         *
         * @see macStyle()
         */
        constexpr bool isMacOutline() const noexcept { return misc::bit(m_macStyle, 3); }

        /**
         * Whether the font has shadow.
         *
         * @see macStyle()
         */
        constexpr bool isMacShadow() const noexcept { return misc::bit(m_macStyle, 4); }

        /**
         * Whether the font is condensed.
         *
         * @see macStyle()
         */
        constexpr bool isMacCondensed() const noexcept { return misc::bit(m_macStyle, 5); }

        /**
         * @see macStyle()
         */
        constexpr bool isMacExtended() const noexcept { return misc::bit(m_macStyle, 6); }

        /**
         * uint16
         *
         * Smallest readable size in pixels.
         */
        constexpr uint16_t lowestRecPPEM() const noexcept { return m_lowestRecPPEM; }

        /**
         * int16
         *
         * Deprecated (Set to @see FONT_DIRECTION_LEFT_TO_RIGHT_AND_NEUTRAL).
         *
         * (A neutral character has no inherent directionality; it is not a
         * character with zero (0) width. Spaces and punctuation are examples of
         * neutral characters. Non-neutral characters are those with inherent
         * directionality. For example, Roman letters (left-to-right) and Arabic
         * letters (right-to-left) have directionality. In a "normal" Roman font
         * where spaces and punctuation are present, the font direction hints should
         * be set to two (2).)
         *
         * @see FONT_DIRECTION_MIXED
         * @see FONT_DIRECTION_LEFT_TO_RIGHT
         * @see FONT_DIRECTION_LEFT_TO_RIGHT_AND_NEUTRAL
         * @see FONT_DIRECTION_RIGHT_TO_LEFT
         * @see FONT_DIRECTION_RIGHT_TO_LEFT_AND_NEUTRAL
         */
        constexpr int16_t fontDirectionHint() const noexcept { return m_fontDirectionHint; }

        /**
         * int16
         *
         * 0 for short offsets (Offset16), 1 for long (Offset32).
         */
        constexpr int16_t indexToLocFormat() const noexcept { return m_indexToLocFormat; }

        /// Whether short offsets (Offset16) are used.
        constexpr bool useShortEntries() const noexcept { return indexToLocFormat() == 0; }

        /**
         * int16
         *
         * @see GLYPH_DATA_FORMAT for current format.
         */
        constexpr int16_t glyphDataFormat() const noexcept { return m_glyphDataFormat; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'head' Table - Font Header\n--------------------------\n");
            jau_append_string(sb, "  'head' version:      %u.%u\n", m_majorVersion, m_minorVersion);
            jau_append_string(sb, "  fontRevision:        %f\n", fixed::floatValue(m_fontRevision));
            jau_append_string(sb, "  checkSumAdjustment:  0x%08X\n", m_checkSumAdjustment);
            jau_append_string(sb, "  magicNumber:         0x%08X\n", m_magicNumber);
            jau_append_string(sb, "  flags:               0x%04X\n", m_flags);
            jau_append_string(sb, "  unitsPerEm:          %u\n", m_unitsPerEm);
            jau_append_string(sb, "  created:             %s\n", misc::longDateTimeToISO8601String(m_created));
            jau_append_string(sb, "  modified:            %s\n", misc::longDateTimeToISO8601String(m_modified));
            jau_append_string(sb, "  xMin:                %d\n", m_xMin);
            jau_append_string(sb, "  yMin:                %d\n", m_yMin);
            jau_append_string(sb, "  xMax:                %d\n", m_xMax);
            jau_append_string(sb, "  yMax:                %d\n", m_yMax);
            jau_append_string(sb, "  macStyle bits:       0x%04X\n", m_macStyle);
            jau_append_string(sb, "  lowestRecPPEM:       %u\n", m_lowestRecPPEM);
            jau_append_string(sb, "  fontDirectionHint:   %d\n", m_fontDirectionHint);
            jau_append_string(sb, "  indexToLocFormat:    %d\n", m_indexToLocFormat);
            jau_append_string(sb, "  glyphDataFormat:     %d\n", m_glyphDataFormat);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_HEAD_HPP_
