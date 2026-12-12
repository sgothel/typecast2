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
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_CVT_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_CVT_HPP_

#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Control Value Table
     *
     * The control value table ('cvt ') contains control values used by the
     * font-programming code.
     * @see https://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6cvt.html
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class CvtTable final : public Table<CvtTable> {
      private:
        std::vector<int16_t> m_values;

      public:
        constexpr CvtTable() noexcept = default;

        CvtTable(CvtTable &&) noexcept = default;
        CvtTable &operator=(CvtTable &&) noexcept = default;

        /**
         * Creates a Cvt table.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length the size of the table in bytes
         */
        bool read(jau::io::ByteStream &in, const uint32_t length) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            const uint32_t len = length / 2;
            if (!reserve_noexcept(len, m_values)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < len; ++i) {
                int16_t value;
                if (!in.readS16(value)) {
                    invalidate();
                    return false;
                }
                m_values.push_back(value);
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_values.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return CVT; }

        /// Control value table entries.
        const std::vector<int16_t> &values() const noexcept { return m_values; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'cvt ' Table - Control Value Table\n----------------------------------\n");
            jau_append_string(sb, "Size = %zu bytes, %zu entries\n", m_values.size() * 2, m_values.size());
            jau_append_string(sb, "        Values\n        ------\n");
            const size_t len = m_values.size();
            for (size_t i = 0; i < len; ++i) {
                jau_append_string(sb, "        %zu: %d\n", i, m_values[i]);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_CVT_HPP_
