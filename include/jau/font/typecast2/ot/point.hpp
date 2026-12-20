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

#ifndef JAU_FONT_TYPECAST_OT_POINT_HPP_
#define JAU_FONT_TYPECAST_OT_POINT_HPP_

#include <cstdint>
#include <limits>
#include <string>
#include "jau/string_cfmt.hpp"

#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot {

    /**
     * A point in 2D space, e.g. used for glyph outline coordinates.
     *
     * TODO: Validate whether int16_t could be used, i.e. max TT coordinate bits, potential issues
     * - Composite glyphs w/ uint16_t offset
     * - T2 interpreter using int32_t stack values
     */
    class Point final {
      private:
        int32_t m_x;
        int32_t m_y;
        bool m_onCurve : 1;
        bool m_endOfContour : 1;
        // bool m_touched : 1 = false;

      public:
        constexpr Point() noexcept
        : m_x(0), m_y(0), m_onCurve(false), m_endOfContour(false) { }

        constexpr Point(const Point &) noexcept = default;
        constexpr Point &operator=(const Point &) noexcept = default;
        constexpr Point(Point &&) noexcept = default;
        constexpr Point &operator=(Point &&) noexcept = default;

        constexpr Point(const int32_t x, const int32_t y, const bool onCurve, const bool endOfContour) noexcept
        : m_x(x), m_y(y), m_onCurve(onCurve), m_endOfContour(endOfContour) { }

        constexpr int32_t x() const noexcept { return m_x; }
        constexpr int32_t y() const noexcept { return m_y; }
        constexpr bool onCurve() const noexcept { return m_onCurve; }
        constexpr bool endOfContour() const noexcept { return m_endOfContour; }

        constexpr void set(int32_t x, int32_t y) noexcept { m_x = x; m_y = y; }
        constexpr void setOnCurve(bool v) noexcept { m_onCurve = v; }
        constexpr void setEndOfContour(bool v) noexcept { m_endOfContour = v; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "P[%d/%d, on %s, end %s]",
                              m_x, m_y, m_onCurve, m_endOfContour);
            return sb;
        }
    };
    /// Denotes a no-point sentinel, e.g. when retrieving a point by index etc.
    inline constexpr Point npoint = Point(std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::min(), false, false);

    typedef std::vector<Point> PointVec;

    inline std::ostream &operator<<(std::ostream &out, const Point &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_POINT_HPP_
