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

#ifndef JAU_FONT_TYPECAST_FONT_HPP_
#define JAU_FONT_TYPECAST_FONT_HPP_

#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

#include <jau/cpp_lang_util.hpp>
#include <jau/debug.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/string_util.hpp>
#include <jau/utf_common.hpp>
#include <jau/utf_dfa_decode.hpp>
#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/math/geom/aabbox3f.hpp>
#include <jau/math/geom/plane/affine_transform.hpp>

#include <jau/font/typecast2/glyph.hpp>
#include <jau/font/typecast2/metrics.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/cmap.hpp>
#include <jau/font/typecast2/ot/table/hdmx.hpp>
#include <jau/font/typecast2/ot/table/head.hpp>
#include <jau/font/typecast2/ot/table/hhea.hpp>
#include <jau/font/typecast2/ot/table/id.hpp>
#include <jau/font/typecast2/ot/table/kern.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/os2.hpp>
#include <jau/font/typecast2/ot/table/post.hpp>
#include <jau/font/typecast2/ot/table/vhea.hpp>
#include <jau/font/typecast2/ot/otfontcollection.hpp>
#include <jau/font/typecast2/ot/ttfont.hpp>
#include <jau/font/typecast2/visitor.hpp>

namespace jau::font::typecast2 {

    /**
     * Example User Font wrapper for Typecast2 implementation.
     *
     * A more graphical usable variant can be found within [Gamp](https://jausoft.com/cgit/gamp.git/about/),
     * where the OutlineShape and TypecastRenderer is available to produce the shape.
     *
     * TrueType Font Specification:
     * - http://www.freetype.org/freetype2/documentation.html
     * - https://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6.html
     * - http://www.microsoft.com/typography/SpecificationsOverview.mspx
     * - http://www.microsoft.com/typography/otspec/
     *
     * TrueType Font Table Introduction:
     * - http://scripts.sil.org/cms/scripts/page.php?item_id=IWS-Chapter08
     *
     * Misc.:
     * - [Treatis on Font Rasterization](https://freddie.witherden.org/pages/font-rasterisation/)
     * - [Glyph Hell](http://walon.org/pub/ttf/ttf_glyphs.htm)
     *
     * @see ot::TTFont
     * @see Glyph
     * @see Metrics
     */
    class Font : public Validity<Font> {
      public:
        static constexpr uint16_t NAME_COPYRIGHT = 0;       ///< font name index for name table
        static constexpr uint16_t NAME_FAMILY = 1;          ///< font name index for name table
        static constexpr uint16_t NAME_SUBFAMILY = 2;       ///< font name index for name table
        static constexpr uint16_t NAME_UNIQUNAME = 3;       ///< font name index for name table
        static constexpr uint16_t NAME_FULLNAME = 4;        ///< font name index for name table
        static constexpr uint16_t NAME_VERSION = 5;         ///< font name index for name table
        static constexpr uint16_t NAME_MANUFACTURER = 8;    ///< font name index for name table
        static constexpr uint16_t NAME_DESIGNER = 9;        ///< font name index for name table

        static constexpr uint32_t UNDEF_SYMBOL = 0xffffu;   ///< The undefined (unicode) `codepoint` symbol, `UNDEF_SYMBOL`

      protected:
        /**
         * Glyph symbol and ID tuple of the `cmap` table, caching the lazily created glyph.
         * @see Glyph
         */
        struct SymAndID final {
            uint32_t m_codepoint;
            uint16_t m_id;
            std::string m_name;  ///< glyph name from `post` table, empty if n/a
            GlyphSRef m_glyph;   ///< lazily created glyph, see glyphImpl()

            constexpr SymAndID(const uint32_t codepoint, const uint16_t id, const std::string_view name) noexcept
            : m_codepoint(codepoint), m_id(id), m_name(name) { }
        };
        SymAndID m_undefSymAndID = SymAndID(UNDEF_SYMBOL, Glyph::ID_UNKNOWN, Glyph::dotUndefName);  ///< pre-created undefined glyph, `UNDEF_VALUE`

