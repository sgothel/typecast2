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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_PROGRAM_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_PROGRAM_HPP_

#include <cstdint>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/io/byte_stream.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * TrueType Control Value (CV) Bytecode Program of a Glyph.
     */
    class Program {
      private:
        bool m_valid = false;
      protected:
        std::vector<uint8_t> m_instructions;

      public:
        Program() noexcept = default;

        Program(const Program &) = default;
        Program &operator=(const Program &) = default;
        Program(Program &&) noexcept = default;
        Program &operator=(Program &&) noexcept = default;

        /**
         * uint16 instructionLength Total number of bytes for instructions. If
         * instructionLength is zero, no instructions are present for this glyph,
         * and this field is followed directly by the flags field.
         */
        constexpr uint16_t instructionLength() const noexcept { return static_cast<uint16_t>(m_instructions.size()); }

        /**
         * uint8 instructions[instructionLength()] Array of instruction
         * byte code for the glyph.
         */
        constexpr const std::vector<uint8_t> &instructions() const noexcept { return m_instructions; }

        /**
         * Reads the instructions array.
         *
         * @param di byte-stream, must be in big-endian mode
         * @param count total instruction count
         * @return true if successful, otherwise false
         * @see instructions()
         */
        bool readInstructions(jau::io::ByteStream &di, const uint16_t count) noexcept {
            if (!resize_noexcept(count, m_instructions)) {
                invalidateProgram();
                return false;
            }
            if (count != di.read(m_instructions.data(), count)) {
                invalidateProgram();
                return false;
            }
            m_valid = true;
            return true;
        }
        void invalidateProgram() noexcept {
            m_valid = false;
            m_instructions.clear();
        }
        bool isValidProgram() const noexcept { return m_valid; }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_PROGRAM_HPP_
