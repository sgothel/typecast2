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

#ifndef JAU_FONT_TYPECAST_MISC_FIXED2_HPP_
#define JAU_FONT_TYPECAST_MISC_FIXED2_HPP_

#include <cstdint>

#include <jau/io/byte_stream.hpp>

/**
 * Utilities to convert 2.14 fixed floating point format.
 */
namespace jau::font::typecast2::fixed_2_14 {

    /// Converts a signed 2.14 fixed value to double.
    constexpr double toDouble(const int16_t i) noexcept {
        return double(i) / double(0x4000);
    }

    /**
     * Reads a value in fixed 2.14 floating point format.
     *
     * @param di byte-stream, must be in big-endian mode
     * @return the converted value; 0.0 on stream read failure
     */
    inline double read(jau::io::ByteStream &di) noexcept {
        int16_t value;
        if (!di.readS16(value)) {
            return 0.0;
        }
        return toDouble(value);
    }

}  // namespace jau::font::typecast2::fixed_2_14

#endif  // JAU_FONT_TYPECAST_MISC_FIXED2_HPP_