        ot::TTFontSRef m_font;
        ot::table::CmapFormatSRef m_cmapFormat;
        uint32_t m_cmapEntries;
        Metrics m_metrics;
        std::unordered_map<uint32_t, SymAndID> m_idToGlyph;
        std::unordered_map<uint32_t, SymAndID> m_codepointToGlyph;
        std::unordered_map<std::string, SymAndID> m_nameToGlyph;

        uint8_t m_platform;
        uint8_t m_encoding;

      private:
        void init_font_cmapFormat() noexcept {
            if (!do_noexcept([&]() {
                    m_font = std::make_shared<ot::TTFont>();
                    m_cmapFormat = std::make_shared<ot::table::CmapFormatUnknown>();
                })) {
                jau_ERR_PRINT("Failed to initialize shared_ptr defaults");
                invalidate("Failed to initialize shared_ptr defaults");
            }
        }

        /**
         * Selects and registers the `cmap` subtable to use for the character to glyph look-up,
         * populates the look-up maps and pre-creates the undefined glyph.
         */
        void init() noexcept {
            if (!m_font || !m_font->isValid()) {
                invalidate("Invalid TTFont");
                return;
            }
            const ot::table::CmapTable &cmapTable = m_font->cmapTable();
            if (!cmapTable) {
                invalidate("cmapTable invalid");
                return;
            }
            {
                // Decide upon a cmap table to use for our character to glyph look-up
                // The default behaviour is to use the Unicode cmap encoding
                m_platform = ot::table::id::platformMicrosoft;
                m_encoding = ot::table::id::encodingUnicode;
                ot::table::CmapFormatSRef cmapFmt = cmapTable.cmapFormat(m_platform, m_encoding);
                if (nullptr == cmapFmt || !cmapFmt->isValid()) {
                    // This might be a symbol font
                    m_encoding = ot::table::id::encodingSymbol;
                    cmapFmt = cmapTable.cmapFormat(m_platform, m_encoding);
                }
                if (nullptr == cmapFmt || !cmapFmt->isValid()) {
                    invalidate("Cannot find a suitable cmap table");
                    return;
                }
                m_cmapFormat = std::move(cmapFmt);
            }

            {
                uint32_t cmapEntries = 0;
                for (uint32_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                    const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                    cmapEntries += range.count();  // end included
                }
                m_cmapEntries = cmapEntries;
                if (!reserve_noexcept(cmapEntries + cmapEntries / 4,
                                      m_idToGlyph, m_codepointToGlyph, m_nameToGlyph)) {
                    invalidate("Failed to reserve hash maps");
                    return;
                }

                const ot::table::PostTable &post = m_font->postTable();
                for (uint32_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                    const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                    for (uint32_t codepoint = range.startCode(); codepoint <= range.endCode(); ++codepoint) {
                        const uint16_t id = m_cmapFormat->mapCharCode(codepoint);
                        if (0 < id) {
                            std::string name;
                            if (post) {
                                name.assign(post.glyphName(id));
                            }
                            SymAndID value(codepoint, id, name);
                            if (!name.empty()) {
                                m_nameToGlyph.emplace(name, value);
                            }
                            m_idToGlyph.emplace(id, value);
                            m_codepointToGlyph.emplace(codepoint, value);
                        }
                    }
                }
            }

            const ot::table::HeadTable &head = m_font->headTable();
            const ot::table::HheaTable &hhea = m_font->hheaTable();
            if (!head || !hhea) {
                invalidate(jau::cfmt::format("Invalid head (valid %s) or hhea (valid %s)", head.isValid(), hhea.isValid()));
                return;
            }
            m_metrics = Metrics(head, hhea);

            glyphImpl(m_undefSymAndID);

            setValid();
        }

        bool set(const ot::OTFontCollection &fontset) noexcept {
            m_font = fontset.font(0);
            if (!m_font || !m_font->isValid()) {
                invalidate();
                return false;
            }
            init();
            return isValid();
        }

