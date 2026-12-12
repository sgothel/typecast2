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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_PANOSE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_PANOSE_HPP_

#include <string>
#include "jau/string_cfmt.hpp"
#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * The OS/2 PANOSE Classification, providing ten classification values
     * describing the visual characteristics of a font.
     *
     * Used by the OS/2 table for font matching and substitution.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/os2
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/os2#panose
     */
    class Panose final {
      private:
        uint8_t m_familyType;
        uint8_t m_serifStyle;
        uint8_t m_weight;
        uint8_t m_proportion;
        uint8_t m_contrast;
        uint8_t m_strokeVariation;
        uint8_t m_armStyle;
        uint8_t m_letterform;
        uint8_t m_midline;
        uint8_t m_xHeight;

        Panose(uint8_t panose[/*10*/]) noexcept {
            m_familyType = panose[0];
            m_serifStyle = panose[1];
            m_weight = panose[2];
            m_proportion = panose[3];
            m_contrast = panose[4];
            m_strokeVariation = panose[5];
            m_armStyle = panose[6];
            m_letterform = panose[7];
            m_midline = panose[8];
            m_xHeight = panose[9];
        }
        friend class Os2Table;

      public:
        Panose() noexcept = default;

        Panose(const Panose &) noexcept = default;
        Panose &operator=(const Panose &) noexcept = default;
        Panose(Panose &&) noexcept = default;
        Panose &operator=(Panose &&) noexcept = default;

        constexpr uint8_t familyType() const noexcept { return m_familyType; }
        constexpr uint8_t serifStyle() const noexcept { return m_serifStyle; }
        constexpr uint8_t weight() const noexcept { return m_weight; }
        constexpr uint8_t proportion() const noexcept { return m_proportion; }
        constexpr uint8_t contrast() const noexcept { return m_contrast; }
        constexpr uint8_t strokeVariation() const noexcept { return m_strokeVariation; }
        constexpr uint8_t armStyle() const noexcept { return m_armStyle; }
        constexpr uint8_t letterForm() const noexcept { return m_letterform; }
        constexpr uint8_t midline() const noexcept { return m_midline; }
        constexpr uint8_t xHeight() const noexcept { return m_xHeight; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "%u %u %u %u %u %u %u %u %u %u",
                              m_familyType, m_serifStyle, m_weight, m_proportion, m_contrast,
                              m_strokeVariation, m_armStyle, m_letterform, m_midline, m_xHeight);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_PANOSE_HPP_
