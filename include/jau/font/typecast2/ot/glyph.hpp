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

#ifndef JAU_FONT_TYPECAST_OT_GLYPH_HPP_
#define JAU_FONT_TYPECAST_OT_GLYPH_HPP_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/point.hpp>
#include <jau/math/geom/aabbox3f.hpp>

namespace jau::font::typecast2::ot {

    /**
     * An individual glyph within a font.
     *
     * Either a TrueType glyph or Type 2 Charstring glyph.
     * @see TTGlyph
     */
    class Glyph : public Validity<Glyph> {
      protected:
        uint16_t m_glyphId = 0;            ///< the glyph ID, natively a `uint16_t` glyph index
        int16_t m_leftSideBearing = 0;
        int32_t m_advanceWidth = 0;
        jau::math::geom::AABBox3f m_bbox;  ///< the bounding box in font-units, set by the glyph implementations
        PointVec m_points;

        void invalidate_impl() noexcept override {
            m_points.clear();
        }
      public:
        Glyph(const Glyph &) = default;
        Glyph &operator=(const Glyph &) = default;
        Glyph(Glyph &&) noexcept = default;
        Glyph &operator=(Glyph &&) noexcept = default;

        /**
         * Creates an invalid glyph with the given ID and left-side-bearing and advance-width.
         * @param glyphId the glyph ID
         */
        Glyph(const uint16_t glyphId, const int16_t lsb, const int32_t advance) noexcept
        : m_glyphId(glyphId), m_leftSideBearing(lsb), m_advanceWidth(advance) { }

        /// Return the assigned glyph ID of this instance
        constexpr uint16_t id() const noexcept { return m_glyphId; }

        /**
         * Return the AABBox in font-units.
         *
         * This is either the GlyphDescripton's min- and maximum for TTF
         * or the calculated box over all points.
         */
        constexpr const jau::math::geom::AABBox3f &bbox() const noexcept { return m_bbox; }

        /// Clear the point data of this glyph.
        void clearPointData() noexcept { m_points.clear(); }

        /// Transfers the point data to the target and create an empty PointVec in this instance
        void movePointData(PointVec &target) noexcept {
            target = std::move(m_points);
            m_points = PointVec();
        }

        /// hmtx value
        constexpr int32_t advanceWidth() const noexcept { return m_advanceWidth; }

        /// hmtx value
        constexpr int16_t leftSideBearing() const noexcept { return m_leftSideBearing; }

        /**
         * Returns the point with the given index.
         *
         * C++ returns a npoint point instead.
         * @see jau::font::typecast2::ot::npoint
         */
        const Point &point(const uint16_t i) const noexcept {
            return i < m_points.size() ? m_points[i] : npoint;
        }

        /// Returns the number of points of this glyph.
        constexpr uint16_t pointCount() const noexcept { return static_cast<uint16_t>(m_points.size()); }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            const std::string bboxStr = m_bbox.toString();
            jau_append_string(sb, "Glyph id %u, points %u, advance %d, %s",
                              m_glyphId, m_points.size(), m_advanceWidth, bboxStr);
            return sb;
        }

        /**
         * @param factor a 16.16 fixed value
         */
        void scale(const int32_t factor) noexcept {
            for (Point &point : m_points) {
                //  Note: Java int arithmetic wraps around on overflow, use int64_t intermediates
                //  to reproduce that behavior and avoid C++ signed-overflow UB
                //   _point.x = ((_point.x << 10) * factor) >> 26;
                //   _point.y = ((_point.y << 10) * factor) >> 26;
                point.set( static_cast<int32_t>((static_cast<int64_t>(point.x()) << 10) * factor) >> 26,
                           static_cast<int32_t>((static_cast<int64_t>(point.y()) << 10) * factor) >> 26);
            }
            m_leftSideBearing = static_cast<int16_t>((static_cast<int64_t>(m_leftSideBearing) * factor) >> 6);
            m_advanceWidth = static_cast<int32_t>((static_cast<int64_t>(m_advanceWidth) * factor) >> 6);
        }
    };
    typedef std::shared_ptr<Glyph> GlyphSRef;

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_GLYPH_HPP_
