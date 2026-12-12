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

#ifndef JAU_FONT_TYPECAST_CFF_TOPDICTIDX_HPP_
#define JAU_FONT_TYPECAST_CFF_TOPDICTIDX_HPP_

#include <cstdint>
#include <string>

#include <jau/font/typecast2/cff/dict.hpp>
#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::cff {

    /**
     * CFF Top DICT Index
     *
     * The top DICT index stores the top-level dictionaries of a CFF font,
     * one per font program. Format 0 CFF fonts have exactly one,
     * CID-keyed CFF fonts (CFF/OTF) have one per FDSelect entry.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see Dict
     * @see Index
     */
    class TopDictIndex final : public Index {
      public:
        TopDictIndex() noexcept = default;

        TopDictIndex(const TopDictIndex &) = default;
        TopDictIndex &operator=(const TopDictIndex &) = default;
        TopDictIndex(TopDictIndex &&) noexcept = default;
        TopDictIndex &operator=(TopDictIndex &&) noexcept = default;

        /**
         * Creates a TopDictIndex from binary encoding.
         *
         * @param di byte-stream, must be in big-endian mode
         */
        TopDictIndex(jau::io::ByteStream &di) noexcept : Index(di) { }

        jau::type_info classType() const noexcept override { return jau::make_ctti<TopDictIndex>(); }

        /**
         * Returns the top DICT at the given index.
         *
         * @param index DICT index, `0` to `count()-1`
         * @return the decoded Dict, an invalid instance if the index is out of range
         *         or the DICT data is truncated
         */
        Dict topDict(const uint16_t index) const noexcept {
            Dict dict;
            if (index >= count()) {
                return dict;
            }
            const uint32_t off = offset(index);
            const uint32_t next = offset(index + 1);
            if (misc::npos == off || misc::npos == next || next <= off) {
                return dict;
            }
            dict = Dict(data(), off - 1, next - off - 1);
            return dict;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            const uint32_t cnt = count();
            for (uint32_t i = 0; i < cnt; ++i) {
                jau_append_string(sb, "%s\n", topDict(i).toString());
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const TopDictIndex &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_TOPDICTIDX_HPP_
