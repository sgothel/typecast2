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

#ifndef JAU_FONT_TYPECAST_CFF_STDSTRINGS_HPP_
#define JAU_FONT_TYPECAST_CFF_STDSTRINGS_HPP_

#include <array>
#include <cstddef>
#include <string_view>

namespace jau::font::typecast2::cff {

    /**
     * CFF Standard Strings
     *
     * Compact Font Format Standard Strings, as per Appendix A of the Adobe
     * CFF specification. These strings are implicitly referenced by the
     * CFF String index, index `0 .. numberOfStandardStrings-1`.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see StringIndex
     */
    class CffStandardStrings final {
      public:
        /// Number of CFF standard strings, as per Appendix A of the Adobe CFF specification.
        static constexpr size_t numberOfStandardStrings = 391u;

        /// The CFF standard strings, indexed `0` to `numberOfStandardStrings-1`.
        static std::array<std::string_view, numberOfStandardStrings> standardStrings;

        /**
         * Returns the i-th CFF standard string,
         * an empty string_view if the index is out of range.
         */
        static std::string_view standardString(const size_t i) noexcept {
            return i < standardStrings.size() ? standardStrings[i] : std::string_view{};
        }

        CffStandardStrings() noexcept = delete;
    };

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_STDSTRINGS_HPP_
