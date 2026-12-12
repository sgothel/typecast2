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

#ifndef JAU_FONT_TYPECAST_CFF_T2MNEUMONIC_HPP_
#define JAU_FONT_TYPECAST_CFF_T2MNEUMONIC_HPP_

#include <cstdint>

namespace jau::font::typecast2::cff {

    /**
     * The Mnemonic representations of the Type 2 charstring instruction set.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5177.Type2.pdf
     */
    class T2Mnemonic final {
      public:
        T2Mnemonic() = delete;
        T2Mnemonic(const T2Mnemonic &) = delete;
        T2Mnemonic &operator=(const T2Mnemonic &) = delete;
        T2Mnemonic(T2Mnemonic &&) = delete;
        T2Mnemonic &operator=(T2Mnemonic &&) = delete;

        //
        // One byte operators
        //
        static constexpr uint8_t HSTEM = 0x01;
        static constexpr uint8_t VSTEM = 0x03;
        static constexpr uint8_t VMOVETO = 0x04;
        static constexpr uint8_t RLINETO = 0x05;
        static constexpr uint8_t HLINETO = 0x06;
        static constexpr uint8_t VLINETO = 0x07;
        static constexpr uint8_t RRCURVETO = 0x08;
        static constexpr uint8_t CALLSUBR = 0x0a;
        static constexpr uint8_t RETURN = 0x0b;
        static constexpr uint8_t ESCAPE = 0x0c;
        static constexpr uint8_t ENDCHAR = 0x0e;
        static constexpr uint8_t HSTEMHM = 0x12;
        static constexpr uint8_t HINTMASK = 0x13;
        static constexpr uint8_t CNTRMASK = 0x14;
        static constexpr uint8_t RMOVETO = 0x15;
        static constexpr uint8_t HMOVETO = 0x16;
        static constexpr uint8_t VSTEMHM = 0x17;
        static constexpr uint8_t RCURVELINE = 0x18;
        static constexpr uint8_t RLINECURVE = 0x19;
        static constexpr uint8_t VVCURVETO = 0x1a;
        static constexpr uint8_t HHCURVETO = 0x1b;
        static constexpr uint8_t CALLGSUBR = 0x1d;
        static constexpr uint8_t VHCURVETO = 0x1e;
        static constexpr uint8_t HVCURVETO = 0x1f;

        //
        // Two byte operators
        //
        static constexpr uint8_t DOTSECTION = 0x00;
        static constexpr uint8_t AND = 0x03;
        static constexpr uint8_t OR = 0x04;
        static constexpr uint8_t NOT = 0x05;
        static constexpr uint8_t ABS = 0x09;
        static constexpr uint8_t ADD = 0x0a;
        static constexpr uint8_t SUB = 0x0b;
        static constexpr uint8_t DIV = 0x0c;
        static constexpr uint8_t NEG = 0x0e;
        static constexpr uint8_t EQ = 0x0f;
        static constexpr uint8_t DROP = 0x12;
        static constexpr uint8_t PUT = 0x14;
        static constexpr uint8_t GET = 0x15;
        static constexpr uint8_t IFELSE = 0x16;
        static constexpr uint8_t RANDOM = 0x17;
        static constexpr uint8_t MUL = 0x18;
        static constexpr uint8_t SQRT = 0x1a;
        static constexpr uint8_t DUP = 0x1b;
        static constexpr uint8_t EXCH = 0x1c;
        static constexpr uint8_t INDEX = 0x1d;
        static constexpr uint8_t ROLL = 0x1e;
        static constexpr uint8_t HFLEX = 0x22;
        static constexpr uint8_t FLEX = 0x23;
        static constexpr uint8_t HFLEX1 = 0x24;
        static constexpr uint8_t FLEX1 = 0x25;
    };

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_T2MNEUMONIC_HPP_
