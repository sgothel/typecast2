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

using namespace test::app::example01;
static Font font1 = Font(ExampleOutlineShapeBuilder());

TEST_CASE( "Test 01 Font ProcessString-01", "[font][process]" ) {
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
    CHECK(true == font1.read(fontFileName));
    jau_fprintf(stderr, "01: %s\n", font1.toString().c_str());
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);
}

TEST_CASE( "Test 01 Font ForAllCodepoints (no glyph)", "[font][for-all-codepoints]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);

    size_t i = 0;
    int64_t count_ordered = font1.forAllCodepoints(true, [&i](const uint32_t codepoint, const uint16_t glyphID, jau::cstring_view glyphName) {
        jau_fprintf(stderr, "CP-O [idx %5u]: cp %#4.4x, id %#4.4x, name %s\n", i++, codepoint, glyphID, glyphName);
        const bool expected = codepoint == Font::UNDEF_SYMBOL; //< only UNDEF_SYMBOL is expected to be created at this point
        REQUIRE(expected == font1.isGlyphByCodepointCached(codepoint));
        REQUIRE(expected == font1.isGlyphByIDCached(glyphID));
        REQUIRE(expected == font1.isGlyphByNameCached(glyphName));
        return true;
    });
    REQUIRE(count_ordered > 0);
    jau_fprintf(stderr, "Got %d codepoints (ordered)\n", count_ordered);

    i = 0;
    int64_t count_unordered = font1.forAllCodepoints(false, [&i](const uint32_t codepoint, const uint16_t glyphID, jau::cstring_view glyphName) {
        jau_fprintf(stderr, "CP-U [idx %5u]: cp %#4.4x, id %#4.4x, name %s\n", i++, codepoint, glyphID, glyphName);
        const bool expected = codepoint == Font::UNDEF_SYMBOL; //< only UNDEF_SYMBOL is expected to be created at this point
        REQUIRE(expected == font1.isGlyphByCodepointCached(codepoint));
        REQUIRE(expected == font1.isGlyphByIDCached(glyphID));
        REQUIRE(expected == font1.isGlyphByNameCached(glyphName));
        return true;
    });
    REQUIRE(count_unordered > 0);
    jau_fprintf(stderr, "Got %d codepoints (unordered\n", count_unordered);
    REQUIRE(jau::abs(count_ordered - count_unordered) < 2);
}

TEST_CASE( "Test 02 Font ForAllGlyphs (glyph creation)", "[font][for-all-glyphs]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);

    size_t i = 0;
    size_t count_ordered = font1.forAllGlyphs(true, [&i](const GlyphSRef &g) {
        jau_fprintf(stderr, "G-O [%u]: %s\n", i++, *g);
        REQUIRE(g->font() != nullptr);
        REQUIRE(g->isValid());
        REQUIRE(true == font1.isGlyphByCodepointCached(g->codepoint()));
        REQUIRE(true == font1.isGlyphByIDCached(g->id()));
        REQUIRE(true == font1.isGlyphByNameCached(g->name()));
        return true;
    });
    jau_fprintf(stderr, "Got %u codepoints (ordered)\n", i++, count_ordered);
}

