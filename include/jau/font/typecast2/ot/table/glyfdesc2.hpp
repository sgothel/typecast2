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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC2_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC2_HPP_

#include <cstdint>
#include <string>

#include <jau/validity.hpp>
#include <jau/string_util.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/ot/table/glyfdesc.hpp>
#include <jau/font/typecast2/ot/table/program.hpp>

namespace jau::font::typecast2::ot::table {

    class GlyfTable;  // forward declaration, see 'glyf' table

    /**
     * Glyph description.
     *
     * Note: The glyph descriptions do not include side bearing information.
     * Left side bearings are provided in the 'hmtx' table, and right side bearings
     * are inferred from the advance width (also provided in the 'hmtx' table) and
     * the bounding box coordinates (see xMinimum(), yMinimum(), xMaximum(),
     * yMaximum()) provided in the 'glyf' table. For vertical layout, top side
     * bearings are provided in the 'vmtx' table, and bottom side bearings are
     * inferred. The rasterizer will generate a representation of side bearings
     * in the form of "phantom" points, which are added as four additional points
     * at the end of the glyph description and which can be referenced and
     * manipulated by glyph instructions. See the chapter Instructing TrueType
     * Glyphs for more background on phantom points.
     *
     * @see Hmtx::leftSideBearing(int)
     * @see Hmtx::advanceWidth(int)
     * @see Vmtx::topSideBearing(int)
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/glyf
     */
    class GlyfDescript : public Program, public GlyphDescription {
      private:
        GlyfTable *m_parentTable;
        uint16_t m_glyphIndex;
        int16_t m_xMin;
        int16_t m_yMin;
        int16_t m_xMax;
        int16_t m_yMax;

      public:
        /**
         * Bit 0: If set, the point is on the curve; otherwise, it is off the curve.
         */
        static constexpr uint8_t ON_CURVE_POINT = 0x01;

        /**
         * Bit 1: If set, the corresponding x-coordinate is 1 byte long. If not set,
         * it is two bytes long. For the sign of this value, see the description of
         * the X_IS_SAME_OR_POSITIVE_X_SHORT_VECTOR flag.
         */
        static constexpr uint8_t X_SHORT_VECTOR = 0x02;

        /**
         * Bit 2: If set, the corresponding y-coordinate is 1 byte long. If not set,
         * it is two bytes long. For the sign of this value, see the description of
         * the Y_IS_SAME_OR_POSITIVE_Y_SHORT_VECTOR flag.
         */
        static constexpr uint8_t Y_SHORT_VECTOR = 0x04;

        /**
         * Bit 3: If set, the next byte (read as unsigned) specifies the number of
         * additional times this flag byte is to be repeated in the logical flags
         * array — that is, the number of additional logical flag entries inserted
         * after this entry. (In the expanded logical array, this bit is ignored.)
         * In this way, the number of flags listed can be smaller than the number of
         * points in the glyph description.
         */
        static constexpr uint8_t REPEAT_FLAG = 0x08;

        /**
         * Bit 4: This flag has two meanings, depending on how the
         * X_SHORT_VECTOR flag is set. If X_SHORT_VECTOR is set,
         * this bit describes the sign of the value, with 1 equaling positive and 0
         * negative. If X_SHORT_VECTOR is not set and this bit is set, then
         * the current x-coordinate is the same as the previous x-coordinate. If
         * X_SHORT_VECTOR is not set and this bit is also not set, the
         * current x-coordinate is a signed 16-bit delta vector.
         */
        static constexpr uint8_t X_IS_SAME_OR_POSITIVE_X_SHORT_VECTOR = 0x10;

        /**
         * Bit 5: This flag has two meanings, depending on how the
         * Y_SHORT_VECTOR flag is set. If Y_SHORT_VECTOR is set,
         * this bit describes the sign of the value, with 1 equaling positive and 0
         * negative. If Y_SHORT_VECTOR is not set and this bit is set, then the
         * current y-coordinate is the same as the previous y-coordinate. If
         * Y_SHORT_VECTOR is not set and this bit is also not set, the
         * current y-coordinate is a signed 16-bit delta vector.
         */
        static constexpr uint8_t Y_IS_SAME_OR_POSITIVE_Y_SHORT_VECTOR = 0x20;

