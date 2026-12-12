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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GDEF_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GDEF_HPP_

#include <string>

#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/io/byte_stream.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Glyph Definition table - 'GDEF'
     *
     * The GDEF table defines glyphs that are of a particular type and that
     * have special processing rules that are applied by shaping engines.
     *
     * TODO: Implement
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gdef
     */
    class GdefTable final : public Table<GdefTable> {
      public:
        GdefTable() noexcept = default;

        GdefTable(GdefTable &&) noexcept = default;
        GdefTable &operator=(GdefTable &&) noexcept = default;

        /// Creates a 'GDEF' table. Currently a NOP (TODO)
        GdefTable(jau::io::ByteStream &) noexcept { }

      public:
        constexpr uint32_t type() const noexcept final { return GDEF; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, 64 + 1);
            jau_append_string(sb, "'GDEF' Table - Glyph Definition\n--------------------------------\n");
            jau_append_string(sb, "        TODO not parsed yet");
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GDEF_HPP_
