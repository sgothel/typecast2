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

#ifndef JAU_FONT_TYPECAST_MISC_TYPETOOLS_HPP_
#define JAU_FONT_TYPECAST_MISC_TYPETOOLS_HPP_

#include <cstdint>
#include <string_view>
#include "jau/byte_util.hpp"

#include <jau/type_concepts.hpp>
#include <jau/cpp_lang_util.hpp>
#include <jau/fraction_type.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::misc {
    using namespace jau::int_literals;

    /// sentinel for index not found
    inline constexpr uint32_t npos = -1;

    /// Seconds between 1904-01-01 00:00:00 UTC (LONGDATETIME epoch) and Unix Epoch 1970-01-01 00:00:00 UTC, i.e. 24107 days
    inline constexpr int64_t SEC_1904_TO_UNIX = 2082844800_i64;

    /// Converts a LONGDATETIME value, seconds since 1904-01-01, to jau::fraction_timespec.
    constexpr jau::fraction_timespec longDateTimeToFracTimespec(const int64_t longDateTime) noexcept {
        return jau::fraction_timespec(longDateTime - SEC_1904_TO_UNIX, 0);
    }
    /// Converts a LONGDATETIME value, seconds since 1904-01-01, to its ISO 8601 string representation.
    inline std::string longDateTimeToISO8601String(const int64_t longDateTime) noexcept {
        return longDateTimeToFracTimespec(longDateTime).toISO8601String();
    }

    constexpr uint16_t bitMask16(int n) noexcept {
        return 1_u16 << n;
    }
    constexpr uint32_t bitMask32(int n) noexcept {
        return 1_u32 << n;
    }
    /// Checks whether the bit with the given number is set.
    constexpr bool bit(uint16_t bitSet, int n) noexcept {
        return (bitSet & bitMask16(n)) > 0;
    }
    /// Checks whether the bit with the given number is set.
    constexpr bool bit(uint32_t bitSet, uint8_t n) noexcept {
        return (bitSet & bitMask32(n)) > 0;
    }
    /// Whether all bits in the given mask are set in the given bit set.
    constexpr bool isSet(uint16_t bitSet, uint16_t mask) noexcept {
        return (bitSet & mask) == mask;
    }
    /// Whether all bits in the given mask are set in the given bit set.
    constexpr bool isSet(uint32_t bitSet, uint32_t mask) noexcept {
        return (bitSet & mask) == mask;
    }
    /**
     * Sets or clears the the bit with the given index in the given bit set
     * depending on the given boolean value.
     */
    constexpr uint16_t bit(uint16_t bitSet, int n, bool value) noexcept {
        if (value) {
            return bitSet | bitMask16(n);
        } else {
            return bitSet & bitMask16(n);
        }
    }
    /**
     * Sets or clears the the bit with the given index in the given bit set
     * depending on the given boolean value.
     */
    constexpr uint32_t bit(uint32_t bitSet, int n, bool value) noexcept {
        if (value) {
            return bitSet | bitMask32(n);
        } else {
            return bitSet & bitMask32(n);
        }
    }

    /// Converts a 4-character tag to its `uint32` big-endian representation.
    constexpr uint32_t fromStringTag(std::string_view tag) noexcept {
        uint32_t u32 = (static_cast<uint32_t>(static_cast<uint8_t>(tag[0])) << 24) |
                       (static_cast<uint32_t>(static_cast<uint8_t>(tag[1])) << 16) |
                       (static_cast<uint32_t>(static_cast<uint8_t>(tag[2])) << 8) |
                       (static_cast<uint32_t>(static_cast<uint8_t>(tag[3])));
        return cpu_to_be(u32);
    }
    /// Converts a `uint32_t` big-endian tag to its 4-character tag, e.g. TableDirectory::tagAsString().
    constexpr std::string toStringTag(uint32_t tag) noexcept {
        const uint32_t u32 = be_to_cpu(tag);
        std::string sb;
        jau::reserve_string(sb, 4 + 1);
        jau_append_string(sb, "%c%c%c%c",
                          char((u32 >> 24) & 0xffu),
                          char((u32 >> 16) & 0xffu),
                          char((u32 >> 8) & 0xffu),
                          char( u32 & 0xffu));
        return sb;
    }

    template<typename Value_type>
    class BackRef {
      public:
        typedef Value_type                                  value_type;
        typedef value_type*                                 pointer;
        typedef const value_type*                           const_pointer;
        typedef value_type&                                 reference;
        typedef const value_type&                           const_reference;

      private:
        pointer ref = nullptr;

      public:
        constexpr BackRef() noexcept = default;
        BackRef(const BackRef &) noexcept = default;
        BackRef &operator=(const BackRef &) = default;
        BackRef(BackRef &&) noexcept = default;
        BackRef &operator=(BackRef &&) noexcept = default;

        constexpr BackRef(pointer p) noexcept
        : ref(p) {}

        constexpr void update(pointer p) noexcept { ref = p; }

        constexpr const_pointer get() const noexcept { return ref; }
        constexpr pointer get() noexcept { return ref; }

        constexpr const_pointer operator->() const noexcept { return ref; }
        constexpr pointer operator->() noexcept { return ref; }
    };

} // namespace jau::font::typecast2::misc

#endif // JAU_FONT_TYPECAST_MISC_TYPETOOLS_HPP_