      protected:
        /**
         * Returns the glyph for the given `cmap` tuple, creating and caching it on first access.
         *
         * TODO: JOGL uses `OutlineShape` bounds,
         *       which is replaced by the glyph's em-sized bounding box here.
         *
         * @param key the `cmap` tuple
         * @return the glyph, never nullptr
         */
        GlyphSRef glyphImpl(SymAndID &key) const noexcept {
            if (nullptr != key.m_glyph) {
                return key.m_glyph;
            }
            const ot::GlyphSRef glyph = m_font->glyph(key.m_id);
            const bool isUndefined = Glyph::ID_UNKNOWN == key.m_id || Glyph::isUndefName(key.m_name);
            // Whitespace/Undefined: Drop full height 'metrics.ascentFU() - metrics.descentFU()', b/c of non-existing shape height.
            // Otherwise, layout on AABBox3f or created empty shape would pick up such default hhea-table ascent which might exceed actual string height.
            // In Gamp/JOGL we use 'OutlineShape' to determine the whitespace and producing the shape w/ `TypecastRenderer`,
            // here we simply use the Glyph's bounding box.
            const int32_t whitespace_ascent = 0;
            int32_t glyph_advance;
            int32_t glyph_leftsidebearings;
            bool isWhitespace;
            jau::math::geom::AABBox3f glyph_bbox;
            // std::shared_ptr<OutlineShape> shape;
            if (nullptr != glyph) {
                glyph_advance = glyph->advanceWidth();
                glyph_leftsidebearings = glyph->leftSideBearing();
                glyph_bbox = glyph->bbox();
                if (0 < glyph->pointCount()) {
                    // Case 1: Either valid contour glyph, undefined or a whitespace (Case 2 with zero-area shape)
                    isWhitespace = isUndefined ? false : glyph_bbox.hasZeroArea2D();
                    // shape = ( !isWhitespace && !isUndefined ) || Glyph.ID_UNKNOWN == key.id ? os : null;
                } else {
                    // Case 2: Non-contour glyph -> whitespace or undefined
                    isWhitespace = !isUndefined;
                    glyph_bbox = jau::math::geom::AABBox3f({0.f, 0.f, 0.f}, {float(glyph_advance), whitespace_ascent, 0.f});
                    // shape = Glyph.ID_UNKNOWN == key.id ? TypecastRenderer.buildEmptyShape(metrics.getUnitsPerEM(), glyph_bbox) : null;
                }
            } else {
                // Case 3: No glyph description available -> whitespace or undefined
                glyph_advance = advanceWidthFU(key.m_id);
                glyph_leftsidebearings = 0;
                isWhitespace = !isUndefined;
                glyph_bbox = jau::math::geom::AABBox3f({0.f, 0.f, 0.f}, {float(glyph_advance), whitespace_ascent, 0.f});
                // shape = Glyph.ID_UNKNOWN == key.id ? TypecastRenderer.buildEmptyShape(metrics.getUnitsPerEM(), glyph_bbox) : null;
            }
            const ot::table::KernTable &kern = m_font->kernTable();
            const ot::table::KernSubtable *kernSub = kern ? kern.subtable0() : nullptr;

            GlyphSRef result;
            do_noexcept([&]() {
                result = std::make_shared<Glyph>(this, &m_metrics, key.m_codepoint, key.m_id, key.m_name,
                                                 glyph_bbox, glyph_advance, glyph_leftsidebearings, kernSub,
                                                 isUndefined, isWhitespace);
            });
            if (glyph) {
                glyph->clearPointData();
            }
            if (result && result->isValid()) {
                key.m_glyph = result;
            } else {
                key.m_glyph = m_undefSymAndID.m_glyph;
            }
            return result;
        }

      public:
        Font() noexcept { init_font_cmapFormat(); }

        Font(const Font &) = delete;
        Font &operator=(const Font &) = delete;

        Font(Font &&) noexcept = default;
        Font &operator=(Font &&) noexcept = default;

        /**
         * Creates a Font using the given TrueType font.
         *
         * @param font the composed TrueType font, must be valid
         */
        Font(ot::TTFontSRef font) noexcept
        : m_font(std::move(font)) {
            init();
        }

        /**
         * Creates a Font using the first font of the given OT font collection.
         *
         * @param fontset the OT font collection, its first font will be taken and must be valid
         * @see Font(const ot::TTFont &)
         */
        Font(const ot::OTFontCollection &fontset) noexcept {
            set(fontset);
        }

