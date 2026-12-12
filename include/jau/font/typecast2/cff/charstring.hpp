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

#ifndef JAU_FONT_TYPECAST_CFF_CHARSTRING_HPP_
#define JAU_FONT_TYPECAST_CFF_CHARSTRING_HPP_

#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <jau/string_util.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/validity.hpp>

namespace jau::font::typecast2::cff {

    class CffFont;

    /**
     * CFF Charstring
     *
     * Abstract base class of a single CFF charstring, i.e. the glyph outline
     * description within a font's CharStrings INDEX.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see CharstringType2
     */
    class Charstring : public Validity<Charstring> {
      public:
        Charstring() noexcept = default;
        Charstring(const Charstring &) = default;
        Charstring &operator=(const Charstring &) = default;
        Charstring(Charstring &&) noexcept = default;
        Charstring &operator=(Charstring &&) noexcept = default;

        /// Returns the font index the charstring belongs to
        virtual int32_t index() const noexcept = 0;

        /// Returns the glyph name of the charstring
        virtual std::string_view name() const noexcept = 0;
    };

    inline std::ostream &operator<<(std::ostream &out, const Charstring &v) {
        out << v.toString();
        return out;
    }

    /**
     * CFF Type 2 Charstring
     *
     * A single Type 2 charstring of a CFF font, referencing the shared
     * CharStrings INDEX data of its font.
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     * @see Charstring
     * @see CffFont
     */
    class CharstringType2 final : public Charstring {
      private:
        static constexpr size_t numberOfOneByteOperatorStrings = 32u;
        static std::array<std::string_view, numberOfOneByteOperatorStrings> oneByteOperators;

        static constexpr size_t numberOfTwoByteOperatorStrings = 39u;
        static std::array<std::string_view, numberOfTwoByteOperatorStrings> twoByteOperators;

        const CffFont *m_font = nullptr;
        int32_t m_index;
        std::string_view m_name;
        const std::vector<uint8_t> *m_data = nullptr;
        int32_t m_offset;
        int32_t m_length;

        void rebind(const CffFont *newFont) noexcept;
        friend CffFont; // allow rebind

      public:
        CharstringType2() noexcept = default;

        CharstringType2(const CharstringType2 &) = default;
        CharstringType2 &operator=(const CharstringType2 &) = default;
        CharstringType2(CharstringType2 &&) noexcept = default;
        CharstringType2 &operator=(CharstringType2 &&) noexcept = default;

        /** Creates a new instance of CharstringType2
         *
         * @param font the CFF font, not owned, must outlive this instance
         * @param index the font index the charstring belongs to
         * @param name the glyph name, valid as long as the underlying StringIndex is valid
         * @param data the shared CharStrings INDEX data, not owned, must outlive this instance
         * @param offset the offset of the charstring within the data
         * @param length the length of the charstring within the data
         */
        CharstringType2(CffFont *const font,
                        const int32_t index,
                        const std::string_view name,
                        const std::vector<uint8_t> &data,
                        const int32_t offset,
                        const int32_t length) noexcept
        : m_font(font), m_index(index), m_name(name), m_data(&data), m_offset(offset), m_length(length) {
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_font = nullptr;
            m_data = nullptr;
        }

      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CharstringType2>(); }

        /// Returns the CFF font this charstring belongs to
        constexpr const CffFont *font() const noexcept { return m_font; }

        int32_t index() const noexcept override { return m_index; }

        std::string_view name() const noexcept override { return m_name; }

        /**
         * Disassembles the operand/operator sequence starting at index `ip`,
         * appends the mnemonic representation to `sb` and returns the next index.
         */
        int32_t disassemble(int32_t ip, std::string &sb) const noexcept {
            while (isOperandAtIndex(ip)) {
                const std::variant<int32_t, float> operand = operandAtIndex(ip);
                if (const int32_t *i = std::get_if<int32_t>(&operand)) {
                    jau_append_string(sb, "%d ", *i);
                } else if (const float *f = std::get_if<float>(&operand)) {
                    jau_append_string(sb, "%g ", *f);
                }
                ip = nextOperandIndex(ip);
            }
            int32_t operatorValue = byteAtIndex(ip++);
            std::string_view mnemonic;
            if (12 == operatorValue) {
                operatorValue = byteAtIndex(ip++);

                // Check we're not exceeding the upper limit of our mnemonics
                if (operatorValue > 38) {
                    operatorValue = 38;
                }
                mnemonic = twoByteOperators[size_t(operatorValue)];
            } else {
                // Out-of-range operator indicates malformed charstring data, Java would throw
                mnemonic = operatorValue < int32_t(oneByteOperators.size()) // NOLINT(modernize-use-integer-sign-comparison)
                           ? oneByteOperators[size_t(operatorValue)]
                           : std::string_view{};
            }
            jau_append_string(sb, "%s", mnemonic);
            return ip;
        }