TEST_CASE( "Test 03 Font ForAllCodepoints (glyph already created)", "[font][for-all-codepoints]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);

    size_t i = 0;
    int64_t count_ordered = font1.forAllCodepoints(true, [&i](const uint32_t codepoint, const uint16_t glyphID, jau::cstring_view glyphName) {
        jau_fprintf(stderr, "CP-O [idx %5u]: cp %#4.4x, id %#4.4x, name %s\n", i++, codepoint, glyphID, glyphName);
        REQUIRE(true == font1.isGlyphByCodepointCached(codepoint));
        REQUIRE(true == font1.isGlyphByIDCached(glyphID));
        REQUIRE(true == font1.isGlyphByNameCached(glyphName));
        const GlyphSRef &g_cp = font1.glyphByCodepoint(codepoint);
        const GlyphSRef &g_id = font1.glyphByID(glyphID);
        const GlyphSRef &g_name = font1.glyphByName(glyphName);
        REQUIRE(g_cp != nullptr);
        REQUIRE(g_id != nullptr);
        REQUIRE(g_name != nullptr);
        CHECK(g_cp->isValid());
        CHECK(g_id->isValid());
        CHECK(g_name->isValid());
        REQUIRE(glyphName == g_cp->name());
        REQUIRE(glyphName == g_id->name());
        REQUIRE(glyphName == g_name->name());
        REQUIRE(codepoint == g_cp->codepoint());
        REQUIRE(codepoint == g_id->codepoint());
        REQUIRE(codepoint == g_name->codepoint());
        REQUIRE(glyphID == g_cp->id());
        REQUIRE(glyphID == g_id->id());
        REQUIRE(glyphID == g_name->id());
        CHECK(g_cp.get() == g_id.get());
        CHECK(g_cp.get() == g_name.get());
        jau_fprintf(stderr, "- by-cp:   %p %s\n", g_cp.get(), *g_cp);
        if (false) {
            jau_fprintf(stderr, "- by-id:   %p %s\n", g_id.get(), *g_id);
            jau_fprintf(stderr, "- by-name: %p %s\n", g_name.get(), *g_name);
        }
        return true;
    });
    REQUIRE(count_ordered > 0);
    jau_fprintf(stderr, "Got %d codepoints (ordered)\n", count_ordered);

    i = 0;
    int64_t count_unordered = font1.forAllCodepoints(false, [&i](const uint32_t codepoint, const uint16_t glyphID, jau::cstring_view glyphName) {
        jau_fprintf(stderr, "CP-U [idx %5u]: cp %#4.4x, id %#4.4x, name %s\n", i++, codepoint, glyphID, glyphName);
        REQUIRE(true == font1.isGlyphByCodepointCached(codepoint));
        REQUIRE(true == font1.isGlyphByIDCached(glyphID));
        REQUIRE(true == font1.isGlyphByNameCached(glyphName));
        const GlyphSRef &g_name = font1.glyphByName(glyphName);
        const GlyphSRef &g_id = font1.glyphByID(glyphID);
        const GlyphSRef &g_cp = font1.glyphByCodepoint(codepoint);
        REQUIRE(g_cp != nullptr);
        REQUIRE(g_id != nullptr);
        REQUIRE(g_name != nullptr);
        CHECK(g_cp->isValid());
        CHECK(g_id->isValid());
        CHECK(g_name->isValid());
        REQUIRE(glyphName == g_cp->name());
        REQUIRE(glyphName == g_id->name());
        REQUIRE(glyphName == g_name->name());
        REQUIRE(codepoint == g_cp->codepoint());
        REQUIRE(codepoint == g_id->codepoint());
        REQUIRE(codepoint == g_name->codepoint());
        REQUIRE(glyphID == g_cp->id());
        REQUIRE(glyphID == g_id->id());
        REQUIRE(glyphID == g_name->id());
        CHECK(g_cp.get() == g_id.get());
        CHECK(g_cp.get() == g_name.get());
        jau_fprintf(stderr, "- by-cp:   %p %s\n", g_cp.get(), *g_cp);
        if (false) {
            jau_fprintf(stderr, "- by-id:   %p %s\n", g_id.get(), *g_id);
            jau_fprintf(stderr, "- by-name: %p %s\n", g_name.get(), *g_name);
        }
        return true;
    });
    REQUIRE(count_unordered > 0);
    jau_fprintf(stderr, "Got %d codepoints (unordered\n", count_unordered);
    REQUIRE(jau::abs(count_ordered - count_unordered) < 2);
}

TEST_CASE( "Test 10 Font ProcessString-01", "[font][process]" ) {
    std::cout << "jau::font::typecast2 version: " << jau::font::typecast2::VERSION << std::endl;
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);

    std::string_view text1 = "Hello World";
    std::u8string text2_u8 = u8"\u00F1o caf\u00E9 \u20AC !";
    std::string_view text2 = jau::utf::make_stringview(text2_u8);

    for(const auto& t : { text1, text2 }) {
        size_t i = 0;
        jau_fprintf(stderr, "Text: %u: %s\n", jau::utf::dfa::length_u8(t), t);
        jau::math::geom::plane::AffineTransform transform; // identity
        font1.processString(transform, t, [&i](const GlyphSRef &g, const jau::math::geom::plane::AffineTransform&) {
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
}

TEST_CASE( "Test 98 Font fullString", "[font]" ) {
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);
    jau_fprintf(stderr, "98: %s\n", font1.fullString(false).c_str());
}
TEST_CASE( "Test 99 Font verylong fullString", "[font]" ) {
    REQUIRE(font1.isValid());
    REQUIRE(font1.glyphCount() > 0);
    jau_fprintf(stderr, "99: %s\n", font1.fullString(true).c_str());
}
