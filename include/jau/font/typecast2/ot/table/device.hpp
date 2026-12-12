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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_DEVICE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_DEVICE_HPP_

#include <cstdint>
#include <vector>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Device record of a variation delta
     *
     * A device record stores the delta values of a variation axis for a range
     * of sizes, encoded either as full, high-precision, or low-precision values.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otvarcommonformats#device-records
     */
    class Device final : public Validity<Device> {
      public:
        /// Delta format: no deltas
        static constexpr uint16_t DELTA_FORMAT_NONE = 0;
        /// Delta format: full deltas, 2 bytes per size
        static constexpr uint16_t DELTA_FORMAT_FULL = 1;
        /// Delta format: high-precision deltas, 4 sizes packed into 8 bytes
        static constexpr uint16_t DELTA_FORMAT_HIGH_PREC = 2;
        /// Delta format: low-precision deltas, 2 sizes packed into 1 byte
        static constexpr uint16_t DELTA_FORMAT_LOW_PREC = 3;

      private:
        uint16_t m_startSize;
        uint16_t m_endSize;
        uint16_t m_deltaFormat;
        std::vector<uint16_t> m_deltaValues;

      public:
        Device() noexcept = default;

        Device(const Device &) = default;
        Device &operator=(const Device &) = default;
        Device(Device &&) noexcept = default;
        Device &operator=(Device &&) noexcept = default;

        /**
         * Creates a device record from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        Device(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            if (!in.readU16(m_startSize) ||
                !in.readU16(m_endSize) ||
                !in.readU16(m_deltaFormat) ||
                m_startSize > m_endSize) {
                invalidate();
                return;
            }
            size_t size = m_endSize - m_startSize;
            switch (m_deltaFormat) {
                case 0:
                    // format 0 -> no deltas
                    size = 0;
                    break;
                case DELTA_FORMAT_FULL:
                    size = (0 == size % 8) ? size / 8 : size / 8 + 1;
                    break;
                case DELTA_FORMAT_HIGH_PREC:
                    size = (0 == size % 4) ? size / 4 : size / 4 + 1;
                    break;
                case DELTA_FORMAT_LOW_PREC:
                    size = (0 == size % 2) ? size / 2 : size / 2 + 1;
                    break;
                default:
                    break;
            }
            if (size > 0) {
                if (!resize_noexcept(size, m_deltaValues)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < size; ++i) {
                    if (!in.readU16(m_deltaValues[i])) {
                        invalidate();
                        return;
                    }
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_deltaValues.clear();
        }

      public:
        /// Delta format, see DELTA_FORMAT_*
        constexpr uint16_t deltaFormat() const noexcept { return m_deltaFormat; }

        constexpr const std::vector<uint16_t> &deltaValues() const noexcept { return m_deltaValues; }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_DEVICE_HPP_