      protected:
        void invalidate_impl() noexcept final {
            m_cmapEntries = 0;
            m_idToGlyph.clear();
            m_codepointToGlyph.clear();
            m_nameToGlyph.clear();
            m_metrics = Metrics();
            m_undefSymAndID = SymAndID(UNDEF_SYMBOL, Glyph::ID_UNKNOWN, Glyph::dotUndefName);  ///< pre-created undefined glyph, `UNDEF_VALUE`
            m_platform = 0;
            m_encoding = 0;
            if (m_font) {
                m_font->invalidate("Font invalidated");
            }
            init_font_cmapFormat();
        }

      public:
        /**
         * Opens a standalone font file.
         *
         * @param path the path of the font file
         * @return the Font instance, or empty if the file doesn't exist, cannot be read or is invalid
         * @see Font(const ot::TTFont &)
         */
        Font(const std::string &path) noexcept
        : Font(ot::OTFontCollection(path))
        { }

        /**
         * Opens a standalone font file.
         *
         * @param path the path of the font file
         * @return the Font instance, or empty if the file doesn't exist, cannot be read or is invalid
         * @see Font(const ot::TTFont &)
         */
        bool read (const std::string &path) noexcept {
            return set(ot::OTFontCollection(path));
        }

        /**
         * Creates a Font from the given input stream.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         * @param directoryOffset the offset of the table directory within the stream
         * @param tablesOrigin the point the table offsets are calculated from
         * @return the Font instance, or empty if the stream cannot be read or the font is invalid
         * @see ot::TTFont
         */
        static Font create(jau::io::ByteStream &in) noexcept {
            return Font(ot::OTFontCollection(in));
        }

        /// The composed TrueType font implementation.
        constexpr const ot::TTFontSRef &font() const noexcept { return m_font; }

        constexpr const ot::table::CmapFormatSRef& cmapFormat() const noexcept { return m_cmapFormat; }

        constexpr const ot::table::PostTable &postTable() const noexcept { return m_font->postTable(); }

        /**
         * Returns the record string of the name record at the given index.
         *
         * @see ot::table::NameTable::recordString()
         */
        std::string_view name(const uint16_t nameIndex) const noexcept {
            return m_font->name(nameIndex);
        }

        /**
         * Shall return the family and subfamily name, separated a dash.
         *
         * `name()` w/ `NAME_FAMILY` and `NAME_SUBFAMILY`
         *
         * Example: `Ubuntu-Regular`
         */
        std::string fullFamilyName() const noexcept {
            std::string sb;
            jau::reserve_string(sb, 80 + 80 + 1);
            jau_append_string_cap(sb, "%s-%s", name(NAME_FAMILY), name(NAME_SUBFAMILY));
            return sb;
        }

        /**
         * Appends all name record strings to the given string, separated by the given separator.
         *
         * @see ot::table::NameRecord::recordString()
         */
        void allNames(std::string &sb, const std::string_view separator) const noexcept {
            m_font->allNames(sb, separator);
        }

        /**
         * Returns the hash code based on `NAME_UNIQUNAME`.
         */
        size_t hashCode() const noexcept {
            return std::hash<std::string_view>{}(name(NAME_UNIQUNAME));
        }

        /**
         * Returns true if other instance has an equal `NAME_UNIQUNAME`.
         */
        bool equals(const Font &o) const noexcept {
            return this == &o || name(NAME_UNIQUNAME) == o.name(NAME_UNIQUNAME);
        }

        /**
         * Returns advance-width of given glyphID in font-units, sourced from `hmtx` table - same as `Glyph::advanceWidthFU()`.
         * @param glyphID
         */
        int32_t advanceWidthFU(const uint16_t glyphID) const noexcept {
            const ot::table::HmtxTable &hmtx = m_font->hmtxTable();
            return hmtx ? hmtx.advanceWidth(glyphID) : 0;
        }

        /**
         * Returns advance-width of given glyphID in font em-size [0..1], sourced from `hmtx` table  - same as `Glyph::advanceWidth()`.
         * @param glyphID
         */
        float advanceWidth(const uint16_t glyphID) const noexcept {
            return m_metrics.scale(advanceWidthFU(glyphID));
        }

        /** Returns the font's metrics, composed from `hhea` and `head` table. */
        constexpr const Metrics &metrics() const noexcept { return m_metrics; }

