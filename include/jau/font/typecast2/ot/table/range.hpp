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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_RANGE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_RANGE_HPP_

#include <jau/io/byte_stream.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Range record of the CoverageFormat2 and ClassDefFormat2 table
     *
     * A single record mapping a contiguous range of glyph IDs to a
     * contiguous range of coverage indexes.
     *
     * Coverage Index (GlyphID) = StartCoverageIndex + GlyphID - Start GlyphID
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#coverage-format-2
     */
    class RangeRecord final {
      private:
        bool m_valid = false;
        uint16_t m_start;               ///< StartGlyphID, first glyph ID of the range
        uint16_t m_end;                 ///< EndGlyphID, last glyph ID of the range, inclusive
        uint16_t m_startCoverageIndex;  ///< StartCoverageIndex, coverage index of m_start

        /// Returns true if the given glyph ID is within the range [m_start, m_end], inclusive.
        constexpr bool isInRange(const uint16_t glyphId) const noexcept {
            return (m_start <= glyphId && glyphId <= m_end);
        }

      public:
        RangeRecord(const RangeRecord &) noexcept = default;
        RangeRecord &operator=(const RangeRecord &) noexcept = default;
        RangeRecord(RangeRecord &&) noexcept = default;
        RangeRecord &operator=(RangeRecord &&) noexcept = default;

        /**
         * Creates a RangeRecord from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        RangeRecord(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU16(m_start) &&
                      in.readU16(m_end) &&
                      in.readU16(m_startCoverageIndex);
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// StartGlyphID, first glyph ID of the range.
        constexpr uint16_t start() const noexcept { return m_start; }

        /// EndGlyphID, last glyph ID of the range, inclusive.
        constexpr uint16_t end() const noexcept { return m_end; }

        /// number of glyphIDs, i.e. range: `end() - start() + 1`.
        constexpr uint16_t count() const noexcept { return m_end - m_start + 1; }

        /// StartCoverageIndex, coverage index of the first glyph ID of the range.
        constexpr uint16_t startCoverageIndex() const noexcept { return m_startCoverageIndex; }

        /**
         * Returns the coverage index of the given glyph ID.
         *
         * Coverage Index (GlyphID) = StartCoverageIndex + GlyphID - Start GlyphID
         *
         * @param glyphId the glyph ID to look up
         * @return the coverage index, or misc::npos if the glyph ID is not within the range
         */
        constexpr uint32_t coverageIndex(const uint16_t glyphId) const noexcept {
            if (isInRange(glyphId)) {
                return m_startCoverageIndex + glyphId - m_start;
            }
            return misc::npos;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_RANGE_HPP_
