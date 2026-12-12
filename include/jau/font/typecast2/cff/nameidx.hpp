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

#ifndef JAU_FONT_TYPECAST_CFF_NAMEIDX_HPP_
#define JAU_FONT_TYPECAST_CFF_NAMEIDX_HPP_

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::cff {

    /**
     * CFF Name Index
     *
     * The name index stores the names of the CFF objects, e.g. "CharStrings" or "Private".
     * The name index is optional, a CFF font may omit it.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see Index
     */
    class NameIndex final : public Index {
      public:
        NameIndex() noexcept = default;

        NameIndex(const NameIndex &) = default;
        NameIndex &operator=(const NameIndex &) = default;
        NameIndex(NameIndex &&) noexcept = default;
        NameIndex &operator=(NameIndex &&) noexcept = default;

        /**
         * Creates a NameIndex from binary encoding.
         *
         * @param di byte-stream, must be in big-endian mode
         */
        NameIndex(jau::io::ByteStream &di) noexcept : Index(di) { }

        jau::type_info classType() const noexcept override { return jau::make_ctti<NameIndex>(); }

        /**
         * Returns the name of the object at the given index, e.g. "CharStrings" or "Private".
         *
         * @param index object index, `0` to `count()-1`
         * @return the name, `"DELETED NAME"` if the name has been deleted,
         *         or an empty string if the index is out of range or the data is truncated
         */
        std::string name(const uint16_t index) const noexcept {
            if (index >= count()) {
                return "";
            }
            const uint32_t off = offset(index) - 1;
            const uint32_t len = offset(uint16_t(index + 1)) - off - 2;
            const std::vector<uint8_t> &dataBuf = data();
            // Ensure the name hasn't been deleted
            if (off >= dataBuf.size() || len > dataBuf.size() - off || 0 == dataBuf[off]) {
                return 0 == dataBuf.size() ? "" : "DELETED NAME";
            }
            std::string sb;
            jau::reserve_string(sb, len + 1);
            jau::append_string(sb, std::string_view(reinterpret_cast<const char *>(dataBuf.data()) + off, len));
            return sb;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            const uint16_t cnt = count();
            for (uint16_t i = 0; i < cnt; ++i) {
                jau_append_string(sb, "%s\n", name(i));
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const NameIndex &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_NAMEIDX_HPP_
