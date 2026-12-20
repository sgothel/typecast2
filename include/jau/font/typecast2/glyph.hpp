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

#ifndef JAU_FONT_TYPECAST_GLYPH_HPP_
#define JAU_FONT_TYPECAST_GLYPH_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <jau/string_cfmt.hpp>
#include <jau/string_util.hpp>
#include <jau/utf_common.hpp>
#include <jau/math/geom/aabbox3f.hpp>
#include <jau/math/geom/concepts.hpp>

#include <jau/font/typecast2/metrics.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/kern.hpp>

namespace jau::font::typecast2 {

    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    class Font;

    /**
     * Glyph for font
     *
     * User defined geometry semantics are injected via the user provided
     * jau::math::geom::OutlinesReadOnlyConcept conforming implementation.
     * For inspiration, see test::app::example01::SampleOutlineShape in ExampleOutlineShape.hpp.
     *
     * - http://developer.apple.com/textfonts/TTRefMan/RM06/Chap6cmap.html
     * - http://developer.apple.com/textfonts/TTRefMan/RM06/Chap6glyf.html
     * - http://www.microsoft.com/typography/otspec/glyf.htm
     *
     * The `Font` and `Metrics` instances are owned by the owning `Font` and must outlive
     * this glyph instance, which is created and cached by `Font` itself.
     * @see Font
     * @see Metrics
     * @see ot::Glyph
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    class Glyph final : public Validity<Glyph<OutlineShape>> {
      public:
        using OutlineShapeSRef = std::shared_ptr<OutlineShape>;

        // reserved special glyph IDs
        // http://scripts.sil.org/cms/scripts/page.php?item_id=IWS-Chapter08#ba57949e
        static constexpr uint16_t ID_UNKNOWN = 0u;
        static constexpr uint16_t INVALID_ID = 0xffffu;
        static constexpr uint16_t MAX_ID = 0xfffeu;

        static constexpr std::string_view dotUndefName = ".notdef"; ///< undefined glyph name `.notdef`
        static constexpr std::string_view nullName = "NULL";        ///< null name `NULL`
        static constexpr std::string_view nullLowerName = "null";   ///< null lower-case name `null`
        static constexpr std::string_view dotNullName = ".null";    ///< dot-null name `.null`

      private:
        using GlyphValidity = Validity<Glyph<OutlineShape>>;

        /**
         * Kerning pair entry, the right glyph ID and the kerning value in font-units.
         *
         * Ordered by right glyph ID to allow binary search, see `kerningFU()`.
         * @see ot::table::KerningPair
         */
        struct KerningPairEntry final {
            uint16_t m_rightGlyphID;
            int32_t m_value;
        };

        /// Initial capacity of the kerning pair array, grown on demand
        static constexpr size_t initialKerningPairCapacity = 64;

        uint32_t m_codepoint;  ///< this glyph's mapped (unicode) `codepoint` symbol
        uint16_t m_id;         ///< this glyph's ID
        std::string m_name;    ///< this glyph's name, sourced from `post` table
        bool m_isUndefined;
        bool m_isWhitespace;
        const Font<OutlineShape> *m_font;  ///< non-owning, the owning font
        const Metrics *m_metrics;          ///< non-owning, owned by the owning font
        jau::math::geom::AABBox3f m_bbox;  ///< in font-units
        int32_t m_advance;                 ///< in font-units, from `hmtx`
        int32_t m_leftSideBearings;        ///< in font-units, from `hmtx`
        std::vector<KerningPairEntry> m_kerning;
        bool m_kerningHorizontal;
        bool m_kerningCrossstream;
        OutlineShapeSRef m_shape;

      public:
        /**
         * Returns true if the given glyph name denotes an undefined glyph.
         *
         * @see isUndefined()
         */
        static constexpr bool isUndefName(const std::string_view name) noexcept {
            return name == dotUndefName || name == nullName ||
                   name == nullLowerName || name == dotNullName;
        }

        Glyph(const Glyph &) = delete;
        Glyph &operator=(const Glyph &) = delete;

        Glyph(Glyph &&) noexcept = default;
        Glyph &operator=(Glyph &&) noexcept = default;