      public:
        /// Returns the offset of the charstring within the CharStrings INDEX data
        constexpr int32_t firstIndex() const noexcept { return m_offset; }

        /**
         * Returns true if the byte at index `ip` starts an operand.
         */
        bool isOperandAtIndex(const int32_t ip) const noexcept {
            const uint8_t b0 = byteAtIndex(ip);
            return (32 <= b0 /* && b0 <= 255 */) || 28 == b0;
        }

        /**
         * Returns the operand value at index `ip` as integer or real number.
         *
         * Returns integer `0` if the index is out of bounds; the Java original
         * returns `null` there, which is unreachable when guarded by `isOperandAtIndex`.
         */
        std::variant<int32_t, float> operandAtIndex(const int32_t ip) const noexcept {
            if (ip < 0 || size_t(ip) >= m_data->size()) {
                return int32_t{ 0 };
            }
            const auto byteAt = [this](const size_t i) noexcept -> uint8_t {
                return i < m_data->size() ? (*m_data)[i] : 0u;
            };
            const uint8_t b0 = byteAt(size_t(ip));
            if (32 <= b0 && b0 <= 246) {
                // 1 byte integer
                return int32_t(b0) - 139;
            } else if (247 <= b0 && b0 <= 250) {
                // 2 byte integer
                const uint8_t b1 = byteAt(size_t(ip) + 1u);
                return (b0 - 247) * 256 + b1 + 108;
            } else if (251 <= b0 && b0 <= 254) {
                // 2 byte integer
                const uint8_t b1 = byteAt(size_t(ip) + 1u);
                return -(b0 - 251) * 256 - b1 - 108;
            } else if (28 == b0) {
                // 3 byte integer
                const int8_t b1 = int8_t(byteAt(size_t(ip) + 1u));
                const uint8_t b2 = byteAt(size_t(ip) + 2u);
                return (int32_t(b1) << 8) | b2;
            } else if (255 == b0) {
                // 16-bit signed integer with 16 bits of fraction
                const int8_t b1 = int8_t(byteAt(size_t(ip) + 1u));
                const uint8_t b2 = byteAt(size_t(ip) + 2u);
                const uint8_t b3 = byteAt(size_t(ip) + 3u);
                const uint8_t b4 = byteAt(size_t(ip) + 4u);
                return static_cast<float>(static_cast<double>((int32_t(b1) << 8) | b2) +
                                          static_cast<double>((int32_t(b3) << 8) | b4) / 65536.0);
            } else {
                // Unreachable for an operand index, Java returns null
                return int32_t{ 0 };
            }
        }

        /**
         * Returns the index of the next byte after the operand at index `ip`,
         * or `ip` itself if there is no operand at `ip`.
         */
        int32_t nextOperandIndex(const int32_t ip) const noexcept {
            if (ip < 0 || size_t(ip) >= m_data->size()) {
                return ip;
            }
            const uint8_t b0 = (*m_data)[size_t(ip)];
            if (32 <= b0 && b0 <= 246) {
                // 1 byte integer
                return ip + 1;
            } else if (247 <= b0 && b0 <= 250) {
                // 2 byte integer
                return ip + 2;
            } else if (251 <= b0 && b0 <= 254) {
                // 2 byte integer
                return ip + 2;
            } else if (28 == b0) {
                // 3 byte integer
                return ip + 3;
            } else if (255 == b0) {
                return ip + 5;
            } else {
                return ip;
            }
        }

        /// Returns the byte at index `ip`, or `0` if the index is out of bounds
        constexpr uint8_t byteAtIndex(const int32_t ip) const noexcept {
            return ip >= 0 && size_t(ip) < m_data->size() ? (*m_data)[size_t(ip)] : 0u;
        }

        /// Returns true if there are more bytes to decode at index `ip`
        constexpr bool moreBytes(const int32_t ip) const noexcept { return ip < m_offset + m_length; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            int32_t ip = firstIndex();
            while (moreBytes(ip)) {
                // jau_append_string(sb, "%d: ", ip);
                // jau_append_string(sb, ": ");
                ip = disassemble(ip, sb);
                jau::append_string(sb, "\n");
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_CHARSTRING_HPP_