        /**
         * Bit 6: If set, contours in the glyph description may overlap. Use of this
         * flag is not required in OpenType — that is, it is valid to have contours
         * overlap without having this flag set. It may affect behaviors in some
         * platforms, however. (See the discussion of "Overlapping contours" in
         * Apple's specification for details regarding behavior in Apple platforms.)
         * When used, it must be set on the first flag byte for the glyph. See
         * additional details below.
         *
         * A non-zero-fill algorithm is needed to avoid dropouts when contours
         * overlap. The OVERLAP_SIMPLE flag is used by some rasterizer
         * implementations to ensure that a non-zero-fill algorithm is used rather
         * than an even-odd-fill algorithm. Implementations that always use a
         * non-zero-fill algorithm will ignore this flag. Note that some
         * implementations might check this flag specifically in non-variable fonts,
         * but always use a non-zero-fill algorithm for variable fonts. This flag
         * can be used in order to provide broad interoperability of fonts —
         * particularly non-variable fonts — when glyphs have overlapping contours.
         *
         * Note that variable fonts often make use of overlapping contours. This has
         * implications for tools that generate static-font data for a specific
         * instance of a variable font, if broad interoperability of the derived
         * font is desired: if a glyph has overlapping contours in the given
         * instance, then the tool should either set this flag in the derived glyph
         * data, or else should merge contours to remove overlap of separate
         * contours.
         *
         * Note: The OVERLAP_COMPOUND flag, described in GlyfCompositeComp, has a
         * similar purpose in relation to composite glyphs. The same considerations
         * described for the OVERLAP_SIMPLE flag also apply to the OVERLAP_COMPOUND
         * flag.
         */
        static constexpr uint8_t OVERLAP_SIMPLE = 0x40;

        GlyfDescript(const GlyfDescript &) = delete;
        GlyfDescript &operator=(const GlyfDescript &) = delete;

      protected:
        GlyfDescript() noexcept = default;

        GlyfDescript(GlyfDescript &&) noexcept = default;
        GlyfDescript &operator=(GlyfDescript &&) noexcept = default;

        /**
         * @param parentTable the 'glyf' table this glyph description belongs to
         * @param glyphIndex index of the glyph in the 'glyf' table
         * @param di byte-stream, must be in big-endian mode
         */
        GlyfDescript(GlyfTable *const parentTable, const uint16_t glyphIndex, jau::io::ByteStream &di) noexcept
        : m_parentTable(parentTable), m_glyphIndex(glyphIndex)
        {
            if (di.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            if (!di.readS16(m_xMin) ||
                !di.readS16(m_yMin) ||
                !di.readS16(m_xMax) ||
                !di.readS16(m_yMax)) {
                invalidate();
                return;
            }
            setValid();
        }

// FIXME CLONE
#if 0
        virtual std::shared_ptr<GlyfDescript> clone_sub() = 0;
#endif

        void invalidate_impl() noexcept override {
            m_parentTable = nullptr;
            m_glyphIndex = 0;
            m_xMin = 0;
            m_yMin = 0;
            m_xMax = 0;
            m_yMax = 0;
            invalidateProgram();
        }

      public:
        void rebind(GlyfTable *newParent) noexcept { m_parentTable = newParent; }

// FIXME CLONE
#if 0
        std::shared_ptr<GlyfDescript> clone(GlyfTable *newParent) {
            std::shared_ptr<GlyfDescript> r = clone_sub();
            if (r->isValid()) {
                r->m_parentTable = newParent;
            } else {
                r->invalidate();
            }
            return r;
        }
#endif

        jau::type_info classType() const noexcept override { return jau::make_ctti<GlyfDescript>(); }

        /// The Glyf table this GlyfDescript belongs to, nullptr if invalid.
        constexpr GlyfTable *parentTable() const noexcept { return m_parentTable; }

        constexpr uint16_t glyphIndex() const noexcept override { return m_glyphIndex; }

        constexpr int16_t xMinimum() const noexcept override { return m_xMin; }

        constexpr int16_t yMinimum() const noexcept override { return m_yMin; }

        constexpr int16_t xMaximum() const noexcept override { return m_xMax; }

        constexpr int16_t yMaximum() const noexcept override { return m_yMax; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "          numberOfContours: %d\n", numberOfContours());
            jau_append_string(sb, "          xMin:             %d\n", m_xMin);
            jau_append_string(sb, "          yMin:             %d\n", m_yMin);
            jau_append_string(sb, "          xMax:             %d\n", m_xMax);
            jau_append_string(sb, "          yMax:             %d\n", m_yMax);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYFDESC2_HPP_
