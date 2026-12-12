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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_PREP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_PREP_HPP_

#include <cstdint>
#include <string>

#include <jau/font/typecast2/ot/table/program.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * CVT Program table - 'prep'
     *
     * The 'prep' table contains the table program, i.e. the bytecode instructions
     * to be executed before rasterizing any glyph, typically used to prepare the
     * control value table (CVMs).
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/pgm
     * @see Program
     */
    class PrepTable final : public Program, public Table<PrepTable> {
      public:
        constexpr PrepTable() noexcept = default;

        PrepTable(PrepTable &&) noexcept = default;
        PrepTable &operator=(PrepTable &&) noexcept = default;

        /**
         * Creates a 'prep' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length uint16_t instruction count
         */
        bool read(jau::io::ByteStream &in, const uint32_t length) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!readInstructions(in, length)) {
                invalidate();
                return false;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            invalidateProgram();
        }

      public:
        constexpr uint32_t type() const noexcept final { return PREP; }

        std::string toString() const noexcept final {
            // TODO Disassembler::disassemble(instructions(), 0) is not converted yet, dumping the raw instruction bytes instead
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'prep' Table - CVT Program\n-------------------\n");
            jau_append_string(sb, "instructionLength: %u\n", instructionLength());
            const auto &instr = instructions();
            for (size_t i = 0; i < instr.size(); ++i) {
                jau_append_string(sb, "%02X ", instr[i]);
                if (0 == (i + 1) % 16) {
                    jau_append_string(sb, "\n");
                }
            }
            jau_append_string(sb, "\n");
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_PREP_HPP_