        /** Returns number of glyph IDs available, i.e. retrievable via `glyph()` [0..count). */
        constexpr uint16_t glyphCount() const noexcept { return m_font->glyphCount(); }

        /** Returns the number of defined glyphs (coverage), i.e. not `Glyph::isUndefined()`, of given text. */
        size_t definedCount(const std::string_view text) noexcept {
            size_t res = 0;
            for (const char16_t codepoint : text) {
                const GlyphSRef g = glyphByCodepoint(codepoint);
                if (nullptr != g && !g->isUndefined()) {
                    ++res;
                }
            }
            return res;
        }

        /** Returns the glyph `codepoint` symbol mapped to given glyph `name`. */
        uint32_t glyphCodepoint(const std::string_view name) const noexcept {
            const auto it = m_nameToGlyph.find(std::string(name));
            return m_nameToGlyph.end() != it ? it->second.m_codepoint : UNDEF_SYMBOL;
        }

        /**
         * Returns the UTF-8 representation of the specified glyph `name` using
         * `glyphCodepoint()` and `codepointToUTF8()`.
         *
         * The returned string can be inserted in any text.
         * @param name the glyph name
         * @return the UTF-8 conforming result
         */
        std::string glyphNameToUTF8(const std::string_view name) const noexcept {
            return jau::utf::codepointToUTF8(glyphCodepoint(name));
        }

        /** Returns the glyph ID mapped to given (unicode) `codepoint` symbol. */
        uint16_t glyphID(const uint32_t codepoint) const noexcept {
            const auto it = m_codepointToGlyph.find(codepoint);
            return m_codepointToGlyph.end() != it ? it->second.m_id : Glyph::ID_UNKNOWN;
        }

        /** Returns the glyph mapped to given `name`. */
        GlyphSRef glyphByName(const std::string_view name) noexcept {
            const auto it = m_nameToGlyph.find(std::string(name));
            return m_nameToGlyph.end() != it ? glyphImpl(it->second)
                                             : m_undefSymAndID.m_glyph;
        }

        /** Returns the glyph mapped to given (unicode) `codepoint` symbol. */
        GlyphSRef glyphByCodepoint(const uint32_t codepoint) noexcept {
            const auto it = m_codepointToGlyph.find(codepoint);
            return m_codepointToGlyph.end() != it ? glyphImpl(it->second)
                                                  : m_undefSymAndID.m_glyph;
        }

        /** Returns the glyph using given ID, see `glyphCount()`. */
        GlyphSRef glyphByID(const uint16_t glyphID) noexcept {
            const auto it = m_idToGlyph.find(glyphID);
            return m_idToGlyph.end() != it ? glyphImpl(it->second)
                                           : m_undefSymAndID.m_glyph;
        }

        /**
         * Visit all (unicode) `codepoint` symbol and glyph ID tuple of this font.
         * @param visitor handling each (unicode) `codepoint` symbol and glyph ID tuple.
         */
        void forAllCodepoints(const CodepointIDVisitorCB &visitor) const noexcept {
            if (!isValid()) {
                return;
            }
            for (uint32_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                for (uint32_t codepoint = range.startCode(); codepoint <= range.endCode(); ++codepoint) {
                    if (!visitor(codepoint, glyphID(codepoint))) {
                        return;
                    }
                }
            }
        }

        /**
         * Visit all glyphs of this font.
         *
         * Warning: All glyphs will be cached.
         * @param visitor handling each glyph
         */
        void forAllGlyphs(const GlyphVisitorCB &visitor) noexcept {
            if (!isValid()) {
                return;
            }
            for (size_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                for (uint32_t codepoint = range.startCode(); codepoint <= range.endCode(); ++codepoint) {
                    const GlyphSRef g = glyphByCodepoint(codepoint);
                    if (nullptr != g) {
                        if (!visitor(g)) {
                            return;
                        }
                    }
                }
            }
        }

        /**
         * Returns line height, baseline-to-baseline in font-units, composed from `hhea` table entries.
         * <pre>
         *   return ascent - descent + linegap;
         * </pre>
         * or
         * <pre>
         *   // lineGap positive value
         *   // descent negative value
         *   // ascent positive value
         *   return ascent - descent + linegap;
         * </pre>
         * @see Metrics::ascentFU()
         * @see Metrics::descentFU()
         * @see Metrics::lineGapFU()
         */
        int32_t lineHeightFU() const noexcept {
            return m_metrics.ascentFU() - m_metrics.descentFU() + m_metrics.lineGapFU();
        }

