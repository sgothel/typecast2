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

#ifndef JAU_FONT_TYPECAST_OT_TTGLYPH_HPP_
#define JAU_FONT_TYPECAST_OT_TTGLYPH_HPP_

#include <cstddef>
#include <cstdint>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/glyph.hpp>
#include <jau/font/typecast2/ot/point.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc2.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot {

    /**
     * An individual TrueType glyph within a font.
     *
     * Converted from Java `TTGlyph`.
     * @see Glyph
     * @see table::GlyphDescription
     */
    class TTGlyph final : public Glyph {
      private:
        /**
         * Set the points of a glyph from the GlyphDescription
         *
         * Java checks `gd != null`, but the constructor already dereferences `gd`
         * via `gd.getGlyphIndex()`, hence a reference is used here.
         */
        void describe(const table::GlyphDescription &gd) noexcept {
            uint16_t endPtIndex = 0;
            const uint16_t pointCount = gd.pointCount();
            if (!reserve_noexcept(pointCount, m_points)) {
                invalidate();
                return;
            }
            for (size_t i = 0; i < pointCount; ++i) {
                const bool endPt = gd.endPtOfContours(endPtIndex) == i;
                if (endPt) {
                    endPtIndex++;
                }
                m_points.emplace_back(gd.xCoordinate(i),
                                      gd.yCoordinate(i),
                                      (gd.flags(i) & table::GlyfDescript::ON_CURVE_POINT) != 0,
                                      endPt);
            }

            // Append the origin and advanceWidth points (n & n+1)
            // _points[pointCount] = new Point(0, 0, true, true);
            // _points[pointCount+1] = new Point(_advanceWidth, 0, true, true);

            m_bbox.setSize(gd.xMinimum(), gd.yMinimum(), 0.f,
                           gd.xMaximum(), gd.yMaximum(), 0.f);
            setValid();
        }

      public:
        constexpr TTGlyph() noexcept = default;

        TTGlyph(const TTGlyph &) = default;
        TTGlyph &operator=(const TTGlyph &) = default;
        TTGlyph(TTGlyph &&) noexcept = default;
        TTGlyph &operator=(TTGlyph &&) noexcept = default;

        /**
         * Construct a Glyph from a TrueType outline described by
         * a GlyphDescription.
         * @param gd The glyph description of the glyph.
         * @param lsb The Left Side Bearing.
         * @param advance The advance width.
         */
        TTGlyph(const table::GlyphDescription &gd, const int16_t lsb, const uint16_t advance) noexcept
        : Glyph(gd.glyphIndex(), lsb, advance)
        {
            describe(gd);
        }

        constexpr jau::type_info classType() const noexcept final { return jau::make_ctti<TTGlyph>(); }
    };

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_TTGLYPH_HPP_
