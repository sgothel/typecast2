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

#ifndef JAU_FONT_TYPECAST_VISITOR_HPP_
#define JAU_FONT_TYPECAST_VISITOR_HPP_

#include <cstdint>

#include <jau/cstring_view.hpp>
#include <jau/functional.hpp>
#include <jau/math/geom/plane/affine_transform.hpp>

#include <jau/font/typecast2/glyph.hpp>

namespace jau::font::typecast2 {

    /**
     * Visiting the given (unicode) `codepoint` symbol, glyph ID and optional glyph name (post table)
     * @param codepoint (unicode) `codepoint` symbol
     * @param glyphID glyph ID
     * @param glyphName glyph name from post table
     * @return true to continue, otherwise false to end traversal
     */
    typedef jau::function<bool(const uint32_t codepoint, const uint16_t glyphID, jau::cstring_view glyphName)> CodepointIDVisitorCB;

    /**
     * Visiting the given Glyph
     * @param glyph Glyph which may contain an OutlineShape via Glyph::getShape().
     * @return true to continue, otherwise false to end traversal
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    using GlyphVisitorCB = jau::function<bool(const GlyphSRef<OutlineShape>&)>;

    /**
     * Visiting the given Glyph w/ its applied `AffineTransform`.
     *
     * Java `Font.GlyphVisitor`.
     * @param glyph Glyph
     * @param transform the `AffineTransform` applied on the glyph's bounds
     * @return true to continue, otherwise false to end traversal
     */
    template <jau::math::geom::OutlinesReadOnlyConcept OutlineShape>
    using GlyphTransformVisitorCB = jau::function<bool(const GlyphSRef<OutlineShape>&, const jau::math::geom::plane::AffineTransform&)>;

}  // namespace jau::font::typecast2

#endif  // JAU_FONT_TYPECAST_VISITOR_HPP_
