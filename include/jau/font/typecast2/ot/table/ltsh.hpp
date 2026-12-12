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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LTSH_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LTSH_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Linear Threshold table - 'LTSH'
     *
     * The LTSH table contains the vertical metrics threshold values for the
     * glyphs of a font, i.e. the highest PPEM value for which a glyph is
     * rendered with the current outline data before hinting instructions
     * cause a switch to a different contour set.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/ltsh
     */
    class LtshTable final : public Table<LtshTable> {
      private:
        uint16_t m_version;
        uint16_t m_numGlyphs;
        std::vector<uint8_t> m_yPels;

      public:
        constexpr LtshTable() = default;

        LtshTable(LtshTable &&) noexcept = default;
        LtshTable &operator=(LtshTable &&) noexcept = default;

        /**
         * Creates an 'LTSH' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_numGlyphs)) {
                invalidate();
                return false;
            }
            if (m_numGlyphs > 0u) {
                const size_t numGlyphs = m_numGlyphs;
                if (!resize_noexcept(numGlyphs, m_yPels)) {
                    invalidate();
                    return false;
                }
                if (numGlyphs != in.read(m_yPels.data(), numGlyphs)) {
                    invalidate();
                    return false;
                }
            }
            return setValid();
        }

      protected:
        constexpr void invalidate_impl() noexcept final {
            m_numGlyphs = 0;
            m_yPels.clear();
        }

      public:
        constexpr uint32_t type() const noexcept final { return LTSH; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'LTSH' Table - Linear Threshold Table\n-------------------------------------");
            jau_append_string(sb, "\n 'LTSH' Version:       %u", m_version);
            jau_append_string(sb, "\n Number of Glyphs:     %u", m_numGlyphs);
            jau_append_string(sb, "\n\n   Glyph #   Threshold\n   -------   ---------\n");
            const size_t numGlyphs = m_yPels.size();
            for (size_t i = 0; i < numGlyphs; ++i) {
                jau_append_string(sb, "   %u.        %u\n", uint32_t(i), m_yPels[i]);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LTSH_HPP_
