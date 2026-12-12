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
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_POST_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_POST_HPP_

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "jau/font/typecast2/misc/typetools.hpp"
#include "jau/string_util.hpp"

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * PostScript information table
     *
     * The PostScript ('post') table contains information used in PostScript
     * printers.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/post
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class PostTable final : public Table<PostTable> {
      private:
        uint32_t m_version;
        int32_t m_italicAngle;         ///< 32-bit signed fixed-point number (16.16)
        int16_t m_underlinePosition;
        int16_t m_underlineThickness;
        uint32_t m_isFixedPitch;
        uint32_t m_minMemType42;
        uint32_t m_maxMemType42;
        uint32_t m_minMemType1;
        uint32_t m_maxMemType1;
        // v2
        uint16_t m_numGlyphs;
        uint32_t m_topGlyphsIdx = misc::npos; ///< for highest glyph index
        std::vector<uint16_t> m_glyphNameIndex;
        std::vector<std::string> m_psGlyphName;

        /// Number of Post Mac-Glyph-Name strings.
        static constexpr size_t numberOfMacGlyphNameStrings = 258u;

        static std::array<std::string_view, numberOfMacGlyphNameStrings> MAC_GLYPH_NAMES;

      public:
        constexpr PostTable() noexcept = default;

        PostTable(PostTable &&) noexcept = default;
        PostTable &operator=(PostTable &&) noexcept = default;

        /**
         * Creates a Post table.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_version) ||
                !in.readS32(m_italicAngle) ||
                !in.readS16(m_underlinePosition) ||
                !in.readS16(m_underlineThickness) ||
                !in.readU32(m_isFixedPitch) ||
                !in.readU32(m_minMemType42) ||
                !in.readU32(m_maxMemType42) ||
                !in.readU32(m_minMemType1) ||
                !in.readU32(m_maxMemType1))
            {
                invalidate();
                return false;

            }
            m_topGlyphsIdx = misc::npos;
            if (m_version == 0x00020000u) {
                if (!in.readU16(m_numGlyphs)) {
                    invalidate();
                    return false;
                }
                if (m_numGlyphs > 0) {
                    if (!reserve_noexcept(m_numGlyphs, m_glyphNameIndex)) {
                        invalidate();
                        return false;
                    }
                    m_topGlyphsIdx = 0;
                    for (size_t i = 0; i < m_numGlyphs; ++i) {
                        uint16_t glyphNameIndex;
                        if (!in.readU16(glyphNameIndex)) {
                            invalidate();
                            return false;
                        }
                        m_glyphNameIndex.push_back(glyphNameIndex);
                        if (m_topGlyphsIdx < glyphNameIndex) {
                            m_topGlyphsIdx = glyphNameIndex;
                        }
                    }
                    const size_t h = m_topGlyphsIdx;
                    if (h > 257) {
                        const size_t numNames = h - 257u;
                        if (!reserve_noexcept(numNames, m_psGlyphName)) {
                            invalidate();
                            return false;
                        }
                        for (size_t i = 0; i < numNames; ++i) {
                            uint8_t len;
                            if (!in.readU8(len)) {
                                invalidate();
                                return false;
                            }
                            std::string gname;
                            if (!jau::reserve_append_string2(gname, len, '\0')) {
                                invalidate();
                                return false;
                            }
                            if (len != in.read(gname.data(), len)) {
                                invalidate();
                                return false;
                            }
                            m_psGlyphName.push_back(std::move(gname));
                        }
                    }
                }
            } else if (m_version != 0x00025000u && m_version != 0x00030000u) {
                invalidate();
                return false;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numGlyphs = 0;
            m_topGlyphsIdx = misc::npos;
            m_glyphNameIndex.clear();
            m_psGlyphName.clear();
        }
      public:
        constexpr uint32_t type() const noexcept override { return POST; }

        /// Fixed 16.16 version number, e.g. 1.0, 2.0, 2.5 or 3.0.
        float version() const noexcept { return fixed::floatValue(m_version); }

        /// Italic angle in degrees counter-clockwise from vertical. Zero for upright text, negative for text that leans to the right (forward).
        float italicAngle() const noexcept { return fixed::floatValue(m_italicAngle); }

        /// Underline position in font design units, negative is below baseline.
        constexpr int16_t underlinePosition() const noexcept { return m_underlinePosition; }

        /// Underline thickness in font design units.
        constexpr int16_t underlineThickness() const noexcept { return m_underlineThickness; }

        /// Set to 1 for fixed-pitch fonts, 0 for variable-pitch fonts.
        constexpr uint32_t isFixedPitch() const noexcept { return m_isFixedPitch; }

        /// Minimum memory needed for Type 42 download, version 2.0 only.
        constexpr uint32_t minMemType42() const noexcept { return m_minMemType42; }

        /// Maximum memory needed for Type 42 download, version 2.0 only.
        constexpr uint32_t maxMemType42() const noexcept { return m_maxMemType42; }

        /// Minimum memory needed for Type 1 download, version 2.0 only.
        constexpr uint32_t minMemType1() const noexcept { return m_minMemType1; }

        /// Maximum memory needed for Type 1 download, version 2.0 only.
        constexpr uint32_t maxMemType1() const noexcept { return m_maxMemType1; }

        /// Whether glyph i has a Macintosh glyph name.
        bool isMacGlyphName(const uint16_t i) const noexcept {
            return m_version == 0x00020000u && i < m_glyphNameIndex.size() && m_glyphNameIndex[i] <= 257u;
        }

        /// Returns the highest glyph name index, misc::npos if not version 2.0 or empty table
        constexpr uint32_t highestGlyphNameIndex() const noexcept { return m_topGlyphsIdx; }

        /// Returns the glyph name of glyph i, empty string if not version 2.0 or out of range.
        std::string_view glyphName(const uint16_t i) const noexcept {
            if (m_version == 0x00020000u && i < m_glyphNameIndex.size()) {
                const size_t idx = m_glyphNameIndex[i];
                if (idx <= 257) {
                    return MAC_GLYPH_NAMES[idx];
                }
                const size_t nameIndex = idx - 258;
                if (nameIndex < m_psGlyphName.size()) {
                    return m_psGlyphName[nameIndex];
                }
            }
            return std::string_view();
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2*jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'post' Table - PostScript Metrics\n---------------------------------\n");
            jau_append_string(sb, "\n        'post' version:        %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n        italicAngle:           %f", fixed::floatValue(m_italicAngle));
            jau_append_string(sb, "\n        underlinePosition:     %d", m_underlinePosition);
            jau_append_string(sb, "\n        underlineThickness:    %d", m_underlineThickness);
            jau_append_string(sb, "\n        isFixedPitch:          %u", m_isFixedPitch);
            jau_append_string(sb, "\n        minMemType42:          %u", m_minMemType42);
            jau_append_string(sb, "\n        maxMemType42:          %u", m_maxMemType42);
            jau_append_string(sb, "\n        minMemType1:           %u", m_minMemType1);
            jau_append_string(sb, "\n        maxMemType1:           %u", m_maxMemType1);
            if (m_version == 0x00020000u) {
                jau_append_string(sb, "\n\n        Format 2.0:  Non-Standard (for PostScript) TrueType Glyph Set.\n");
                jau_append_string(sb, "        numGlyphs:      %u\n", m_numGlyphs);
                const size_t len = m_glyphNameIndex.size();
                for (size_t i = 0; i < len; ++i) {
                    jau_append_string(sb, "        Glyf %zu -> ", i);
                    if (isMacGlyphName(i)) {
                        jau_append_string(sb, "Mac Glyph # %u, '%s'\n",
                                          uint32_t(m_glyphNameIndex[i]), std::string_view(MAC_GLYPH_NAMES[m_glyphNameIndex[i]]).data());
                    } else {
                        jau_append_string(sb, "PSGlyf Name # %u, name= '%s'\n",
                                          uint32_t(m_glyphNameIndex[i]), glyphName(i).data());
                    }
                }
                jau_append_string(sb, "\n        Full List of PSGlyf Names\n        ------------------------\n");
                for (size_t i = 0; i < m_psGlyphName.size(); ++i) {
                    jau_append_string(sb, "        PSGlyf Name # %zu: %s\n", i + 1, std::string_view(m_psGlyphName[i]).data());
                }
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_POST_HPP_
