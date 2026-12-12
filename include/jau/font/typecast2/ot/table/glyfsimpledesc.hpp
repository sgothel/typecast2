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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYFSIMPLEDESC_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYFSIMPLEDESC_HPP_

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include <jau/string_util.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc2.hpp>

namespace jau::font::typecast2::ot::table {

    class GlyfTable;  // forward declaration, see 'glyf' table

    /**
     * Simple Glyph Description
     *
     * This is the table information needed if numberOfContours is greater than or
     * equal to zero, that is, a glyph is not a composite. Note that point numbers
     * are base-zero indices that are numbered sequentially across all of the
     * contours for a glyph; that is, the first point number of each contour (except
     * the first) is one greater than the last point number of the preceding
     * contour.
     *
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/glyf
     */
    class GlyfSimpleDescript final : public GlyfDescript {
      private:
        std::vector<uint16_t> m_endPtsOfContours;  ///< See endPtOfContours(size_t)
        std::vector<uint8_t> m_flags;              ///< See flags(size_t)
        std::vector<int16_t> m_xCoordinates;       ///< See xCoordinate(size_t)
        std::vector<int16_t> m_yCoordinates;       ///< See yCoordinate(size_t)
        uint16_t m_count;

// FIXME CLONE
#if 0
      protected:
        std::shared_ptr<GlyfDescript> clone_sub() final { return std::make_shared<GlyfSimpleDescript>(*this); }
#endif

      public:
        GlyfSimpleDescript() noexcept = default;

        GlyfSimpleDescript(const GlyfSimpleDescript &) = delete;
        GlyfSimpleDescript &operator=(const GlyfSimpleDescript &) = delete;

        GlyfSimpleDescript(GlyfSimpleDescript &&) noexcept = default;
        GlyfSimpleDescript &operator=(GlyfSimpleDescript &&) noexcept = default;

        /**
         * Creates a GlyfSimpleDescript.
         *
         * @param parentTable The Glyf table this instance belongs to, see parentTable().
         * @param glyphIndex See glyphIndex().
         * @param numberOfContours See numberOfContours().
         * @param di byte-stream, must be in big-endian mode
         */
        GlyfSimpleDescript(GlyfTable *const parentTable, const uint16_t glyphIndex, const uint16_t numberOfContours, jau::io::ByteStream &di) noexcept
        : GlyfDescript(parentTable, glyphIndex, di)
        {
            if (!isValid()) {
                return;
            }

            // Simple glyph description
            if (!resize_noexcept(numberOfContours, m_endPtsOfContours)) {
                invalidate();
                return;
            }
            for (size_t i = 0; i < numberOfContours; ++i) {
                uint16_t endPt;
                if (!di.readU16(endPt)) {
                    invalidate();
                    return;
                }
                m_endPtsOfContours[i] = endPt;
            }

            // The last end point index reveals the total number of points
            m_count = numberOfContours > 0 ? m_endPtsOfContours[numberOfContours - 1] + 1 : 0;
            if (!resize_noexcept(m_count, m_flags) ||
                !resize_noexcept(m_count, m_xCoordinates) ||
                !resize_noexcept(m_count, m_yCoordinates)) {
                invalidate();
                return;
            }

            uint16_t instructionCount;
            if (!di.readU16(instructionCount) ||
                !readInstructions(di, instructionCount) ||
                !readFlags(m_count, di) ||
                !readCoords(m_count, di)) {
                invalidate();
                return;
            }
        }

      protected:
        void invalidate_impl() noexcept override {
            m_endPtsOfContours.clear();
            m_flags.clear();
            m_xCoordinates.clear();
            m_yCoordinates.clear();
            m_count = 0;
            GlyfDescript::invalidate_impl();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<GlyfSimpleDescript>(); }

        constexpr int32_t numberOfContours() const noexcept override {
            // actually uint16_t, but sign used to differentiate simple/complex
            return static_cast<int32_t>(m_endPtsOfContours.size());
        }

        uint16_t endPtOfContours(const uint16_t contour) const noexcept override {
            return contour < m_endPtsOfContours.size() ? m_endPtsOfContours[contour] : 0;
        }

        uint8_t flags(const uint16_t i) const noexcept override {
            return i < m_flags.size() ? m_flags[i] : 0;
        }