        /**
         * Creates a Glyph.
         *
         * @param font the owning font, non-owning
         * @param metrics the owning font's metrics, non-owning
         * @param codepoint unicode codepoint
         * @param id this glyph's ID
         * @param name from `post` table
         * @param bbox in font-units
         * @param advance from hmtx in font-units
         * @param leftSideBearings from hmtx in font-units
         * @param kernSub the `kern` subtable, may be nullptr
         * @param isUndefined whether this glyph denotes an undefined symbol
         * @param isWhitespace whether this glyph denotes a whitespace
         * @param shape a valid non-nullptr OutlineShape shared reference
         */
        Glyph(const Font<OutlineShape> *font, const Metrics *metrics, const uint32_t codepoint, const uint16_t id,
              const std::string_view name, const jau::math::geom::AABBox3f &bbox, const int32_t advance,
              const int32_t leftSideBearings, const ot::table::KernSubtable *kernSub,
              OutlineShapeSRef && shape, const bool isUndefined, const bool isWhitespace) noexcept
        : m_codepoint(codepoint), m_id(id), m_name(name),
          m_isUndefined(isUndefined), m_isWhitespace(isWhitespace),
          m_font(font), m_metrics(metrics), m_bbox(bbox),
          m_advance(advance), m_leftSideBearings(leftSideBearings),
          m_kerningHorizontal(true), m_kerningCrossstream(true),
          m_shape(std::move(shape))
        {
            if (kernSub && kernSub->isValid() && kernSub->areKerningValues()) {
                if (!reserve_noexcept(initialKerningPairCapacity, m_kerning)) {
                    GlyphValidity::invalidate(jau::cfmt::format("couldn't reserve %u kerning table", initialKerningPairCapacity));
                    return;
                }
                const size_t pairCount = kernSub->kerningPairCount();
                for (size_t i = 0; i < pairCount; ++i) {
                    const ot::table::KerningPair *kpair = kernSub->kerningPair(i);
                    if (nullptr == kpair) {
                        continue;
                    }
                    if (kpair->left() == id) {
                        m_kerning.push_back(KerningPairEntry{ kpair->right(), kpair->value() });
                    } else if (kpair->left() > id) {
                        break;  // early out
                    }
                }
                m_kerningHorizontal = kernSub->isHorizontal();
                m_kerningCrossstream = kernSub->isCrossstream();
            }
            GlyphValidity::setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_font = nullptr;
            m_metrics = nullptr;
            m_bbox.reset();
            m_kerning.clear();
            m_name = dotUndefName;
        }

      public:
        /** Returns the {@link Font} owning this {@link Glyph}. */
        constexpr const Font<OutlineShape> *font() const noexcept { return m_font; }

        /// Returns this glyph's mapped (unicode) `codepoint` symbol.
        constexpr uint32_t codepoint() const noexcept { return m_codepoint; }

        /// Returns this glyph's ID
        constexpr uint16_t id() const noexcept { return m_id; }

        /// Returns the glyph's name, source from `post` table
        constexpr std::string_view name() const noexcept { return m_name; }

        /**
         * Returns true if the Glyph denotes an undefined `id()` symbol, determined as follows
         * - it's glyph index is `ID_UNKNOWN`, i.e. `0x00`
         * - has the `name()` `.notdef`, `NULL`, `null` or `.null`
         *
         * An undefined glyph has a default `bounds()` and `advanceWidth()`.
         * Being an undefined shape excludes `isWhitespace()`.
         * @see isWhitespace()
         * @see isNonContour()
         */
        constexpr bool isUndefined() const noexcept { return m_isUndefined; }

        /**
         * Returns true if the Glyph denotes a whitespace, determined as follows
         * - is not `isUndefined()`
         * - has no original underlying shape
         * - has an underlying shape with a zero sized area
         *
         * A whitespace glyph has a valid `bounds()` and `advanceWidth()`.
         * Being a whitespace glyph excludes `isUndefined()`.
         * @see isUndefined()
         * @see isNonContour()
         */
        constexpr bool isWhitespace() const noexcept { return m_isWhitespace; }

        /**
         * Returns true if `isWhitespace()` or `isUndefined()`.
         * @see isWhitespace()
         * @see isUndefined()
         */
        constexpr bool isNonContour() const noexcept { return m_isUndefined || m_isWhitespace; }

        /** Returns the AABBox3f in font-units, borrowing internal instance. */
        constexpr const jau::math::geom::AABBox3f &boundsFU() const noexcept { return m_bbox; }

