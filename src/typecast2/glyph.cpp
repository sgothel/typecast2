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


#include <jau/cpp_lang_util.hpp>
#include <jau/string_util.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/font.hpp>
#include <jau/font/typecast2/glyph.hpp>

namespace jau::font::typecast2 {

/**
 * Returns the hash code based on the font's `NAME_UNIQUNAME`.
 */
size_t Glyph::hashCode() const noexcept {
    if (nullptr == m_font) {
        return 0;
    }
    // 31 * x == (x << 5) - x
    const size_t hash = 31 + m_font->hashCode();
    return (hash << 5) - hash + m_id;
}

/**
 * Returns true if other instance is of same font and same glyph ID.
 */
bool Glyph::equals(const Glyph &o) const noexcept {
    if (this == &o) {
        return true;
    }
    return nullptr != m_font && nullptr != o.m_font &&
           m_font->equals(*o.m_font) && o.m_id == m_id;
}

/**
 * Returns all glyph details as string.
 */
std::string Glyph::fullString() const noexcept {
    // FIXME
    const ot::table::PostTable *post = m_font ? &m_font->postTable() : nullptr;
    std::string sb;
    jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
    std::string contour_s;
    jau::reserve_string(contour_s, jau::cfmt::default_string_capacity + 1);
    if (isNonContour()) {
        jau_append_string(contour_s, "non-cont(%s%s)",
                          isWhitespace() ? "whitespace" : "",
                          isUndefined() ? "undefined" : "");
    } else {
        jau_append_string(contour_s, "contour");
    }
    jau_append_string(sb, "Glyph[id 0x%x, cp 0x%x name '%s', %s, advance %d, leftSideBearings %d, %s]",
                      m_id, m_codepoint, m_name, contour_s, m_advance, m_leftSideBearings, boundsFU().toString());

    jau_append_string(sb, "\n    Kerning: size %u, horiz %s, cross %s", kerningPairCount(),
                      isKerningHorizontal() ? "true" : "false",
                      isKerningCrossstream() ? "true" : "false");
    const int32_t left = m_id;
    for (size_t i = 0; i < m_kerning.size(); ++i) {
        const uint16_t right = m_kerning[i].m_rightGlyphID;
        const std::string leftS = post ? std::string(post->glyphName(left)) + "/" + std::to_string(left)
                                                  : std::to_string(left);
        const std::string rightS = post ? std::string(post->glyphName(right)) + "/" + std::to_string(right)
                                                   : std::to_string(left);
        jau_append_string(sb, "\n      kp[%u]: %s -> %s = %d", i, leftS, rightS, m_kerning[i].m_value);
    }
    return sb;
}

}  // namespace jau::font::typecast2::cff
