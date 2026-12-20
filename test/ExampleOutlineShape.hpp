/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */

#ifndef JAU_FONT_TYPECAST_EXAMPLE_OUTLINESHAPE_HPP_
#define JAU_FONT_TYPECAST_EXAMPLE_OUTLINESHAPE_HPP_

#include <cassert>
#include <cstring>
#include <string>

#include <jau/debug.hpp>
#include <jau/functional.hpp>
#include <jau/math/vec2f.hpp>
#include <jau/math/geom/aabbox3f.hpp>

#include <jau/font/typecast2/ot/point.hpp>
#include <jau/font/typecast2/glyph.hpp>
#include <jau/font/typecast2/font.hpp>
#include <jau/font/typecast2/visitor.hpp>

namespace test::app::example01 {
    class SampleOutlineShape {
      public:
        typedef size_t size_type;

      private:
        size_t m_outlineCount = 0;
        size_t m_vertexCount = 0;
        jau::math::geom::AABBox3f m_box;
        bool m_isComplex = false;
        int m_outlineState = 0; ///< -1 cubic, 0 undef, 1 quadratic

      public:
        /** Returns the number of outlines. */
        constexpr size_type outlineCount() const noexcept { return m_outlineCount; }

        /** Returns the total vertex number of all outlines. */
        constexpr size_type vertexCount() const noexcept { return m_vertexCount; }

        /// Returns the bounding box of this OutlineShape
        constexpr const jau::math::geom::AABBox3f& bounds() const noexcept { return m_box; }

        /**
         * Returns whether at least one `polyline` outline is of complex shape.
         *
         * A polyline with less than 3 elements is marked a simple shape for simplicity.
         */
        constexpr bool isComplex() const noexcept { return m_isComplex; }

        /// Returns a brief string representation of this OutlineShape
        std::string toString() const noexcept { return "SampleOutlineShape"; }

        // dummy implementation, but giving minimum stat functionality

        void closeLastOutline(bool) noexcept { ++m_outlineCount; }
        void addEmptyOutline() noexcept { ++m_outlineCount; }
        void addVertex(int /*pos*/, float x, float y, bool /*onCurve*/) noexcept {
            ++m_vertexCount;
            m_box.resize(x, y, 0);
        }

        /**
         * Claim this outline's vertices are all quadratic_nurbs (1),
         * hence no cubic transformations will be performed.
         */
        void setIsQuadraticNurbs() noexcept {
            m_outlineState = 1;
        }
    };

    /// Ensure OutlineShape fulfills the OutlinesReadOnlyConcept requirement
    static_assert( jau::math::geom::OutlinesReadOnlyConcept<SampleOutlineShape> );

    using jau::font::typecast2::ot::Point;

    /// User provided OutlineShape builder
    struct ExampleOutlineShapeBuilder : public jau::font::typecast2::OutlineShapeBuilder<SampleOutlineShape> {
        using OutlineShapeBuilder = jau::font::typecast2::OutlineShapeBuilder<SampleOutlineShape>;
        using OutlineShapeBuilder::OutlineShape;
        using OutlineShapeBuilder::OutlineShapeSRef;
        using OutlineShapeBuilder::GlyphOS;
        using OutlineShapeBuilder::GlyphOSSRef;

        /// User provided OutlineShape builder based on given ot::Glyph and unitsPerEM
        using OutlineShapeBuilder::BuildShapeFunc;
        /// User provided OutlineShape builder for an empty contour shape based on given jau::math::geom::AABBox3f and unitsPerEM
        using OutlineShapeBuilder::BuildEmptyShapeFunc;

        bool PRINT_CODE = false;

      private:
        constexpr uint32_t cmod(uint32_t start, uint32_t i, uint32_t count) noexcept {
            return start + ( i % count );
        }

