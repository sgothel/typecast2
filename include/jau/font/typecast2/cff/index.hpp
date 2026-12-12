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

#ifndef JAU_FONT_TYPECAST_CFF_INDEX_HPP_
#define JAU_FONT_TYPECAST_CFF_INDEX_HPP_

#include <vector>
#include <cstdint>
#include <string>
#include <ostream>

#include <jau/byte_util.hpp>
#include <jau/string_util.hpp>
#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::cff {

    /**
     * CFF Index Table
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class Index : public Validity<Index> {
      private:
        uint8_t m_offsetSize;
        uint16_t m_count;
        std::vector<uint32_t> m_offsets;
        std::vector<uint8_t> m_data;

      public:
        Index() noexcept = default;

        Index(const Index &) = default;
        Index &operator=(const Index &) = default;
        Index(Index &&) noexcept = default;
        Index &operator=(Index &&) noexcept = default;

        /**
         * @param di byte-stream, must be in big-endian mode
         */
        Index(jau::io::ByteStream &di) noexcept
        {
            if (di.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            if (!di.readU16(m_count)) {
                invalidate();
                return;
            }
            if (m_count > 0) {
                if (!di.readU8(m_offsetSize) || m_offsetSize == 0 || m_offsetSize > 4) {
                    invalidate();
                    return;
                }
                if (!resize_noexcept(m_count + 1, m_offsets)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i <= m_count; ++i) {
                    uint32_t value = 0;
                    for (size_t j = 0; j < m_offsetSize; ++j) {
                        uint8_t byte;
                        if (!di.readU8(byte)) {
                            invalidate();
                            return;
                        }
                        value = (value << 8u) | byte;
                    }
                    m_offsets[i] = value;
                }
                if (m_offsets[0] != 1u) {  // spec: first offset is 1
                    invalidate();
                    return;
                }
                for (size_t i = 1; i < m_offsets.size(); ++i) {
                    if (m_offsets[i] < m_offsets[i - 1]) {  // spec: monotonically increasing
                        invalidate();
                        return;
                    }
                }
                const uint32_t dataLength = m_offsets.back() - 1;
                if (!resize_noexcept(dataLength, m_data)) {
                    invalidate();
                    return;
                }
                if (dataLength != di.read(m_data.data(), dataLength)) {
                    invalidate();
                    return;
                }
            } // else empty index w/ whole index table of size 2 only
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_offsetSize = 0;
            m_count = 0;
            m_offsets.clear();
            m_data.clear();
        }
      public:
        /// Number of offsets stored minus one, as zero denotes no offsets.
        constexpr uint16_t count() const noexcept { return m_count; }
        constexpr uint8_t offsetSize() const noexcept { return m_offsetSize; }
        /**
         * Returns one-based offset w/ given index or misc::npos if index is out of bounds.
         *
         * There are count + 1 offset stored if count > 0, otherwise none.
         *
         * First CFF offset starts with `1` and is monotonically increasing.
         */
        uint32_t offset(uint16_t index) const noexcept { return isValid() && index < m_offsets.size() ? m_offsets[index] : misc::npos; }
        uint32_t dataLength() const noexcept { return m_count > 0 ? m_offsets.back() - 1 : 0; }
        constexpr const std::vector<std::uint8_t> &data() const noexcept { return m_data; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity+1);
            jau_append_string(sb, "DICT\ncount: %u\noffSize: %u\n", m_count, m_offsetSize);
            for (size_t i = 0; i < m_offsets.size(); ++i) {
                jau_append_string(sb, "offset[%u]: %u\n", i, m_offsets[i]);
            }
            jau::append_string(sb, "data:");
            for (size_t i = 0; i < m_data.size(); ++i) {
                if (i % 8 == 0) {
                    jau::append_string(sb, "\n");
                } else {
                    jau::append_string(sb, " ");
                }
                jau_append_string(sb, "%u", m_data[i]);
            }
            jau::append_string(sb, "\n");
            return sb;
        }
    };

    inline std::ostream & operator << (std::ostream &out, const Index &v) {
        out << v.toString();
        return out;
    }


} // namespace jau::font::typecast2::cff

#endif // JAU_FONT_TYPECAST_CFF_INDEX_HPP_