        /**
         * Returns the AABBox in font em-size [0..1], creating a new copy.
         */
        jau::math::geom::AABBox3f bounds() const noexcept {
            if (!GlyphValidity::isValid()) [[unlikely]] {
                return jau::math::geom::AABBox3f();
            }
            jau::math::geom::AABBox3f dest(m_bbox);
            return dest.scale2(m_metrics->unitsPerEMInv());
        }

        /** Returns advance in font units, sourced from `hmtx` table. */
        constexpr int32_t advanceWidthFU() const noexcept { return m_advance; }

        /** Returns advance in font em-size [0..1], sourced from `hmtx` table. */
        constexpr float advanceWidth() const noexcept { return GlyphValidity::isValid() ? scale(m_advance) : 0; }

        /** Returns leftSideBearings in font units, sourced from `hmtx` table. */
        constexpr int32_t leftSideBearingsFU() const noexcept { return m_leftSideBearings; }

        /** Returns leftSideBearings in font em-size [0..1], sourced from `hmtx` table. */
        constexpr float leftSideBearings() const noexcept { return GlyphValidity::isValid() ? scale(m_leftSideBearings) : 0; }

        /// True if kerning values are horizontal, otherwise vertical
        constexpr bool isKerningHorizontal() const noexcept { return m_kerningHorizontal; }

        /// True if kerning values are perpendicular to text flow, otherwise along with flow
        constexpr bool isKerningCrossstream() const noexcept { return m_kerningCrossstream; }

        /** Returns the number of kerning values stored for this glyph, associated to a right hand glyph. */
        constexpr size_t kerningPairCount() const noexcept { return m_kerning.size(); }

        /**
         * Returns the optional kerning inter-glyph distance within words between this glyph and the given right glyph_id in font-units.
         *
         * @param rightGlyphID right glyph code id
         * @return font-units
         */
        int32_t kerningFU(const uint16_t rightGlyphID) const noexcept {
            // binary search in ordered kerning table
            size_t l = 0;
            size_t h = m_kerning.size();
            while (l < h) {
                const size_t i = l + (h - l) / 2;
                const uint16_t k_right = m_kerning[i].m_rightGlyphID;
                if (k_right < rightGlyphID) {
                    l = i + 1;
                } else if (k_right > rightGlyphID) {
                    h = i;
                } else {
                    return m_kerning[i].m_value;
                }
            }
            return 0;
        }

        /**
         * Returns the optional kerning inter-glyph distance within words between this glyph and the given right glyph_id in fractional font em-size [0..1].
         *
         * @param rightGlyphID right glyph code id
         * @return fractional font em-size distance [0..1]
         */
        constexpr float kerning(const uint16_t rightGlyphID) const noexcept {
            return GlyphValidity::isValid() ? scale(kerningFU(rightGlyphID)) : 0;
        }

        /// Returns the build OutlineShape shared_ptr or nullptr if non-contour (whitespace, undefined, ..)
        const OutlineShapeSRef &shape() const noexcept { return m_shape; }

        /**
         * Returns the hash code based on the font's `NAME_UNIQUNAME`.
         *
         * Defined in font.hpp, requires the complete `Font` definition.
         */
        size_t hashCode() const noexcept;

        /**
         * Returns true if other instance is of same font and same glyph ID.
         *
         * Defined in font.hpp, requires the complete `Font` definition.
         */
        bool equals(const Glyph &o) const noexcept;

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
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
            jau_append_string(sb, "advance %d, leftSideBearings %d, kerning[size %u, horiz %s, cross %s]]",
                              m_advance, m_leftSideBearings, m_kerning.size(),
                              isKerningHorizontal() ? "true" : "false",
                              isKerningCrossstream() ? "true" : "false");
            return sb;
        }

        /**
         * Returns all glyph details as string.
         *
         * Defined in font.hpp, requires the complete `Font` definition to access the `post` table.
         */
        std::string fullString() const noexcept;

      private:
        /// Font em-size scaling via the owning font's metrics.
        constexpr float scale(const int32_t funits) const noexcept {
            return m_metrics->scale(funits);
        }
    };

    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    using GlyphSRef = std::shared_ptr<Glyph<OutlineShape>>;

    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    inline std::ostream &operator<<(std::ostream &out, const Glyph<OutlineShape> &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2

#endif  // JAU_FONT_TYPECAST_GLYPH_HPP_
