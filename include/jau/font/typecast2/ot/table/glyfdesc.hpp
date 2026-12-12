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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC_HPP_

#include <cstdint>
#include <string>

#include <jau/validity.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Specifies access to glyph description classes, simple and composite.
     */
    class GlyphDescription : public Validity<GlyphDescription> {
      public:
        /**
         * Index of the glyph in the Glyf table.
         *
         * @see Glyf::description(uint16_t)
         */
        virtual uint16_t glyphIndex() const noexcept = 0;

        /**
         * uint16
         *
         * If the number of contours is greater than or equal to zero, this is a
         * simple glyph. If negative, this is a composite glyph — the value -1
         * should be used for composite glyphs.
         */
        virtual int32_t numberOfContours() const noexcept = 0;

        /**
         * int16    xMin    Minimum x for coordinate data.
         */
        virtual int16_t xMinimum() const noexcept = 0;

        /**
         * int16    yMin    Minimum y for coordinate data.
         */
        virtual int16_t yMinimum() const noexcept = 0;

        /**
         * int16    xMax    Maximum x for coordinate data.
         */
        virtual int16_t xMaximum() const noexcept = 0;

        /**
         * int16    yMax    Maximum y for coordinate data.
         */
        virtual int16_t yMaximum() const noexcept = 0;

        /**
         * uint16 endPtsOfContours[numberOfContours] Array of point indices for the
         * last point of each contour, in increasing numeric order.
         */
        virtual uint16_t endPtOfContours(const uint16_t contour) const noexcept = 0;

        /**
         * The flags for the point with the given index.
         *
         * @see GlyfDescript::ON_CURVE_POINT
         * @see GlyfDescript::X_SHORT_VECTOR
         * @see GlyfDescript::Y_SHORT_VECTOR
         * @see GlyfDescript::REPEAT_FLAG
         * @see GlyfDescript::X_IS_SAME_OR_POSITIVE_X_SHORT_VECTOR
         * @see GlyfDescript::Y_IS_SAME_OR_POSITIVE_Y_SHORT_VECTOR
         * @see GlyfDescript::OVERLAP_SIMPLE
         */
        virtual uint8_t flags(const uint16_t i) const noexcept = 0;

        /// Returns the x-coordinate of the point with the given index.
        virtual int16_t xCoordinate(const uint16_t i) const noexcept = 0;

        /// Returns the y-coordinate of the point with the given index.
        virtual int16_t yCoordinate(const uint16_t i) const noexcept = 0;

        /// Returns true if this is a composite glyph description.
        virtual bool isComposite() const noexcept = 0;

        /// Returns the number of points of this glyph description.
        virtual uint16_t pointCount() const noexcept = 0;

        /// Returns the number of contours of this glyph description.
        virtual uint16_t contourCount() const noexcept = 0;

        //  public int getComponentIndex(int c);
        //  public int getComponentCount();
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC_HPP_