        void addShapeMoveTo(const OutlineShapeSRef &shape, const jau::math::Point2f &p1) noexcept {
            if( PRINT_CODE ) {
                jau_fprintf(stderr, "// shape->MoveTo:\n");
                jau_fprintf(stderr, "shape->closeLastOutline(false);\n");
                jau_fprintf(stderr, "shape->addEmptyOutline();\n");
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p1.x, p1.y, true);
            }
            shape->closeLastOutline(false);
            shape->addEmptyOutline();
            shape->addVertex(0, p1.x,  p1.y, true);
        }
        void addShapeLineTo(const OutlineShapeSRef &shape, const jau::math::Point2f &p1) noexcept {
            if( PRINT_CODE ) {
                jau_fprintf(stderr, "// shape->LineTo:\n");
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p1.x, p1.y, true);
            }
            shape->addVertex(0, p1.x,  p1.y, true);
        }
        void addShapeQuadTo(const OutlineShapeSRef &shape, const jau::math::Point2f &p1, const jau::math::Point2f &p2) noexcept {
            if( PRINT_CODE ) {
                jau_fprintf(stderr, "// shape->QuadTo:\n");
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p1.x, p1.y, false);
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p2.x, p2.y, true);
            }
            shape->addVertex(0, p1.x,  p1.y, false);
            shape->addVertex(0, p2.x,  p2.y, true);
        }
        void addShapeCubicTo(const OutlineShapeSRef &shape, const jau::math::Point2f &p1, const jau::math::Point2f &p2, const jau::math::Point2f &p3) noexcept {
            if( PRINT_CODE ) {
                jau_fprintf(stderr, "// shape->CubicTo:\n");
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p1.x, p1.y, false);
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p2.x, p2.y, false);
                jau_fprintf(stderr, "shape->addVertex(%d, %ff, %ff, %b);\n", 0, p3.x, p3.y, true);
            }
            shape->addVertex(0, p1.x,  p1.y, false);
            shape->addVertex(0, p2.x,  p2.y, false);
            shape->addVertex(0, p3.x,  p3.y, true);
        }

        OutlineShapeSRef buildEmptyShapeImpl(float unitsPerEM, const jau::math::geom::AABBox3f &box) noexcept {
            OutlineShapeSRef shape = std::make_shared<OutlineShape>();
            if( PRINT_CODE ) { jau_fprintf(stderr, "\n// Start Empty Shape\n"); }
            const float x1 = box.low().x / unitsPerEM;
            const float x2 = box.high().x / unitsPerEM;
            const float y1 = box.low().y / unitsPerEM;
            const float y2 = box.high().y / unitsPerEM;
            {
                // Outer TTF glyph winding is expected Winding.CW, moved into OutlineShape in reverse as Winding.CCW.
                addShapeMoveTo(shape, {x1, y1});
                addShapeLineTo(shape, {x1, y2});
                addShapeLineTo(shape, {x2, y2});
                addShapeLineTo(shape, {x2, y1});
                addShapeLineTo(shape, {x1, y1});
                shape->closeLastOutline(false);
            }
            {
                // Inner TTF glyph winding is expected Winding.CCW, moved into OutlineShape in reverse as Winding.CW.
                const float dxy_FU = box.width() < box.height() ? box.width() : box.height();
                const float dxy = dxy_FU / unitsPerEM / 20.f;
                addShapeMoveTo(shape, {x1+dxy, y1+dxy});
                addShapeLineTo(shape, {x2-dxy, y1+dxy});
                addShapeLineTo(shape, {x2-dxy, y2-dxy});
                addShapeLineTo(shape, {x1+dxy, y2-dxy});
                addShapeLineTo(shape, {x1+dxy, y1+dxy});
                shape->closeLastOutline(false);
            }
            shape->setIsQuadraticNurbs();
            if( PRINT_CODE ) { jau_fprintf(stderr, "// End Empty Shape\n\n"); }
            return shape;
        }

        static constexpr jau::math::Point2f scalePoint(const Point &p, float scale) noexcept {
            return jau::math::Point2f{float(p.x()), float(p.y())}/scale;
        }
        /**
         * Returns the mid-value of two.
         *
         * Intentionally using integer arithmetic on unitPerEM sized values w/o rounding.
         */
        static constexpr jau::math::Point2f scaleMidPoint(const Point &p1, const Point &p2, float scale) noexcept {
            const int32_t mx = p1.x() + (p2.x() - p1.x())/2;
            const int32_t my = p1.y() + (p2.y() - p1.y())/2;
            return jau::math::Point2f{float(mx), float(my)}/scale;
        }

        OutlineShapeSRef buildShapeImpl(float unitsPerEM, const jau::font::typecast2::ot::Glyph &glyph) noexcept {
            if (!glyph) {
                return nullptr;
            }
            using jau::math::Point2f;

            // TTF Font: Only w/ quadratic curves
            OutlineShapeSRef shape = std::make_shared<OutlineShape>();
            shape->setIsQuadraticNurbs();
            // Iterate through all of the points in the glyph.  Each time we find a
            // contour end point, add the point range to the path.
            uint32_t startIndex = 0;
            uint32_t count = 0;
            uint32_t totalPoints = glyph.pointCount();
            for (size_t i = 0; i < totalPoints; ++i) {
                count++;
                const Point &pi = glyph.point(i);
                if ( pi.endOfContour() ) {
                    const uint32_t modulus = count;
                    uint32_t offset = 0;
                    while ( offset < count ) {
                        const uint16_t point_0_idx = cmod(startIndex, offset, modulus);
                        const Point &point_m = glyph.point( cmod(startIndex, offset-1, modulus) );
                        const Point &point_0 = glyph.point(point_0_idx);
                        const Point &point_1 = glyph.point( cmod(startIndex, offset+1, modulus) );
                        const Point &point_2 = glyph.point( cmod(startIndex, offset+2, modulus) );

                        // final Point point_3 = offset+3 < count ? glyph.getPoint(startIndex + offset+3) : null;
                        if(offset == 0) {
                            if (point_0.onCurve()) {
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B0a: move-to p0\n", point_0_idx); }
                                addShapeMoveTo(shape, scalePoint(point_0, unitsPerEM));
                            } else if (point_m.onCurve()) {
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B0b: move-to pM\n", cmod(startIndex, offset-1, modulus)); }
                                addShapeMoveTo(shape, scalePoint(point_m, unitsPerEM));
                                offset--;
                                count--;
                                continue;
                            } else {
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B0c: move-to pMh\n", point_0_idx); }
                                addShapeMoveTo(shape, scaleMidPoint(point_m, point_0, unitsPerEM));
                            }
                        }
                        if (point_0.onCurve()) {
                            if (point_1.onCurve()) {
                                // Branch-1: point.onCurve && p1.onCurve
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B1: line-to p0-p1\n", point_0_idx); }
                                addShapeLineTo(shape, scalePoint(point_1, unitsPerEM));
                                offset++;
                            } else {
                                if (point_2.onCurve()) {
                                    // Branch-2: point.onCurve && !p1.onCurve && p2.onCurve
                                    if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B2: quad-to p0-p1-p2\n", point_0_idx); }
                                    addShapeQuadTo(shape, scalePoint(point_1, unitsPerEM), scalePoint(point_2, unitsPerEM));
                                    offset+=2;
                                } else {
                                    /** if (null != point_3 && point_3.onCurve) {
                                        // Not required, handled via B4 and subsequent B6!
                                        // Branch-3: point.onCurve && !p1.onCurve && !p2.onCurve && p3.onCurve
                                        if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B3: p0-p1-p1_2, p1_2-p2-p3 **** 2QUAD\n", point_0_idx); }
                                        addShapeQuadTo(shape, point_1, midValue(point_1.x(), point_2.x()),
                                                       midValue(point_1.y(), point_2.y()));
                                        addShapeQuadTo(shape, point_2, point_3);
                                        offset+=3;
                                    } else */ {
                                        // Branch-4: point.onCurve && !p1.onCurve && !p2.onCurve && !p3.onCurve
                                        if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B4: quad-to p0-p1-p2h **** MID\n", point_0_idx); }
                                        addShapeQuadTo(shape, scalePoint(point_1, unitsPerEM), scaleMidPoint(point_1, point_2, unitsPerEM));
                                        offset+=2; // Skip p2 as done in Typecast
                                    }
                                }
                            }
                        } else {
                            if (!point_1.onCurve()) {
                                // Branch-5: !point.onCurve && !p1.onCurve
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B5: quad-to pMh-p0-p1h ***** MID\n", point_0_idx); }
                                addShapeQuadTo(shape, scalePoint(point_0, unitsPerEM), scaleMidPoint(point_0, point_1, unitsPerEM));
                                offset++;
                            } else {
                                // Branch-6: !point.onCurve && p1.onCurve
                                if( PRINT_CODE ) { jau_fprintf(stderr, "// %03d: B6: quad-to pMh-p0-p1\n", point_0_idx); }
                                addShapeQuadTo(shape, scalePoint(point_0, unitsPerEM), scalePoint(point_1, unitsPerEM));
                                offset++;
                            }
                        }
                    }
                    if( PRINT_CODE ) { jau_fprintf(stderr, "shape->closeLastOutline(false);\n\n"); }
                    shape->closeLastOutline(false);
                    startIndex = i + 1;
                    count = 0;
                }
            }
            return shape;
        }

      public:
        ExampleOutlineShapeBuilder() noexcept {
            OutlineShapeBuilder::buildShape = jau::bind_member(this, &ExampleOutlineShapeBuilder::buildShapeImpl);
            OutlineShapeBuilder::buildEmptyShape = jau::bind_member(this, &ExampleOutlineShapeBuilder::buildEmptyShapeImpl);
        }
    };

    using Font = jau::font::typecast2::Font<SampleOutlineShape>;
    using Glyph = Font::GlyphOS;
    using GlyphSRef = Font::GlyphOSSRef;
}

#endif // JAU_FONT_TYPECAST_EXAMPLE_OUTLINESHAPE_HPP_


