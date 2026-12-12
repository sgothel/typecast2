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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESCCOMP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESCCOMP_HPP_

#include <cstdint>
#include <string>

#include <jau/validity.hpp>
#include <jau/string_util.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/fixed2_14.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * A component of a GlyfCompositeDescript
     *
     * @see GlyfCompositeDescript
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/glyf
     */
    class GlyfCompositeComp final : public Validity<GlyfCompositeComp> {
      private:
        /**
         * Bit 0: If this is set, the arguments are 16-bit (uint16 or int16);
         * otherwise, they are bytes (uint8 or int8).
         */
        static constexpr uint16_t ARG_1_AND_2_ARE_WORDS = 0x0001;

        /**
         * Bit 1: If this is set, the arguments are signed xy values; otherwise,
         * they are unsigned point numbers.
         *
         * Argument1 and argument2 can be either x and y offsets to be added to the
         * glyph (the ARGS_ARE_XY_VALUES flag is set), or two point numbers
         * (the ARGS_ARE_XY_VALUES flag is not set). In the latter case,
         * the first point number indicates the point that is to be matched to the
         * new glyph. The second number indicates the new glyph's "matched" point.
         * Once a glyph is added, its point numbers begin directly after the last
         * glyphs (endpoint of first glyph + 1).
         */
        static constexpr uint16_t ARGS_ARE_XY_VALUES = 0x0002;

        /**
         * Bit 3: This indicates that there is a simple scale for the component.
         * Otherwise, scale = 1.0.
         *
         * If the bit WE_HAVE_A_SCALE is set, the scale value is read in
         * fixed_2_14 format - the value can be between -2 to almost +2. The
         * glyph will be scaled by this value before grid-fitting.
         */
        static constexpr uint16_t WE_HAVE_A_SCALE = 0x0008;

        /**
         * Bit 6: The x direction will use a different scale from the y direction.
         */
        static constexpr uint16_t WE_HAVE_AN_X_AND_Y_SCALE = 0x0040;

        /**
         * Bit 7: There is a 2 by 2 transformation that will be used to scale the
         * component.
         *
         * The bit WE_HAVE_A_TWO_BY_TWO allows for linear transformation of
         * the X and Y coordinates by specifying a 2 × 2 matrix. This could be used
         * for scaling and 90-degree rotations of the glyph components, for example.
         */
        static constexpr uint16_t WE_HAVE_A_TWO_BY_TWO = 0x0080;

        uint16_t m_firstIndex;
        uint16_t m_firstContour;
        uint16_t m_flags;
        uint16_t m_glyphIndex;
        double m_xscale = 1.0;
        double m_scale01 = 0.0;
        double m_scale10 = 0.0;
        double m_yscale = 1.0;
        int16_t m_xtranslate = 0;
        int16_t m_ytranslate = 0;
        uint16_t m_point1 = 0;
        uint16_t m_point2 = 0;

      public:
        /**
         * Bit 2: For the xy values if the preceding is true.
         */
        static constexpr uint16_t ROUND_XY_TO_GRID = 0x0004;

        /**
         * Bit 5: Indicates at least one more glyph after this one.
         */
        static constexpr uint16_t MORE_COMPONENTS = 0x0020;

        /**
         * Bit 8: Following the last component are instructions for the composite character.
         */
        static constexpr uint16_t WE_HAVE_INSTRUCTIONS = 0x0100;

        /**
         * Bit 9: If set, this forces the aw and lsb (and rsb) for the composite to
         * be equal to those from this original glyph. This works for hinted and
         * unhinted characters.
         *
         * The purpose of USE_MY_METRICS is to force the lsb and rsb to
         * take on a desired value. For example, an i-circumflex (U+00EF) is often
         * composed of the circumflex and a dotless-i. In order to force the
         * composite to have the same metrics as the dotless-i, set
         * USE_MY_METRICS for the dotless-i component of the composite.
         * Without this bit, the rsb and lsb would be calculated from the 'hmtx'
         * entry for the composite (or would need to be explicitly set with TrueType
         * instructions).
         *
         * Note that the behavior of the USE_MY_METRICS operation is
         * undefined for rotated composite components.
         */
        static constexpr uint16_t USE_MY_METRICS = 0x0200;

        /**
         * Bit 10: If set, the components of the compound glyph overlap. Use of this
         * flag is not required in OpenType — that is, it is valid to have
         * components overlap without having this flag set. It may affect behaviors
         * in some platforms, however. (See Apple's specification for details
         * regarding behavior in Apple platforms.) When used, it must be set on the
         * flag word for the first component. See additional remarks, above, for the
         * similar GlyfDescript OVERLAP_SIMPLE flag used in simple-glyph
         * descriptions.
         */
        static constexpr uint16_t OVERLAP_COMPOUND = 0x0400;

        /**
         * Bit 11: The composite is designed to have the component offset scaled.
         *
         * The SCALED_COMPONENT_OFFSET and UNSCALED_COMPONENT_OFFSET flags are used
         * to determine how x and y offset values are to be interpreted when the
         * component glyph is scaled. If the SCALED_COMPONENT_OFFSET flag is set,
         * then the x and y offset values are deemed to be in the component glyph's
         * coordinate system, and the scale transformation is applied to both values.
         * If the UNSCALED_COMPONENT_OFFSET flag is set, then the x and y offset
         * values are deemed to be in the current glyph's coordinate system, and the
         * scale transformation is not applied to either value. If neither flag is
         * set, then the rasterizer will apply a default behavior. On Microsoft and
         * Apple platforms, the default behavior is the same as when the
         * UNSCALED_COMPONENT_OFFSET flag is set; this behavior is recommended for
         * all rasterizer implementations. If a font has both flags set, this is
         * invalid; the rasterizer should use its default behavior for this case.
         *
         * @see UNSCALED_COMPONENT_OFFSET
         */
        static constexpr uint16_t SCALED_COMPONENT_OFFSET = 0x0800;

        /**
         * Bit 12: The composite is designed not to have the component offset
         * scaled.
         *
         * @see SCALED_COMPONENT_OFFSET
         */
        static constexpr uint16_t UNSCALED_COMPONENT_OFFSET = 0x1000;

        GlyfCompositeComp(const GlyfCompositeComp &) = default;
        GlyfCompositeComp &operator=(const GlyfCompositeComp &) = default;
        GlyfCompositeComp(GlyfCompositeComp &&) noexcept = default;
        GlyfCompositeComp &operator=(GlyfCompositeComp &&) noexcept = default;

        /**
         * Creates a component from binary encoding.
         *
         * The byte-stream must be positioned at the first field of the component.
         * On any stream read failure, the instance is invalidated.
         *
         * @param firstIndex index of the first point of the referenced glyph
         * @param firstContour index of the first contour of the referenced glyph
         * @param di byte-stream, must be in big-endian mode
         */
        GlyfCompositeComp(uint16_t firstIndex, uint16_t firstContour, jau::io::ByteStream &di) noexcept
        : m_firstIndex(firstIndex), m_firstContour(firstContour)
        {
            if (di.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            uint16_t flags;
            if (!di.readU16(flags)) {
                invalidate();
                return;
            }
            m_flags = flags;
            uint16_t glyphIndex;
            if (!di.readU16(glyphIndex)) {
                invalidate();
                return;
            }
            m_glyphIndex = glyphIndex;

            // Argument1 and argument2 can be either x and y offsets to be added to
            // the glyph (the ARGS_ARE_XY_VALUES flag is set), or two point numbers
            // (the ARGS_ARE_XY_VALUES flag is not set). In the latter case, the
            // first point number indicates the point that is to be matched to the
            // new glyph. The second number indicates the new glyph's "matched"
            // point. Once a glyph is added, its point numbers begin directly after
            // the last glyphs (endpoint of first glyph + 1).

            const bool wordArgs = (m_flags & ARG_1_AND_2_ARE_WORDS) != 0;
            if ((m_flags & ARGS_ARE_XY_VALUES) != 0) {
                // TODO:
                // When arguments 1 and 2 are an x and a y offset instead of points and
                // the bit ROUND_XY_TO_GRID is set to 1, the values are rounded to those
                // of the closest grid lines before they are added to the glyph. X and Y
                // offsets are described in FUnits.
                if (wordArgs) {
                    int16_t x;
                    int16_t y;
                    if (!di.readS16(x) || !di.readS16(y)) {
                        invalidate();
                        return;
                    }
                    m_xtranslate = x;
                    m_ytranslate = y;
                } else {
                    uint8_t x;
                    uint8_t y;
                    if (!di.readU8(x) || !di.readU8(y)) {
                        invalidate();
                        return;
                    }
                    m_xtranslate = x;
                    m_ytranslate = y;
                }
            } else {
                if (wordArgs) {
                    uint16_t point1;
                    uint16_t point2;
                    if (!di.readU16(point1) || !di.readU16(point2)) {
                        invalidate();
                        return;
                    }
                    m_point1 = point1;
                    m_point2 = point2;
                } else {
                    uint8_t point1;
                    uint8_t point2;
                    if (!di.readU8(point1) || !di.readU8(point2)) {
                        invalidate();
                        return;
                    }
                    m_point1 = point1;
                    m_point2 = point2;
                }
            }

            // Get the scale values (if any)
            int16_t scale;
            if ((m_flags & WE_HAVE_A_SCALE) != 0) {
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_xscale = m_yscale = fixed_2_14::toDouble(scale);
            } else if ((m_flags & WE_HAVE_AN_X_AND_Y_SCALE) != 0) {
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_xscale = fixed_2_14::toDouble(scale);
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_yscale = fixed_2_14::toDouble(scale);
            } else if ((m_flags & WE_HAVE_A_TWO_BY_TWO) != 0) {
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_xscale = fixed_2_14::toDouble(scale);
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_scale01 = fixed_2_14::toDouble(scale);
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_scale10 = fixed_2_14::toDouble(scale);
                if (!di.readS16(scale)) {
                    invalidate();
                    return;
                }
                m_yscale = fixed_2_14::toDouble(scale);
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_flags = 0;
            m_glyphIndex = 0;
            m_xscale = 1.0;
            m_scale01 = 0.0;
            m_scale10 = 0.0;
            m_yscale = 1.0;
            m_xtranslate = 0;
            m_ytranslate = 0;
            m_point1 = 0;
            m_point2 = 0;
        }

      public:
        constexpr uint16_t firstIndex() const noexcept { return m_firstIndex; }
        constexpr uint16_t firstContour() const noexcept { return m_firstContour; }

        /**
         * uint16   Component flags.
         *
         * @see ARG_1_AND_2_ARE_WORDS
         * @see ARGS_ARE_XY_VALUES
         * @see ROUND_XY_TO_GRID
         * @see WE_HAVE_A_SCALE
         * @see MORE_COMPONENTS
         * @see WE_HAVE_AN_X_AND_Y_SCALE
         * @see WE_HAVE_INSTRUCTIONS
         * @see USE_MY_METRICS
         * @see OVERLAP_COMPOUND
         * @see SCALED_COMPONENT_OFFSET
         * @see UNSCALED_COMPONENT_OFFSET
         */
        constexpr uint16_t flags() const noexcept { return m_flags; }

        /**
         * uint16   Glyph index of this component.
         */
        constexpr uint16_t glyphIndex() const noexcept { return m_glyphIndex; }

        /**
         * Coordinate transformation.
         *
         * The transformation matrix is:
         *
         *     [ xScale()  scale01() xTranslate() ]
         *     [ scale10() yScale()  yTranslate() ]
         *     [ 0         0         1            ]
         */
        constexpr double xScale() const noexcept { return m_xscale; }

        /**
         * @see xScale()
         */
        constexpr double scale01() const noexcept { return m_scale01; }

        /**
         * @see xScale()
         */
        constexpr double scale10() const noexcept { return m_scale10; }

        /**
         * @see xScale()
         */
        constexpr double yScale() const noexcept { return m_yscale; }

        /**
         * @see xScale()
         */
        constexpr int16_t xTranslate() const noexcept { return m_xtranslate; }

        /**
         * @see xScale()
         */
        constexpr int16_t yTranslate() const noexcept { return m_ytranslate; }

        /**
         * The point that is to be matched to the new glyph.
         *
         * @see point2()
         */
        constexpr uint16_t point1() const noexcept { return m_point1; }

        /**
         * The new glyph's "matched" point. Once a glyph is added, its point numbers
         * begin directly after the last glyphs (endpoint of first glyph + 1).
         *
         * @see point1()
         */
        constexpr uint16_t point2() const noexcept { return m_point2; }

        /**
         * Transforms an x-coordinate of a point for this component.
         *
         * @param x The x-coordinate of the point to transform
         * @param y The y-coordinate of the point to transform
         * @return The transformed x-coordinate
         */
        constexpr int32_t scaleX(const int32_t x, const int32_t y) const noexcept {
            return static_cast<int32_t>(x * m_xscale + y * m_scale10);
        }

        /**
         * Transforms a y-coordinate of a point for this component.
         *
         * @param x The x-coordinate of the point to transform
         * @param y The y-coordinate of the point to transform
         * @return The transformed y-coordinate
         */
        constexpr int32_t scaleY(const int32_t x, const int32_t y) const noexcept {
            return static_cast<int32_t>(x * m_scale01 + y * m_yscale);
        }

        /**
         * The transformed X coordinate of the given point.
         */
        constexpr int16_t transformX(const int32_t x, const int32_t y) const noexcept {
            return static_cast<int16_t>(scaleX(x, y) + xTranslate());
        }

        /**
         * The transformed Y coordinate of the given point.
         */
        constexpr int16_t transformY(const int32_t x, const int32_t y) const noexcept {
            return static_cast<int16_t>(scaleY(x, y) + yTranslate());
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "            glyphIndex: %d\n", m_glyphIndex);
            jau_append_string(sb, "            firstIndex: %d\n", m_firstIndex);
            jau_append_string(sb, "            firstContour: %d\n", m_firstContour);
            jau_append_string(sb, "            flags: ");
            if ((m_flags & USE_MY_METRICS) != 0) {
                jau_append_string(sb, "USE_MY_METRICS ");
            }
            if ((m_flags & OVERLAP_COMPOUND) != 0) {
                jau_append_string(sb, "OVERLAP_COMPOUND ");
            }
            if ((m_flags & SCALED_COMPONENT_OFFSET) != 0) {
                jau_append_string(sb, "SCALED_COMPONENT_OFFSET ");
            }
            if ((m_flags & UNSCALED_COMPONENT_OFFSET) != 0) {
                jau_append_string(sb, "UNSCALED_COMPONENT_OFFSET");
            }
            jau_append_string(sb, "\n            transform:");
            jau_append_string(sb, "\n                %g  %g  %d", m_xscale, m_scale01, m_xtranslate);
            jau_append_string(sb, "\n                %g  %g  %d", m_scale10, m_yscale, m_ytranslate);
            jau_append_string(sb, "\n            point1: %d", m_point1);
            jau_append_string(sb, "\n            point2: %d", m_point2);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESCCOMP_HPP_
