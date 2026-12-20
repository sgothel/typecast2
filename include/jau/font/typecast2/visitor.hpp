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

#ifndef JAU_FONT_TYPECAST_VISITOR_HPP_
#define JAU_FONT_TYPECAST_VISITOR_HPP_

#include <cstdint>

#include <jau/functional.hpp>
#include <jau/math/geom/plane/affine_transform.hpp>

#include <jau/font/typecast2/glyph.hpp>

namespace jau::font::typecast2 {

    /**
     * Visiting the given (unicode) `codepoint` symbol and glyph ID.
     * @param codepoint (unicode) `codepoint` symbol
     * @param glyphID glyph ID
     * @return true to continue, otherwise false to end traversal
     */
    typedef jau::function<bool(const uint32_t codepoint, const uint16_t glyphID)> CodepointIDVisitorCB;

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
