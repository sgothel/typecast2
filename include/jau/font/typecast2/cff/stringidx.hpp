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

#ifndef JAU_FONT_TYPECAST_CFF_STRINGIDX_HPP_
#define JAU_FONT_TYPECAST_CFF_STRINGIDX_HPP_

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/cff/stdstrings.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::cff {

    /**
     * CFF String Index
     *
     * The string index stores the additional strings used by a CFF font,
     * appended to the 391 CFF standard strings, which are implicitly
     * referenced by the string index values `0 .. numberOfStandardStrings-1`.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see CffStandardStrings
     * @see Index
     */
    class StringIndex final : public Index {
      public:
        StringIndex() noexcept = default;

        StringIndex(const StringIndex &) = default;
        StringIndex &operator=(const StringIndex &) = default;
        StringIndex(StringIndex &&) noexcept = default;
        StringIndex &operator=(StringIndex &&) noexcept = default;

        /**
         * Creates a StringIndex from binary encoding.
         *
         * @param di byte-stream, must be in big-endian mode
         */
        StringIndex(jau::io::ByteStream &di) noexcept : Index(di) { }

        jau::type_info classType() const noexcept override { return jau::make_ctti<StringIndex>(); }

        /**
         * Returns the string of the given string index,
         * either one of the CFF standard strings or one of the CFF font's own strings.
         *
         * @param index string index, `0` to `CffStandardStrings::numberOfStandardStrings + count() - 1`
         * @return the string, valid as long as this instance is valid,
         *         or an empty string_view if the index is out of range or the data is truncated
         */
        std::string_view string(const size_t index) const noexcept {
            if (index < CffStandardStrings::numberOfStandardStrings) {
                return CffStandardStrings::standardStrings[index];
            }
            const size_t idx = index - CffStandardStrings::numberOfStandardStrings;
            if (idx >= count()) {
                return std::string_view{};
            }
            const uint32_t off = offset(uint16_t(idx)) - 1;
            const uint32_t len = offset(uint16_t(idx + 1)) - off - 2;
            const std::vector<uint8_t> &dataBuf = data();
            if (off >= dataBuf.size() || len > dataBuf.size() - off) {
                return std::string_view{};
            }
            return std::string_view(reinterpret_cast<const char *>(dataBuf.data()) + off, len);
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            const size_t nonStandardBase = CffStandardStrings::numberOfStandardStrings;
            const uint32_t cnt = count();
            for (uint32_t i = 0; i < cnt; ++i) {
                const size_t idx = nonStandardBase + i;
                jau_append_string(sb, "%u: %s\n", uint32_t(idx), string(idx));
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const StringIndex &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_STRINGIDX_HPP_
