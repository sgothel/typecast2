/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright © 2011-2026 Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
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

#include <jau/basic_collections.hpp>
#include <jau/cstring_view.hpp>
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
#include <jau/font/typecast2/ot/point.hpp>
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

    /// User provided OutlineShape builder, see ExampleOutlineShapeBuilder @ ExampleOutlineShape.hpp
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShapeT>
    struct OutlineShapeBuilder {
        /// Used OutlineShape
        using OutlineShape = OutlineShapeT;
        /// Used shared_ptr<OutlineShape>
        using OutlineShapeSRef = std::shared_ptr<OutlineShape>;

        /// Used Glyph<OutlineShape>
        using GlyphOS = Glyph<OutlineShape>;
        /// Used std::shared_ptr<Glyph<OutlineShape>>
        using GlyphOSSRef = std::shared_ptr<GlyphOS>;

        /// User provided OutlineShape builder based on given ot::Glyph and unitsPerEM
        using BuildShapeFunc = jau::function<OutlineShapeSRef(float unitsPerEM, const ot::Glyph &glyph)>;
        /// User provided OutlineShape builder for an empty contour shape based on given jau::math::geom::AABBox3f and unitsPerEM
        using BuildEmptyShapeFunc = jau::function<OutlineShapeSRef(float unitsPerEM, const jau::math::geom::AABBox3f &box)>;

        BuildShapeFunc buildShape;
        BuildEmptyShapeFunc buildEmptyShape;

        bool isValid() const noexcept { return buildShape != nullptr && buildEmptyShape != nullptr; }
    };

    /**
     * User Font wrapper for Typecast2 implementation.
     *
     * User defined geometry semantics are injected via the user provided
     * jau::math::geom::OutlinesReadOnlyConcept conforming implementation
     * as well as the provided OutlineShapeBuilder.
     * For inspiration, see test::app::example01::SampleOutlineShape in ExampleOutlineShape.hpp.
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
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShapeT>
    class Font : public Validity<Font<OutlineShapeT>> {
      public:
        /// Used OutlineShape
        using OutlineShape = OutlineShapeT;
        using FontValidity = Validity<Font<OutlineShape>>;
        using FontValidity::isValid;

        /// Used shared_ptr<OutlineShape>
        using OutlineShapeSRef = std::shared_ptr<OutlineShape>;
        /// Used Glyph<OutlineShape>
        using GlyphOS = Glyph<OutlineShape>;
        /// Used std::shared_ptr<Glyph<OutlineShape>>
        using GlyphOSSRef = std::shared_ptr<GlyphOS>;
        /// Used OutlineShapeBuilder<OutlineShape>
        using FontOutlineShapeBuilder = OutlineShapeBuilder<OutlineShape>;

        static constexpr uint16_t NAME_COPYRIGHT = 0;       ///< font name index for name table
        static constexpr uint16_t NAME_FAMILY = 1;          ///< font name index for name table
        static constexpr uint16_t NAME_SUBFAMILY = 2;       ///< font name index for name table
        static constexpr uint16_t NAME_UNIQUNAME = 3;       ///< font name index for name table
        static constexpr uint16_t NAME_FULLNAME = 4;        ///< font name index for name table
        static constexpr uint16_t NAME_VERSION = 5;         ///< font name index for name table
        static constexpr uint16_t NAME_MANUFACTURER = 8;    ///< font name index for name table
        static constexpr uint16_t NAME_DESIGNER = 9;        ///< font name index for name table

        static constexpr uint32_t UNDEF_SYMBOL = 0xffffu;   ///< The undefined (unicode) `codepoint` symbol, `UNDEF_SYMBOL`

      private:
        using FontValidity::invalidate;
        using FontValidity::setValid;

        /**
         * Glyph symbol and ID tuple of the `cmap` table, caching the lazily created glyph.
         * @see Glyph
         */
        struct SymAndID final {
            uint32_t m_codepoint;
            uint16_t m_id;
            jau::cstring_view m_name;  ///< glyph name from `post` table, empty if n/a
            GlyphOSSRef m_glyph;   ///< lazily created glyph, see glyphImpl()

            constexpr SymAndID(const uint32_t codepoint, const uint16_t id, const jau::cstring_view name) noexcept
            : m_codepoint(codepoint), m_id(id), m_name(name) { }
        };
        SymAndID m_undefSymAndID = SymAndID(UNDEF_SYMBOL, GlyphOS::ID_UNKNOWN, GlyphOS::dotUndefName);  ///< pre-created undefined glyph, `UNDEF_VALUE`

        FontOutlineShapeBuilder m_shapeBuilder = { .buildShape = nullptr, .buildEmptyShape = nullptr };
        ot::TTFontSRef m_font;
        ot::table::CmapFormatSRef m_cmapFormat;
        uint32_t m_cmapEntries;
        Metrics m_metrics;
        std::unordered_map<uint32_t, SymAndID> m_idToGlyph;
        std::unordered_map<uint32_t, SymAndID> m_codepointToGlyph;
        jau::CStringViewHashMap<SymAndID> m_nameToGlyph; // efficient cstring_view key map w/o storage

        uint8_t m_platform;
        uint8_t m_encoding;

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
                            jau::cstring_view name;
                            if (post) {
                                name = post.glyphName(id);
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

            m_undefSymAndID.m_glyph = createGlyphImpl(m_undefSymAndID.m_codepoint, m_undefSymAndID.m_id, m_undefSymAndID.m_name);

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
         * Returns the glyph for the given `cmap` triple
         *
         * @param codepoint the codepoint
         * @param glyph_id the glyph ID
         * @param glyph_name the glyph name
         * @return the glyph, never nullptr
         */
        GlyphOSSRef createGlyphImpl(const uint32_t codepoint, const uint16_t glyph_id, const jau::cstring_view glyph_name) const noexcept {
            const ot::Glyph glyph = m_font->createGlyph(glyph_id); // transient
            const bool isUndefined = GlyphOS::ID_UNKNOWN == glyph_id || GlyphOS::isUndefName(glyph_name);
            // Whitespace/Undefined: Drop full height 'metrics.ascentFU() - metrics.descentFU()', b/c of non-existing shape height.
            // Otherwise, layout on AABBox3f or created empty shape would pick up such default hhea-table ascent which might exceed actual string height.
            const int32_t whitespace_ascent = 0;
            int32_t glyph_advance;
            int32_t glyph_leftsidebearings;
            bool isWhitespace;
            jau::math::geom::AABBox3f glyph_bbox;
            OutlineShapeSRef shape;
            if (glyph.isValid()) {
                glyph_advance = glyph.advanceWidth();
                glyph_leftsidebearings = glyph.leftSideBearing();
                glyph_bbox = glyph.bbox();
                OutlineShapeSRef os = m_shapeBuilder.buildShape(m_metrics.unitsPerEM(), glyph);
                // ot::PointVec glyph_points;
                // glyph->movePointData(glyph_points);
                if (0 < os->vertexCount()) {
                    // Case 1: Either valid contour glyph, undefined or a whitespace (Case 2 with zero-area shape)
                    isWhitespace = isUndefined ? false : glyph_bbox.hasZeroArea2D();
                    shape = ( !isWhitespace && !isUndefined ) || GlyphOS::ID_UNKNOWN == glyph_id ? os : nullptr;
                } else {
                    // Case 2: Non-contour glyph -> whitespace or undefined
                    isWhitespace = !isUndefined;
                    glyph_bbox = jau::math::geom::AABBox3f({0.f, 0.f, 0.f}, {float(glyph_advance), whitespace_ascent, 0.f});
                    shape = GlyphOS::ID_UNKNOWN == glyph_id ? m_shapeBuilder.buildEmptyShape(m_metrics.unitsPerEM(), glyph_bbox) : nullptr;
                }
            } else {
                // Case 3: No glyph description available -> whitespace or undefined
                glyph_advance = advanceWidthFU(glyph_id);
                glyph_leftsidebearings = 0;
                isWhitespace = !isUndefined;
                glyph_bbox = jau::math::geom::AABBox3f({0.f, 0.f, 0.f}, {float(glyph_advance), whitespace_ascent, 0.f});
                shape = GlyphOS::ID_UNKNOWN == glyph_id ? m_shapeBuilder.buildEmptyShape(m_metrics.unitsPerEM(), glyph_bbox) : nullptr;
            }
            const ot::table::KernTable &kern = m_font->kernTable();
            const ot::table::KernSubtable *kernSub = kern ? kern.subtable0() : nullptr;

            GlyphOSSRef result;
            if (!do_noexcept([&]() {
                result = std::make_shared<GlyphOS>(this, &m_metrics, codepoint, glyph_id, glyph_name,
                                                   glyph_bbox, glyph_advance, glyph_leftsidebearings, kernSub,
                                                   std::move(shape), isUndefined, isWhitespace); // consuming/move shape
            })) {
                return m_undefSymAndID.m_glyph; // last resort
            }
            if (result->isValid()) {
                return result;
            }
            return m_undefSymAndID.m_glyph;
        }

      public:
        /// Invalid font instance w/o FontOutlineShapeBuilder, can't be used for read or anything at all but move re-assignment.
        Font() noexcept { invalidate_impl(); }

        /// Empty invalid font, can be used for read
        Font(const FontOutlineShapeBuilder &shapeBuilder) noexcept
        : m_shapeBuilder(shapeBuilder)
        { init_font_cmapFormat(); }

        Font(const Font &) = delete;
        Font &operator=(const Font &) = delete;

        Font(Font &&) noexcept = default;
        Font &operator=(Font &&) noexcept = default;

        /**
         * Creates a Font using the given TrueType font.
         *
         * @param font the composed TrueType font, must be valid
         */
        Font(const FontOutlineShapeBuilder &shapeBuilder, ot::TTFontSRef font) noexcept
        : m_shapeBuilder(shapeBuilder), m_font(std::move(font))
        {
            init();
        }

        /**
         * Creates a Font using the first font of the given OT font collection.
         *
         * @param fontset the OT font collection, its first font will be taken and must be valid
         * @see Font(const ot::TTFont &)
         */
        Font(const FontOutlineShapeBuilder &shapeBuilder, const ot::OTFontCollection &fontset) noexcept
        : m_shapeBuilder(shapeBuilder)
        {
            set(fontset);
        }

      protected:
        void invalidate_impl() noexcept final {
            m_cmapEntries = 0;
            m_idToGlyph.clear();
            m_codepointToGlyph.clear();
            m_nameToGlyph.clear();
            m_metrics = Metrics();
            m_undefSymAndID = SymAndID(UNDEF_SYMBOL, GlyphOS::ID_UNKNOWN, GlyphOS::dotUndefName);  ///< pre-created undefined glyph, `UNDEF_VALUE`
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
        Font(const FontOutlineShapeBuilder &shapeBuilder, const std::string &path) noexcept
        : Font(shapeBuilder, ot::OTFontCollection(path))
        { }

        /**
         * Opens a standalone font file.
         *
         * @param path the path of the font file
         * @return isValid(), i.e. true if successful, otherwise false.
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
        jau::cstring_view name(const uint16_t nameIndex) const noexcept {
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
        size_t definedCount(const std::string_view utf8_text) noexcept {
            size_t res = 0;
            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8_text.data());
            const uint8_t *data_end = data_next + utf8_text.size();
            while (data_next < data_end &&
                   jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
            {
                const GlyphSRef g = glyphByCodepoint(codepoint);
                if (nullptr != g && !g->isUndefined()) {
                    ++res;
                }
            }
            return res;
        }

        /** Returns the glyph `codepoint` symbol mapped to given glyph `name`. */
        uint32_t glyphCodepoint(const std::string_view name) const noexcept {
            const auto it = m_nameToGlyph.find(name);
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

        /** Returns the glyph name mapped to given (unicode) `codepoint` symbol. */
        jau::cstring_view glyphName(const uint32_t codepoint) const noexcept {
            const auto it = m_codepointToGlyph.find(codepoint);
            return m_codepointToGlyph.end() != it ? it->second.m_name : GlyphOS::dotUndefName;
        }

        /** Returns the glyph ID mapped to given (unicode) `codepoint` symbol. */
        uint16_t glyphID(const uint32_t codepoint) const noexcept {
            const auto it = m_codepointToGlyph.find(codepoint);
            return m_codepointToGlyph.end() != it ? it->second.m_id : GlyphOS::ID_UNKNOWN;
        }

      private:
        const SymAndID & symIDByCodepoint(const uint32_t codepoint) const noexcept {
            const auto it_cp = m_codepointToGlyph.find(codepoint);
            if (m_codepointToGlyph.end() == it_cp) {
                return m_undefSymAndID;
            }
            return it_cp->second;
        }

      public:
        /// Returns whether the glyph for the specific 'codepoint' has been created. UNDEF_SYMBOL is always created.
        bool isGlyphByCodepointCached(const uint32_t codepoint) const noexcept {
            if (codepoint == UNDEF_SYMBOL) {
                return true;
            }
            const auto it_cp = m_codepointToGlyph.find(codepoint);
            return m_codepointToGlyph.end() != it_cp &&
                   it_cp->second.m_glyph;
        }
        /// Returns whether the glyph for the specific 'glyphID' has been created. Glyph<OutlineShape>::ID_UNKNOWN is always created.
        bool isGlyphByIDCached(const uint16_t glyphID) const noexcept {
            if (glyphID == GlyphOS::ID_UNKNOWN) {
                return true;
            }
            const auto it_id = m_idToGlyph.find(glyphID);
            return m_idToGlyph.end() != it_id &&
                   it_id->second.m_glyph;
        }
        /// Returns whether the glyph for the specific 'glyphName' has been created. Glyph<OutlineShape>::dotUndefName is always created.
        bool isGlyphByNameCached(const std::string_view glyphName) const noexcept {
            if (glyphName == GlyphOS::dotUndefName) {
                return true;
            }
            const auto it_name = m_nameToGlyph.find(glyphName);
            return m_nameToGlyph.end() != it_name &&
                   it_name->second.m_glyph;
        }

        /** Returns the glyph mapped to given glyph `name`. */
        const GlyphOSSRef& glyphByName(const std::string_view glyphName) noexcept {
            const auto it_name = m_nameToGlyph.find(glyphName);
            if (m_nameToGlyph.end() == it_name) {
                return m_undefSymAndID.m_glyph;
            }
            SymAndID &data = it_name->second;
            if (data.m_glyph) {
                return data.m_glyph;
            }
            // name map
            data.m_glyph = createGlyphImpl(data.m_codepoint, data.m_id, data.m_name);

            // codepoint map
            const auto it_cp = m_codepointToGlyph.find(data.m_codepoint);
            if (m_codepointToGlyph.end() != it_cp && nullptr == it_cp->second.m_glyph) {
                it_cp->second.m_glyph = data.m_glyph;
            }

            // id map
            const auto it_id = m_idToGlyph.find(data.m_id);
            if (m_idToGlyph.end() != it_id && nullptr == it_id->second.m_glyph) {
                it_id->second.m_glyph = data.m_glyph;
            }
            return data.m_glyph;
        }

        /** Returns the glyph mapped to given (unicode) `codepoint` symbol. */
        const GlyphOSSRef& glyphByCodepoint(const uint32_t codepoint) noexcept {
            const auto it_cp = m_codepointToGlyph.find(codepoint);
            if (m_codepointToGlyph.end() == it_cp) {
                return m_undefSymAndID.m_glyph;
            }
            SymAndID &data = it_cp->second;
            if (data.m_glyph) {
                return data.m_glyph;
            }
            // codepoint map
            data.m_glyph = createGlyphImpl(data.m_codepoint, data.m_id, data.m_name);

            // id map
            const auto it_id = m_idToGlyph.find(data.m_id);
            if (m_idToGlyph.end() != it_id && nullptr == it_id->second.m_glyph) {
                it_id->second.m_glyph = data.m_glyph;
            }

            // name map
            const auto it_name = m_nameToGlyph.find(data.m_name);
            if (m_nameToGlyph.end() != it_name && nullptr == it_name->second.m_glyph) {
                it_name->second.m_glyph = data.m_glyph;
            }
            return data.m_glyph;
        }

        /** Returns the glyph using given ID, see `glyphCount()`. */
        const GlyphOSSRef& glyphByID(const uint16_t glyphID) noexcept {
            const auto it_id = m_idToGlyph.find(glyphID);
            if (m_idToGlyph.end() == it_id) {
                return m_undefSymAndID.m_glyph;
            }
            SymAndID &data = it_id->second;
            if (data.m_glyph) {
                return data.m_glyph;
            }
            // id map
            data.m_glyph = createGlyphImpl(data.m_codepoint, data.m_id, data.m_name);

            // codepoint map
            const auto it_cp = m_codepointToGlyph.find(data.m_codepoint);
            if (m_codepointToGlyph.end() != it_cp && nullptr == it_cp->second.m_glyph) {
                it_cp->second.m_glyph = data.m_glyph;
            }

            // name map
            const auto it_name = m_nameToGlyph.find(data.m_name);
            if (m_nameToGlyph.end() != it_name && nullptr == it_name->second.m_glyph) {
                it_name->second.m_glyph = data.m_glyph;
            }
            return data.m_glyph;
        }

        /**
         * Visit all (unicode) `codepoint` symbol, glyph ID and glyph name triple of this font.
         *
         * No glyph will be created if not yet cached.
         * @param ordered pass true if `cmap` order is desired (2 loops + 1 map-lookup), otherwise unordered as stored in hash-map (1 loop)
         * @param visitor handling each (unicode) `codepoint` symbol, glyph ID and glyph name triple.
         * @return number of visited codepoints where visitor returned true.
         */
        uint32_t forAllCodepoints(bool ordered, const CodepointIDVisitorCB &visitor) noexcept {
            if (!isValid()) {
                return 0;
            }
            uint32_t count = 0;
            if (!ordered) {
                for (const std::pair<const uint32_t, SymAndID> &n : m_codepointToGlyph) {
                    if (!visitor(n.second.m_codepoint, n.second.m_id, n.second.m_name)) {
                        return count;
                    }
                    ++count;
                }
            } else {
                for (uint32_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                    const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                    for (uint32_t codepoint = range.startCode(); codepoint <= range.endCode(); ++codepoint) {
                        const SymAndID &data = symIDByCodepoint(codepoint);
                        if (!visitor(codepoint, data.m_id, data.m_name)) {
                            return count;
                        }
                        ++count;
                    }
                }
            }

            return count;
        }

        /**
         * Visit all glyphs of this font.
         *
         * Warning: All glyphs will be created and cached.
         * @param ordered pass true if `cmap` order is desired (2 loops + 1 map-lookup), otherwise unordered as stored in hash-map (1 loop)
         * @param visitor handling each glyph
         * @return number of visited glyphs where visitor returned true.
         */
        uint32_t forAllGlyphs(bool ordered, const GlyphVisitorCB<OutlineShape> &visitor) noexcept {
            if (!isValid()) {
                return 0;
            }
            uint32_t count = 0;
            if (!ordered) {
                for (const std::pair<const uint32_t, SymAndID> &n : m_codepointToGlyph) {
                    if (!visitor(n.second.m_glyph)) {
                        return count;
                    }
                    ++count;
                }
            } else {
                for (uint32_t i = 0; i < m_cmapFormat->rangeCount(); ++i) {
                    const ot::table::CmapFormat::Range range = m_cmapFormat->range(i);
                    for (uint32_t codepoint = range.startCode(); codepoint <= range.endCode(); ++codepoint) {
                        const GlyphOSSRef &g = glyphByCodepoint(codepoint);
                        if (!visitor(g)) {
                            return count;
                        }
                        ++count;
                    }
                }
            }
            return count;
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
            jau::math::geom::plane::AffineTransform aff_mat;

            const int32_t lineHeight = lineHeightFU();

            int32_t y = 0;
            int32_t advanceTotal = 0;
            const GlyphOS *leftGlyph = nullptr;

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
                    aff_mat.setToIdentity();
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
                        aff_mat.translate(float(advanceTotal), float(y));
                        res.resize(aff_mat.transform(g->boundsFU()));
                        advanceTotal += g->advanceWidthFU();
                    } else {
                        // regular contour
                        if (nullptr != leftGlyph) {
                            advanceTotal += leftGlyph->kerningFU(g->id());
                        }
                        aff_mat.translate(float(advanceTotal), float(y));
                        res.resize(aff_mat.transform(g->boundsFU()));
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
         * Returns accurate bounding box by taking each glyph's font em-sized OutlineShape into account.
         *
         * Glyph shape bounds is based on each glyph's OutlineShape and `hhea' composed line height.
         *
         * This method is only exposed to validate the produced OutlineShape against glyphBounds(std::string_view).
         * @param transform the `AffineTransform` applied on the glyph's bounds
         * @param utf8_text UTF8 text string
         * @return the transformed bounding box of the given text in font em-size [0..1]
         * @see processString(const GlyphTransformVisitorCB &, const jau::math::geom::plane::AffineTransform &, std::u16string_view)
         */
        jau::math::geom::AABBox3f glyphShapeBounds(const jau::math::geom::plane::AffineTransform &transform,
                                                   const std::string_view utf8_text) noexcept {
            return processString(transform, utf8_text,
                                 [](const GlyphOSSRef&, const jau::math::geom::plane::AffineTransform&) noexcept { return true; });
        }

        /**
         * Visit each glyph of the string with the constrained `GlyphTransformVisitor`,
         * applying the given `transform` on each glyph's bounds and returning the union bounds.
         *
         * The processed shapes are in font em-size [0..1],
         * but can be adjusted with the given transform, progressed and passed to the visitor.
         *
         * @param transform the `AffineTransform` applied on the glyph's bounds
         * @param utf8_text UTF8 text string
         * @param visitor handling each glyph w/ its applied `AffineTransform`
         * @return the transformed bounding box of the given text in font em-size [0..1]
         */
        jau::math::geom::AABBox3f processString(const jau::math::geom::plane::AffineTransform &transform,
                                                const std::string_view utf8_text,
                                                const GlyphTransformVisitorCB<OutlineShape> &visitor) noexcept
        {
            jau::math::geom::AABBox3f res;
            jau::math::geom::plane::AffineTransform aff_mat;

            if (utf8_text.empty()) {
                return res;
            }
            const float lineH = lineHeight();

            float y = 0.f;
            float advanceTotal = 0.f;
            const GlyphOS *leftGlyph = nullptr;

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
                    aff_mat = transform;
                    const GlyphSRef g = glyphByCodepoint(codepoint);
                    if (!g) {
                        continue;
                    }
                    if (g->isUndefined()) {
                        // break kerning, drop undefined
                        advanceTotal += g->advanceWidth();
                        leftGlyph = nullptr;
                    } else if (g->isWhitespace()) {
                        // break kerning, but include its bounding box space and visit the visitor
                        leftGlyph = nullptr;
                        aff_mat.translate(advanceTotal, y);
                        res.resize(aff_mat.transform(g->bounds()));
                        if (!visitor(g, aff_mat)) {
                            return res;
                        }
                        advanceTotal += g->advanceWidth();
                    } else {
                        // regular contour
                        if (leftGlyph) {
                            advanceTotal += leftGlyph->kerning(g->id());
                        }
                        aff_mat.translate(advanceTotal, y);
                        res.resize(aff_mat.transform(g->shape()->bounds())); // actual OutlineShape bounds
                        if (!visitor(g, aff_mat)) {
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

    /**
     * Returns the hash code based on the font's `NAME_UNIQUNAME`.
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    size_t Glyph<OutlineShape>::hashCode() const noexcept {
        if (nullptr == m_font) {
            return 0;
        }
        // 31 * x == (x << 5) - x
        const size_t hash = 31 + m_font->hashCode();
        return (hash << 5) - hash + m_id;
    }

    /**
     * Returns true if other instance is of same font and same glyph ID.
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    bool Glyph<OutlineShape>::equals(const Glyph<OutlineShape> &o) const noexcept {
        if (this == &o) {
            return true;
        }
        return nullptr != m_font && nullptr != o.m_font &&
               m_font->equals(*o.m_font) && o.m_id == m_id;
    }

    /**
     * Returns all glyph details as string.
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    std::string Glyph<OutlineShape>::fullString() const noexcept {
        const ot::table::PostTable *post = m_font ? &m_font->postTable() : nullptr;
        std::string sb;
        jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
        std::string contour_s;
        jau::reserve_string(contour_s, jau::cfmt::default_string_capacity + 1);
        if (isNonContour()) {
            jau_append_string(contour_s, "non-cont(%s%s)",
                              isWhitespace() ? "whitespace" : "",
                              isUndefined() ? "undefined" : "");
        } else {
            jau_append_string(contour_s, "contour");
        }
        jau_append_string(sb, "Glyph[id 0x%x, cp 0x%x, name '%s', '%s', %s, ",
                          m_id, m_codepoint, m_name, jau::utf::codepointToUTF8(m_codepoint), contour_s);
        if (m_shape) {
            jau_append_string(sb, "shape[%uo, %uv, %s], ",
                              m_shape->outlineCount(), m_shape->vertexCount(), m_shape->isComplex() ? "complex" : "simple");
        } else {
            jau_append_string(sb, "shape[nil], ");
        }
        jau_append_string(sb, "advance %d, leftSideBearings %d, %s]",
                          m_advance, m_leftSideBearings, boundsFU().toStirng());

        jau_append_string(sb, "\n    Kerning: size %u, horiz %s, cross %s", kerningPairCount(),
                          isKerningHorizontal() ? "true" : "false",
                          isKerningCrossstream() ? "true" : "false");
        const int32_t left = m_id;
        for (size_t i = 0; i < m_kerning.size(); ++i) {
            const uint16_t right = m_kerning[i].m_rightGlyphID;
            const std::string leftS = post ? std::string(post->glyphName(left)) + "/" + std::to_string(left)
                                                      : std::to_string(left);
            const std::string rightS = post ? std::string(post->glyphName(right)) + "/" + std::to_string(right)
                                                       : std::to_string(left);
            jau_append_string(sb, "\n      kp[%u]: %s -> %s = %d", i, leftS, rightS, m_kerning[i].m_value);
        }
        return sb;
    }

}  // namespace jau::font::typecast2

/** \example ExampleOutlineShape.hpp
 * Example implementation of jau::math::geom::OutlinesReadOnlyConcept and namespace jau::font::typecast2::OutlineShapeBuilder,
 * to instantiate jau::font::typecast2::Font and jau::font::typecast2::Glyph. See TestFontBringup01.cpp unit test.
 */

/** \example TestFontBringup01.cpp
 * Small unit tests demonstrating UTF-8 jau::font::typecast2::Glyph lookup of a jau::font::typecast2::Font,
 * utilizing an example implementation of jau::math::geom::OutlinesReadOnlyConcept
 * and namespace jau::font::typecast2::OutlineShapeBuilder (ExampleOutlineShape.hpp).
 */

#endif  // JAU_FONT_TYPECAST_FONT_HPP_