        /**
         * Returns line height, baseline-to-baseline in em-size [0..1], composed from `hhea` table entries.
         * <pre>
         *   return ascent - descent + linegap;
         * </pre>
         * @see Metrics::ascent()
         * @see Metrics::descent()
         * @see Metrics::lineGap()
         */
        float lineHeight() const noexcept {
            return m_metrics.scale(lineHeightFU());
        }

        /**
         * Returns metric-bounds in font-units.
         *
         * Metric bounds is based on the `hmtx` table's advance of each glyph and `hhea` composed line height.
         *
         * For accurate layout consider using `glyphBoundsFU()`.
         * @param utf8_text UTF8 text string
         * @see metricBounds()
         * @see glyphBoundsFU()
         */
        jau::math::geom::AABBox3f metricBoundsFU(const std::string_view utf8_text) const noexcept {
            jau::math::geom::AABBox3f res;
            if (utf8_text.empty()) {
                return res;
            }
            const int32_t lineHeight = lineHeightFU();

            int32_t y = 0;
            int32_t advanceTotal = 0;

            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8_text.data());
            const uint8_t *data_end = data_next + utf8_text.size();
            while (data_next < data_end &&
                   jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
            {
                if (u'\n' == codepoint) {
                    advanceTotal = 0;
                    y -= lineHeight;
                } else {
                    advanceTotal += advanceWidthFU(glyphID(codepoint));
                }
                res.resize(static_cast<float>(advanceTotal), static_cast<float>(y), 0.f);
            }
            if (0 < advanceTotal) {
                // add one line for current non '\n' terminated
                y -= lineHeight;
                res.resize(static_cast<float>(advanceTotal), static_cast<float>(y), 0.f);
            }
            return res;
        }

        /**
         * Returns metric-bounds in font em-size.
         *
         * Metric bounds is based on the `hmtx` table's advance of each glyph and `hhea` composed line height.
         *
         * For accurate layout consider using `glyphBounds()`.
         * @param utf8_text UTF8 text string
         * @see metricBoundsFU()
         * @see glyphBounds()
         */
        jau::math::geom::AABBox3f metricBounds(const std::string_view utf8_text) const noexcept {
            return metricBoundsFU(utf8_text).scale2(m_metrics.unitsPerEMInv());
        }

        /**
         * Returns accurate bounding box by taking each glyph's font-units sized bounding box into account.
         *
         * Glyph bounds is based on each glyph's bounding box and `hhea` composed line height.
         *
         * @param utf8_text UTF8 text string
         * @return the bounding box of the given text in font-units
         * @see glyphBounds()
         */
        jau::math::geom::AABBox3f glyphBoundsFU(const std::string_view utf8_text) noexcept {
            jau::math::geom::AABBox3f res;
            if (utf8_text.empty()) {
                return res;
            }
            jau::math::geom::plane::AffineTransform tmp_aff;
            jau::math::geom::AABBox3f tmp_box;

            const int32_t lineHeight = lineHeightFU();

            int32_t y = 0;
            int32_t advanceTotal = 0;
            const Glyph *leftGlyph = nullptr;

            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8_text.data());
            const uint8_t *data_end = data_next + utf8_text.size();
            while (data_next < data_end &&
                   jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
            {
                if (u'\n' == codepoint) {
                    y -= lineHeight;
                    advanceTotal = 0;
                    leftGlyph = nullptr;
                } else {
                    // reset transform
                    tmp_aff.setToIdentity();
                    const GlyphSRef g = glyphByCodepoint(codepoint);
                    if (nullptr == g) {
                        continue;
                    }
                    if (g->isUndefined()) {
                        // break kerning, drop undefined
                        advanceTotal += g->advanceWidthFU();
                        leftGlyph = nullptr;
                    } else if (g->isWhitespace()) {
                        // break kerning, but include its bounding box space
                        leftGlyph = nullptr;
                        tmp_aff.translate(float(advanceTotal), float(y));
                        res.resize(tmp_aff.transform(g->boundsFU(), tmp_box));
                        advanceTotal += g->advanceWidthFU();
                    } else {
                        // regular contour
                        if (nullptr != leftGlyph) {
                            advanceTotal += leftGlyph->kerningFU(g->id());
                        }
                        tmp_aff.translate(float(advanceTotal), float(y));
                        res.resize(tmp_aff.transform(g->boundsFU(), tmp_box));
                        advanceTotal += g->advanceWidthFU();
                        leftGlyph = g.get();
                    }
                }
            }
            return res;
        }

