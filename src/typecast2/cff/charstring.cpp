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

#include <array>
#include <string_view>

#include <jau/font/typecast2/cff/charstring.hpp>

namespace jau::font::typecast2::cff {

std::array<std::string_view, CharstringType2::numberOfOneByteOperatorStrings> CharstringType2::oneByteOperators = {
    "-Reserved-",
    "hstem",
    "-Reserved-",
    "vstem",
    "vmoveto",
    "rlineto",
    "hlineto",
    "vlineto",
    "rrcurveto",
    "-Reserved-",
    "callsubr",
    "return",
    "escape",
    "-Reserved-",
    "endchar",
    "-Reserved-",
    "-Reserved-",
    "-Reserved-",
    "hstemhm",
    "hintmask",
    "cntrmask",
    "rmoveto",
    "hmoveto",
    "vstemhm",
    "rcurveline",
    "rlinecurve",
    "vvcurveto",
    "hhcurveto",
    "shortint",
    "callgsubr",
    "vhcurveto",
    "hvcurveto"
};

std::array<std::string_view, CharstringType2::numberOfTwoByteOperatorStrings> CharstringType2::twoByteOperators = {
    "-Reserved- (dotsection)",
    "-Reserved-",
    "-Reserved-",
    "and",
    "or",
    "not",
    "-Reserved-",
    "-Reserved-",
    "-Reserved-",
    "abs",
    "add",
    "sub",
    "div",
    "-Reserved-",
    "neg",
    "eq",
    "-Reserved-",
    "-Reserved-",
    "drop",
    "-Reserved-",
    "put",
    "get",
    "ifelse",
    "random",
    "mul",
    "-Reserved-",
    "sqrt",
    "dup",
    "exch",
    "index",
    "roll",
    "-Reserved-",
    "-Reserved-",
    "-Reserved-",
    "hflex",
    "flex",
    "hflex1",
    "flex1",
    "-Reserved-"
};

}  // namespace jau::font::typecast2::cff