        int16_t xCoordinate(const uint16_t i) const noexcept override {
            return i < m_xCoordinates.size() ? m_xCoordinates[i] : 0;
        }

        int16_t yCoordinate(const uint16_t i) const noexcept override {
            return i < m_yCoordinates.size() ? m_yCoordinates[i] : 0;
        }

        constexpr bool isComposite() const noexcept override { return false; }

        constexpr uint16_t pointCount() const noexcept override { return m_count; }

        uint16_t contourCount() const noexcept override {
            return static_cast<uint16_t>(m_endPtsOfContours.size());
        }

        /*
        public int getComponentIndex(int c) {
        return 0;
        }

        public int getComponentCount() {
        return 1;
        }
         */

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2*jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "        Simple Glyph\n");
            jau_append_string(sb, "        ------------\n");
            jau_append_string(sb, "%s", GlyfDescript::toString());
            jau_append_string(sb, "\n\n");
            jau_append_string(sb, "        EndPoints\n");
            jau_append_string(sb, "        ---------");
            const size_t numContours = m_endPtsOfContours.size();
            for (size_t i = 0; i < numContours; ++i) {
                jau_append_string(sb, "\n          %zu: %u", i, m_endPtsOfContours[i]);
            }
            jau_append_string(sb, "\n\n");
            jau_append_string(sb, "        Instructions\n");
            jau_append_string(sb, "        ------------\n");
            jau_append_string(sb, "          length: %zu\n", instructionLength());
            // TODO: Disassembler not converted yet:
            // jau_append_string(sb, "%s", Disassembler::disassemble(instructions(), 10));
            jau_append_string(sb, "\n        Flags\n        -----");
            const size_t flagCount = m_flags.size();
            for (size_t i = 0; i < flagCount; ++i) {
                const uint8_t flag = m_flags[i];
                jau_append_string(sb, "\n          %3zu:  ", i);
                if ((flag & OVERLAP_SIMPLE) != 0) {
                    jau_append_string(sb, "SOver ");
                } else {
                    jau_append_string(sb, "      ");
                }
                if ((flag & Y_IS_SAME_OR_POSITIVE_Y_SHORT_VECTOR) != 0) {
                    jau_append_string(sb, "YDual ");
                } else {
                    jau_append_string(sb, "      ");
                }
                if ((flag & X_IS_SAME_OR_POSITIVE_X_SHORT_VECTOR) != 0) {
                    jau_append_string(sb, "XDual ");
                } else {
                    jau_append_string(sb, "      ");
                }
                if ((flag & REPEAT_FLAG) != 0) {
                    jau_append_string(sb, "Repeat ");
                } else {
                    jau_append_string(sb, "       ");
                }
                if ((flag & Y_SHORT_VECTOR) != 0) {
                    jau_append_string(sb, "Y-Short ");
                } else {
                    jau_append_string(sb, "        ");
                }
                if ((flag & X_SHORT_VECTOR) != 0) {
                    jau_append_string(sb, "X-Short ");
                } else {
                    jau_append_string(sb, "        ");
                }
                if ((flag & ON_CURVE_POINT) != 0) {
                    jau_append_string(sb, "On");
                } else {
                    jau_append_string(sb, "  ");
                }
            }
            jau_append_string(sb, "\n\n        Coordinates\n        -----------");
            int16_t oldX = 0;
            int16_t oldY = 0;
            const size_t coordCount = m_xCoordinates.size();
            for (size_t i = 0; i < coordCount; ++i) {
                jau_append_string(sb, "\n          %3zu: Rel (%d, %d)  ->  Abs (%d, %d)",
                                  i,
                                  m_xCoordinates[i] - oldX,
                                  m_yCoordinates[i] - oldY,
                                  m_xCoordinates[i],
                                  m_yCoordinates[i]);
                oldX = m_xCoordinates[i];
                oldY = m_yCoordinates[i];
            }
            return sb;
        }

      private:
        /**
         * Reads the glyph coordinates.
         *
         * Note: In the 'glyf' table, the position of a point is not stored in
         * absolute terms but as a vector relative to the previous point. The
         * delta-x and delta-y vectors represent these (often small) changes in
         * position. Coordinate values are in font design units, as defined by the
         * unitsPerEm field in the 'head' table. Note that smaller
         * unitsPerEm values will make it more likely that delta-x and delta-y
         * values can fit in a smaller representation (8-bit rather than 16-bit),
         * though with a trade-off in the level or precision that can be used for
         * describing an outline.
         *
         * The table is stored as relative values, but we'll store them as absolutes
         *
         * @return true if successful, otherwise false
         * @see Head::unitsPerEm()
         */
        bool readCoords(const size_t count, jau::io::ByteStream &di) noexcept {
            int16_t x = 0;
            int16_t y = 0;
            uint8_t flagByte;
            int16_t delta;
            for (size_t i = 0; i < count; ++i) {
                const uint8_t flag = m_flags[i];
                if ((flag & X_IS_SAME_OR_POSITIVE_X_SHORT_VECTOR) != 0) {
                    if ((flag & X_SHORT_VECTOR) != 0) {
                        if (!di.readU8(flagByte)) {
                            return false;
                        }
                        x += static_cast<int16_t>(flagByte); // NOLINT(bugprone-narrowing-conversions)
                    }
                } else {
                    if ((flag & X_SHORT_VECTOR) != 0) {
                        if (!di.readU8(flagByte)) {
                            return false;
                        }
                        x -= static_cast<int16_t>(flagByte); // NOLINT(bugprone-narrowing-conversions)
                    } else {
                        if (!di.readS16(delta)) {
                            return false;
                        }
                        x += delta; // NOLINT(bugprone-narrowing-conversions)
                    }
                }
                m_xCoordinates[i] = x;
            }

            for (size_t i = 0; i < count; ++i) {
                const uint8_t flag = m_flags[i];
                if ((flag & Y_IS_SAME_OR_POSITIVE_Y_SHORT_VECTOR) != 0) {
                    if ((flag & Y_SHORT_VECTOR) != 0) {
                        if (!di.readU8(flagByte)) {
                            return false;
                        }
                        x += static_cast<int16_t>(flagByte); // NOLINT(bugprone-narrowing-conversions)
                    }
                } else {
                    if ((flag & Y_SHORT_VECTOR) != 0) {
                        if (!di.readU8(flagByte)) {
                            return false;
                        }
                        x -= static_cast<int16_t>(flagByte); // NOLINT(bugprone-narrowing-conversions)
                    } else {
                        if (!di.readS16(delta)) {
                            return false;
                        }
                        y += delta; // NOLINT(bugprone-narrowing-conversions)
                    }
                }
                m_yCoordinates[i] = y;
            }
            return true;
        }

        /**
         * Reads the flags table.
         *
         * Note: The flags are run-length encoded.
         *
         * Each element in the flags array is a single byte, each of which has
         * multiple flag bits with distinct meanings, see flags(size_t).
         *
         * In logical terms, there is one flag byte element, one x-coordinate, and
         * one y-coordinate for each point. Note, however, that the flag byte
         * elements and the coordinate arrays use packed representations. In
         * particular, if a logical sequence of flag elements or sequence of x- or
         * y-coordinates is repeated, then the actual flag byte element or
         * coordinate value can be given in a single entry, with special flags used
         * to indicate that this value is repeated for subsequent logical entries.
         * The actual stored size of the flags or coordinate arrays must be
         * determined by parsing the flags array entries. See the flag descriptions
         * below for details.
         *
         * @return true if successful, otherwise false
         * @see flags(size_t)
         */
        bool readFlags(const size_t flagCount, jau::io::ByteStream &di) noexcept {
            for (size_t index = 0; index < flagCount; ++index) {
                uint8_t flag;
                if (!di.readU8(flag)) {
                    return false;
                }
                m_flags[index] = flag;
                if ((flag & REPEAT_FLAG) != 0) {
                    uint8_t repeats;
                    if (!di.readU8(repeats)) {
                        return false;
                    }
                    for (uint8_t i = 1; i <= repeats; ++i) {
                        if (index + i >= flagCount) {
                            // Java: ArrayIndexOutOfBoundsException caught below the loop,
                            // printing the error and abandoning further flag reads.
                            std::cout << "error: array index out of bounds" << std::endl;
                            return true;
                        }
                        m_flags[index + i] = flag;
                    }
                    index += repeats;
                }
            }
            return true;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYFSIMPLEDESC_HPP_