        /**
         * Returns accurate bounding box by taking each glyph's font em-sized bounding box into account.
         *
         * Glyph bounds is based on each glyph's bounding box and `hhea` composed line height.
         * @param text string text
         * @return the bounding box of the given text in font em-size [0..1]
         * @see glyphBoundsFU()
         * @see metricBounds()
         */
        jau::math::geom::AABBox3f glyphBounds(const std::string_view text) noexcept {
            return glyphBoundsFU(text).scale2(m_metrics.unitsPerEMInv());
        }

        /**
         * Returns the transformed bounds of the given text, visiting each glyph w/ its applied `AffineTransform`.
         *
         * TODO: JOGL's `processString(..)` uses `OutlineShape` bounds,
         *       which is replaced by the glyph's em-sized bounding box here. See `glyphImpl`.
         * Note: Since there is no `OutlineShape` involved, this is equal to `glyphBounds(text)` with the additional `transform` applied.
         *
         * @param transform the `AffineTransform` applied on the glyph's bounds
         * @param utf8_text UTF8 text string
         * @return the transformed bounding box of the given text in font em-size [0..1]
         * @see processString(const GlyphTransformVisitorCB &, const jau::math::geom::plane::AffineTransform &, std::u16string_view)
         */
        jau::math::geom::AABBox3f glyphShapeBounds(const jau::math::geom::plane::AffineTransform &transform,
                                                   const std::string_view utf8_text) noexcept {
            return processString(transform, utf8_text,
                                 [](const GlyphSRef&, const jau::math::geom::plane::AffineTransform&) noexcept { return true; });
        }

        /**
         * Visit each glyph of the string with the constrained `GlyphTransformVisitor`,
         * applying the given `transform` on each glyph's bounds and returning the union bounds.
         *
         * The processed shapes are in font em-size [0..1],
         * but can be adjusted with the given transform, progressed and passed to the visitor.
         *
         * TODO: JOGL's `processString(..)` uses `OutlineShape` bounds,
         *       which is replaced by the glyph's em-sized bounding box here. See `glyphImpl`.
         *
         * @param transform the `AffineTransform` applied on the glyph's bounds
         * @param utf8_text UTF8 text string
         * @param visitor handling each glyph w/ its applied `AffineTransform`
         * @return the transformed bounding box of the given text in font em-size [0..1]
         */
        jau::math::geom::AABBox3f processString(const jau::math::geom::plane::AffineTransform &transform,
                                                const std::string_view utf8_text,
                                                const GlyphTransformVisitorCB &visitor) noexcept
        {
            jau::math::geom::AABBox3f res;
            jau::math::geom::plane::AffineTransform tmp_aff;

            if (utf8_text.empty()) {
                return res;
            }
            const float lineH = lineHeight();

            float y = 0.f;
            float advanceTotal = 0.f;
            const Glyph *leftGlyph = nullptr;
            jau::math::geom::AABBox3f tmp_box1;
            jau::math::geom::AABBox3f tmp_box2;

            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8_text.data());
            const uint8_t *data_end = data_next + utf8_text.size();
            while (data_next < data_end &&
                   jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
            {
                if (u'\n' == codepoint) {
                    y -= lineH;
                    advanceTotal = 0.f;
                    leftGlyph = nullptr;
                } else {
                    // reset transform
                    tmp_aff = transform;
                    const GlyphSRef g = glyphByCodepoint(codepoint);
                    if (nullptr == g) {
                        continue;
                    }
                    if (g->isUndefined()) {
                        // break kerning, drop undefined
                        advanceTotal += g->advanceWidth();
                        leftGlyph = nullptr;
                    } else if (g->isWhitespace()) {
                        // break kerning, but include its bounding box space and visit the visitor
                        leftGlyph = nullptr;
                        tmp_aff.translate(advanceTotal, y);
                        res.resize(tmp_aff.transform(g->bounds(tmp_box2), tmp_box1));
                        if (!visitor(g, tmp_aff)) {
                            return res;
                        }
                        advanceTotal += g->advanceWidth();
                    } else {
                        // regular contour
                        if (nullptr != leftGlyph) {
                            advanceTotal += leftGlyph->kerning(g->id());
                        }
                        tmp_aff.translate(advanceTotal, y);
                        res.resize(tmp_aff.transform(g->bounds(tmp_box2), tmp_box1));
                        if (!visitor(g, tmp_aff)) {
                            return res;
                        }
                        advanceTotal += g->advanceWidth();
                        leftGlyph = g.get();
                    }
                }
            }
            return res;
        }

