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

#ifndef JAU_FONT_TYPECAST_MISC_FIXED_HPP_
#define JAU_FONT_TYPECAST_MISC_FIXED_HPP_

#include <cstdint>

/**
 * Functions for working with signed 16.16 fixed values.
 */
namespace jau::font::typecast2::fixed {

    /// Converts a 32-bit signed fixed-point number (16.16) to float.
    constexpr float floatValue(const int32_t fixed) noexcept {
        return static_cast<float>(fixed >> 16) +
               static_cast<float>(fixed & 0xffff) / 65536.0f; // 0x10000
    }

    /// Converts a 32-bit signed fixed-point number (16.16) to float, rounded.
    constexpr float roundedFloatValue(const int32_t fixed, const int32_t decimalPlaces) noexcept {
        const float factor = 10.0f * float(decimalPlaces);
        return static_cast<float>(static_cast<int32_t>(floatValue(fixed) * factor)) / factor;
    }

    /// Converts a 32-bit unsigned fixed-point number (16.16) to float.
    constexpr float floatValue(const uint32_t fixed) noexcept {
        return static_cast<float>(fixed >> 16) +
               static_cast<float>(fixed & 0xffffu) / 65536.0f;  // 0x10000
    }

    /// Converts a 32-bit unsigned fixed-point number (16.16) to float, rounded.
    constexpr float roundedFloatValue(const uint32_t fixed, const int32_t decimalPlaces) noexcept {
        const float factor = 10.0f * float(decimalPlaces);
        return static_cast<float>(static_cast<int32_t>(floatValue(fixed) * factor)) / factor;
    }
}  // namespace jau::font::typecast2::fixed

#endif // JAU_FONT_TYPECAST_MISC_FIXED_HPP_
