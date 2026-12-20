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
#include <jau/io/file_util.hpp>

#include <jau/font/typecast2/Version.hpp>
#include <jau/font/typecast2/font.hpp>
#include <jau/font/typecast2/visitor.hpp>

#include "ExampleOutlineShape.hpp"

#include <jau/test/catch2_ext.hpp>

using namespace jau::util;


TEST_CASE( "Typecast Header Compilation Test 00", "[header][compile]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;

    using namespace test::app::example01;
    ExampleOutlineShapeBuilder shapeBuilder;
    jau_fprintf(stderr, "cwd: %s\n", jau::io::fs::get_cwd());
    // dir typecast2
    std::string fontFileName = "resources/fonts/freefont/FreeSansBold.ttf";
    if (!jau::io::fs::exists(fontFileName, true)) {
        // dir typecast2/build
        fontFileName = "../resources/fonts/freefont/FreeSansBold.ttf";
        if (!jau::io::fs::exists(fontFileName, true)) {
            // dir typecast2/build/debug-gcc
            fontFileName = "../../resources/fonts/freefont/FreeSansBold.ttf";
            if (!jau::io::fs::exists(fontFileName, true)) {
                // dir typecast2/build/debug-gcc/test
                fontFileName = "../../../resources/fonts/freefont/FreeSansBold.ttf";
                if (!jau::io::fs::exists(fontFileName, true)) {
                    REQUIRE(false); // bail out w/ error
                }
            }
        }
    }

    Font f1(shapeBuilder, fontFileName);
    jau_fprintf(stderr, "01: %s\n", f1.fullString(true).c_str());
    if (!f1.isValid()) {
        REQUIRE(false); // bail out w/ error
    }
    REQUIRE(f1.glyphCount() > 0);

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
            REQUIRE(g->font() != nullptr);
            REQUIRE(g->isValid());
            return true;
        });
    }
    {
        size_t i = 0;
        f1.forAllGlyphs([&i](const GlyphSRef &g) {
            jau_fprintf(stderr, "A [%u]: %s\n", i++, *g);
            REQUIRE(g->font() != nullptr);
            REQUIRE(g->isValid());
            return true;
        });
    }
    jau_fprintf(stderr, "02: %s\n", f1.fullString(true).c_str());
}