        /** Returns `fullFamilyName()` */
        std::string toString() const noexcept final {
            return fullFamilyName();
        }

        /** Returns all font details as string. */
        std::string fullString(bool verylong=false) noexcept {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "%s[ %s", toString(), m_font->toString());
            if (const ot::table::HeadTable &t = m_font->headTable()) {
                jau_append_string(sb, "\n%s", t);
            }
            if (const ot::table::HheaTable &t = m_font->hheaTable()) {
                jau_append_string(sb, "\n\n%s", t);
            }
            if (const ot::table::VheaTable &t = m_font->vheaTable()) {
                jau_append_string(sb, "\n\n%s", t);
            }
            if( verylong && isValid() && m_font->kernTable() ) {
                const ot::table::PostTable &p = m_font->postTable();
                const ot::table::KernTable &k = m_font->kernTable();
                jau_append_string(sb, "\n\n%s", k);
                const ot::table::KernSubtableFormat0 *ks0 = k.subtable0();
                if( ks0 ) {
                    const uint16_t sz = ks0->kerningPairCount();
                    for(size_t i=0; i<sz; ++i) {
                        const ot::table::KerningPair *kp = ks0->kerningPair(i);
                        const uint16_t left = kp->left();
                        const uint16_t right = kp->right();
                        std::string leftS, rightS;
                        if( !p ) {
                            leftS = std::to_string(left);
                            rightS = std::to_string(right);
                        } else {
                            leftS = std::string(p.glyphName(left))+"/"+std::to_string(left);
                            rightS = std::string(p.glyphName(right))+"/"+std::to_string(right);
                        }
                        jau_append_string(sb, "\n      kp[%u]: %s -> %s = %d", i, leftS, rightS, kp->value());
                    }
                }
            }
            if (const ot::table::CmapTable &t = m_font->cmapTable()) {
                jau_append_string(sb, "\n\n%s", t);
            }
            if (const ot::table::HdmxTable &t = m_font->hdmxTable()) {
                jau_append_string(sb, "\n%s", t);
            }
            if (const ot::table::MaxpTable &t = m_font->maxpTable()) {
                jau_append_string(sb, "\n\n%s", t);
            }
            if (const ot::table::Os2Table &t = m_font->os2Table()) {
                jau_append_string(sb, "\n\n%s", t);
            }
            if( verylong && isValid() ) {

                jau_append_string(sb, "\nSelected CmapFormat: platform %u, encoding %u: %s",
                    m_platform , m_encoding, m_cmapFormat ? m_cmapFormat->toString() : "cmapFormat null");
                jau_append_string(sb, "\nMap Result");
                jau_append_string(sb, "\nMap: idToGlyph: %u", m_idToGlyph.size());
                jau_append_string(sb, "\nMap: nameToGlyph: %u", m_nameToGlyph.size());
                jau_append_string(sb, "\nCMap entries: %u", m_cmapEntries);
                jau_append_string(sb, "\nFont glyph-count %u, num-glyphs %u", glyphCount(), m_font->numGlyphs());
                jau_append_string(sb, "\n");
            }
            jau_append_string(sb, "\n]");
            return sb;
        }
    };

}  // namespace jau::font::typecast2

#endif  // JAU_FONT_TYPECAST_FONT_HPP_
