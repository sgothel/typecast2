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

#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

#include <jau/debug.hpp>
#include <jau/utf_dfa_decode.hpp>

#include <jau/font/typecast2/Version.hpp>
#include <jau/font/typecast2/font.hpp>
#include <jau/font/typecast2/visitor.hpp>

#include "ExampleOutlineShape.hpp"

#include <jau/test/catch2_ext.hpp>

using namespace jau::util;


TEST_CASE( "Typecast Header Compilation Test 00", "[header][compile]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(true == jau::font::typecast2::VERSION.hasMajor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasMinor());
    REQUIRE(true == jau::font::typecast2::VERSION.hasSub());
    REQUIRE(true == jau::font::typecast2::VERSION.hasString());

    using namespace test::app::example01;
    ExampleOutlineShapeBuilder shapeBuilder;

    Font f1(shapeBuilder, "resources/fonts/freefont/FreeSansBold.ttf");
    jau_fprintf(stderr, "01: %s\n", f1.fullString(true).c_str());
    if (!f1.isValid()) {
        return;
    }

    std::string_view text1 = "Hello World";
    std::u8string text2_u8 = u8"\u00F1o caf\u00E9 \u20AC !";
    std::string_view text2 = jau::utf::make_stringview(text2_u8);

    for(const auto& t : { text1, text2 }) {
        size_t i = 0;
        jau_fprintf(stderr, "Text: %u: %s\n", jau::utf::dfa::length_u8(t), t);
        jau::math::geom::plane::AffineTransform transform; // identity
        f1.processString(transform, t, [&i](const GlyphSRef &g, const jau::math::geom::plane::AffineTransform&) {
            jau_fprintf(stderr, "- T [%u]: %s\n", i++, *g);
            jau_fprintf(stderr, "  - Glyph  bbox [0..1] %s\n", g->bounds());
            if (g->shape()) {
                jau_fprintf(stderr, "  - OShape bbox [0..1] %s\n", g->shape()->bounds());
            }
            return true;
        });
    }
    {
        size_t i = 0;
        f1.forAllGlyphs([&i](const GlyphSRef &g) {
            jau_fprintf(stderr, "A [%u]: %s\n", i++, *g);
            return true;
        });
    }
    jau_fprintf(stderr, "02: %s\n", f1.fullString(true).c_str());
}

