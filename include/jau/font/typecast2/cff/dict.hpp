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

#ifndef JAU_FONT_TYPECAST_CFF_DICT_HPP_
#define JAU_FONT_TYPECAST_CFF_DICT_HPP_

#include <cstdint>
#include <cstdlib>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::cff {

    /**
     * Single CFF dictionary operand value.
     *
     * A CFF dictionary is a sequence of operands followed by an operator.
     * An operator having exactly one operand stores that operand itself,
     * an operator having zero or more than one operand stores an array of operands.
     *
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see Dict
     */
    class DictValue final {
      public:
        enum class Type : uint8_t {
            none = 0,  ///< no value, e.g. no or undecodable operand
            integer,   ///< 32bit signed integer
            real,      ///< single precision real number
            array      ///< array of operands
        };

      private:
        Type m_type = Type::none;
        int32_t m_integer = 0;
        float m_real = 0.0f;
        std::vector<DictValue> m_array;

      public:
        DictValue() noexcept = default;

        DictValue(const DictValue &) = default;
        DictValue &operator=(const DictValue &) = default;
        DictValue(DictValue &&) noexcept = default;
        DictValue &operator=(DictValue &&) noexcept = default;

        static DictValue integer(const int32_t value) noexcept {
            DictValue v;
            v.m_type = Type::integer;
            v.m_integer = value;
            return v;
        }
        static DictValue real(const float value) noexcept {
            DictValue v;
            v.m_type = Type::real;
            v.m_real = value;
            return v;
        }
        static DictValue array(std::vector<DictValue> &&value) noexcept {
            DictValue v;
            v.m_type = Type::array;
            v.m_array = std::move(value);
            return v;
        }

        constexpr Type type() const noexcept { return m_type; }
        constexpr bool isNone() const noexcept { return Type::none == m_type; }
        constexpr bool isInteger() const noexcept { return Type::integer == m_type; }
        constexpr bool isReal() const noexcept { return Type::real == m_type; }
        constexpr bool isArray() const noexcept { return Type::array == m_type; }

        /// Returns the integer value, `0` if not being of type `Type::integer`.
        constexpr int32_t integer() const noexcept { return Type::integer == m_type ? m_integer : 0; }
        /// Returns the real value, `0.0f` if not being of type `Type::real`.
        constexpr float real() const noexcept { return Type::real == m_type ? m_real : 0.0f; }
        /// Returns the operand array, empty for any other type.
        constexpr const std::vector<DictValue> &array() const noexcept { return m_array; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            switch (m_type) {
                case Type::integer:
                    jau_append_string(sb, "%d", m_integer);
                    break;
                case Type::real:
                    jau_append_string(sb, "%g", m_real);
                    break;
                case Type::array:
                    jau::append_string(sb, "[");
                    for (size_t i = 0; i < m_array.size(); ++i) {
                        if (i > 0) {
                            jau::append_string(sb, ", ");
                        }
                        jau_append_string(sb, "%s", m_array[i].toString());
                    }
                    jau::append_string(sb, "]");
                    break;
                case Type::none:
                default:
                    jau::append_string(sb, "none");
                    break;
            }
            return sb;
        }
    };

    /**
     * CFF Dictionary
     *
     * Decodes the CFF dictionary of a CFF font, mapping the CFF operator codes
     * to their decoded operands.
     *
     * In contrast to the Java original, the raw dictionary data is not retained,
     * it is only consumed during construction.
     *
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see Index
     */
    class Dict final : public Validity<Dict> {
      public:
        /**
         * Single key/value entry of a CFF dictionary, associating a CFF operator code
         * with its decoded operand(s).
         * @see Dict
         */
        class Entry final {
          private:
            uint32_t m_key = 0;
            DictValue m_value;
            friend class Dict;

          public:
            Entry() noexcept = default;

            Entry(const Entry &) = default;
            Entry &operator=(const Entry &) = default;
            Entry(Entry &&) noexcept = default;
            Entry &operator=(Entry &&) noexcept = default;

            Entry(const uint32_t key, DictValue &&value) noexcept
            : m_key(key), m_value(std::move(value)) { }

            /// Returns the CFF operator code, see `m_key`.
            constexpr uint32_t key() const noexcept { return m_key; }
            /// Returns the decoded operand(s), see `m_value`.
            constexpr const DictValue &value() const noexcept { return m_value; }

            std::string toString() const noexcept {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                if ((m_key & 0xc00u) == 0xc00u) {
                    jau_append_string(sb, "12 %u: %s\n", m_key & 0xffu, m_value.toString());
                } else {
                    jau_append_string(sb, "%u: %s\n", m_key, m_value.toString());
                }
                return sb;
            }
        };

      private:
        static constexpr std::string_view RealDigits = "0123456789";

        size_t m_index = 0;
        std::vector<Entry> m_entries;

      public:
        Dict() noexcept = default;

        Dict(const Dict &) = default;
        Dict &operator=(const Dict &) = default;
        Dict(Dict &&) noexcept = default;
        Dict &operator=(Dict &&) noexcept = default;

        /**
         * Creates a Dict from the given CFF dictionary data.
         *
         * @param data the CFF data buffer, eg `Index::data()`
         * @param offset start offset of the dictionary within `data`
         * @param length length of the dictionary in bytes
         */
        Dict(const std::vector<uint8_t> &data, const size_t offset, const size_t length) noexcept {
            if (offset > data.size() || length > data.size() - offset) {
                invalidate();
                return;
            }
            if (!parse(data.data(), length)) {
                invalidate();
                return;
            }
            setValid();
        }

        /**
         * Creates a Dict from binary encoding.
         *
         * @param di byte-stream
         * @param length length of the dictionary in bytes
         */
        Dict(jau::io::ByteStream &di, const size_t length) noexcept {
            if (di.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            std::vector<uint8_t> data;
            if (length > 0u) {
                if (!resize_noexcept(length, data)) {
                    invalidate();
                    return;
                }
                if (length != di.read(data.data(), length)) {
                    invalidate();
                    return;
                }
            }
            if (!parse(data.data(), length)) {
                invalidate();
                return;
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_index = 0;
            m_entries.clear();
        }

      public:
        /// Number of decoded key/value entries.
        constexpr size_t numberOfEntries() const noexcept { return m_entries.size(); }
        constexpr const std::vector<Entry> &entries() const noexcept { return m_entries; }
        const Entry &entry(const size_t i) const noexcept {
            static const Entry emptyEntry{};
            return i < m_entries.size() ? m_entries[i] : emptyEntry;
        }
        /**
         * Returns the operand(s) of the given CFF operator code,
         * a `Type::none` value if the operator code is not part of this dictionary.
         */
        const DictValue &value(const uint32_t key) const noexcept {
            static const DictValue emptyValue{};
            for (const auto & e : m_entries) {
                if (e.key() == key) {
                    return e.value();
                }
            }
            return emptyValue;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            for (const auto & e : m_entries) {
                jau::append_string(sb, e.toString());
            }
            return sb;
        }

      private:
        /**
         * Adds an entry, replacing the value of an already present operator code
         * at its current position, similar to a Java Map's put operation.
         */
        bool putEntry(const uint32_t key, DictValue &&value) noexcept {
            for (auto & e : m_entries) {
                if (e.key() == key) {
                    e.m_value = std::move(value);
                    return true;
                }
            }
            if (m_entries.size() == m_entries.capacity()) {
                if (!reserve_noexcept(m_entries.size() + 8, m_entries)) {
                    return false;
                }
            }
            m_entries.emplace_back(key, std::move(value));
            return true;
        }

        /**
         * Decodes all key/value entries of the given dictionary data.
         *
         * @return true on success, false if the data is truncated or allocation failed
         */
        bool parse(const uint8_t *data, const size_t length) noexcept {
            m_entries.clear();
            m_index = 0;
            while (m_index < length) {
                if (!addKeyAndValueEntry(data, length)) {
                    return false;
                }
            }
            return true;
        }

        bool addKeyAndValueEntry(const uint8_t *data, const size_t length) noexcept {
            std::vector<DictValue> operands;
            while (isOperandAtIndex(data, length)) {
                DictValue operand;
                if (!nextOperand(data, length, operand)) {
                    return false;
                }
                if (operands.size() == operands.capacity()) {
                    if (!reserve_noexcept(operands.size() + 8, operands)) {
                        return false;
                    }
                }
                operands.push_back(std::move(operand));
            }
            if (m_index >= length) {
                return false;
            }
            uint32_t op = data[m_index++];
            if (12u == op) {
                if (m_index >= length) {
                    return false;
                }
                op <<= 8u;
                op |= data[m_index++];
            }
            if (1 == operands.size()) {
                return putEntry(op, std::move(operands[0]));
            }
            return putEntry(op, DictValue::array(std::move(operands)));
        }

        bool isOperandAtIndex(const uint8_t *data, const size_t length) const noexcept {
            return m_index < length && isOperand(data[m_index]);
        }

        /// Whether the given byte denotes the start of an operand.
        static constexpr bool isOperand(const uint8_t b0) noexcept {
            return (32u <= b0 && b0 <= 254u) || 28u == b0 || 29u == b0 || 30u == b0;
        }

        //        private boolean isOperatorAtIndex() {
        //            int b0 = _data[_index];
        //            return 0 <= b0 && b0 <= 21;
        //        }
        static constexpr bool isOperator(const uint8_t b0) noexcept {
            return /* 0u <= b0 && */ b0 <= 21u;
        }

        /**
         * Decodes the next operand at the current index and advances it accordingly.
         *
         * @param data the CFF dictionary data
         * @param length length of the CFF dictionary data
         * @param value sink for the decoded operand, `Type::none` if there is no operand
         * @return true on success, false if the data is truncated
         */
        bool nextOperand(const uint8_t *data, const size_t length, DictValue &value) noexcept {
            const uint8_t b0 = data[m_index];
            if (32u <= b0 && b0 <= 246u) {
                // 1 byte integer
                ++m_index;
                value = DictValue::integer(int32_t(b0) - 139);
            } else if (247u <= b0 && b0 <= 250u) {
                // 2 byte integer
                if (m_index + 1 >= length) {
                    return false;
                }
                const uint8_t b1 = data[m_index + 1];
                m_index += 2;
                value = DictValue::integer((int32_t(b0) - 247) * 256 + int32_t(b1) + 108);
            } else if (251u <= b0 && b0 <= 254u) {
                // 2 byte integer
                if (m_index + 1 >= length) {
                    return false;
                }
                const uint8_t b1 = data[m_index + 1];
                m_index += 2;
                value = DictValue::integer(-((int32_t(b0) - 251) * 256) - int32_t(b1) - 108);
            } else if (28u == b0) {
                // 3 byte integer
                if (m_index + 2 >= length) {
                    return false;
                }
                const uint8_t b1 = data[m_index + 1];
                const uint8_t b2 = data[m_index + 2];
                m_index += 3;
                value = DictValue::integer((int32_t(b1) << 8) | int32_t(b2));
            } else if (29u == b0) {
                // 5 byte integer
                if (m_index + 4 >= length) {
                    return false;
                }
                const uint8_t b1 = data[m_index + 1];
                const uint8_t b2 = data[m_index + 2];
                const uint8_t b3 = data[m_index + 3];
                const uint8_t b4 = data[m_index + 4];
                m_index += 5;
                value = DictValue::integer(int32_t((uint32_t(b1) << 24) |
                                                   (uint32_t(b2) << 16) |
                                                   (uint32_t(b3) << 8) |
                                                   uint32_t(b4)));
            } else if (30u == b0) {
                // Real number
                std::string fString;
                jau::reserve_string(fString, 32 + 1);
                uint8_t nibble1 = 0;
                uint8_t nibble2 = 0;
                ++m_index;
                while ((0xfu != nibble1) && (0xfu != nibble2)) {
                    if (m_index >= length) {
                        return false;
                    }
                    const uint8_t b = data[m_index];
                    nibble1 = b >> 4;
                    nibble2 = b & 0xfu;
                    ++m_index;
                    jau::append_string(fString, decodeRealNibble(nibble1));
                    jau::append_string(fString, decodeRealNibble(nibble2));
                }
                value = DictValue::real(std::strtof(fString.c_str(), nullptr));
            } else {
                // no operand, eg Java's null
            }
            return true;
        }

        /**
         * Decodes a single real-number nibble to its string representation,
         * an empty string for nibbles `0xd` and `0xf`.
         */
        static constexpr std::string_view decodeRealNibble(const uint8_t nibble) noexcept {
            if (nibble < 0xa) {
                return RealDigits.substr(nibble, 1);
            } else if (0xa == nibble) {
                return ".";
            } else if (0xb == nibble) {
                return "E";
            } else if (0xc == nibble) {
                return "E-";
            } else if (0xe == nibble) {
                return "-";
            }
            return "";
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const Dict &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_DICT_HPP_
