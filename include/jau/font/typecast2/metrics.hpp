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

#ifndef JAU_FONT_TYPECAST_METRICS_HPP_
#define JAU_FONT_TYPECAST_METRICS_HPP_

#include <cstdint>
#include <string>

#include <jau/font/typecast2/ot/table/head.hpp>
#include <jau/font/typecast2/ot/table/hhea.hpp>
#include <jau/math/geom/aabbox3f.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2 {

    /**
     * Metrics for font
     *
     * Depending on the font's direction, horizontal or vertical,
     * the following tables shall be used:
     *
     * - Vertical https://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6vhea.html
     * - Horizontal https://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6hhea.html
     *
     * Merged from Java `Font.Metrics` and its implementation `TypecastHMetrics`.
     *
     * The `head` and `hhea` tables are borrowed from the owning `Font`, hence non-owning.
     * @see Font
     * @see ot::table::HeadTable
     * @see ot::table::HheaTable
     */
    class Metrics final {
      private:
        const ot::table::HeadTable *m_headTable;  ///< the `head` table, non-owning
        const ot::table::HheaTable *m_hheaTable;  ///< the `hhea` table, non-owning
        uint16_t m_unitsPerEM;                    ///< the `head` table, one em square covers one glyph
        float m_unitsPerEM_inv;
        jau::math::geom::AABBox3f m_bbox;  ///< in font-units, composed from the `head` table

        void computeBBox() noexcept {
            if (nullptr == m_headTable) {
                return;
            }
            const int32_t xMin = m_headTable->xMin();
            const int32_t yMin = m_headTable->yMin();
            const int32_t maxWidth = m_headTable->xMax() - xMin;
            const int32_t maxHeight = m_headTable->yMax() - yMin;
            const int32_t lowx = xMin;
            const int32_t lowy = -(yMin + maxHeight);
            const int32_t highx = lowx + maxWidth;
            const int32_t highy = lowy + maxHeight;
            m_bbox.setSize(static_cast<float>(lowx), static_cast<float>(lowy), 0.f,
                           static_cast<float>(highx), static_cast<float>(highy), 0.f);  // invert
        }

      public:
        Metrics(const Metrics &) = delete;
        Metrics &operator=(const Metrics &) = delete;
        Metrics(Metrics &&) noexcept = default;
        Metrics &operator=(Metrics &&) noexcept = default;

        /// Creates an invalid Metrics instance, all accessors return their default value.
        constexpr Metrics() noexcept
        : m_headTable(nullptr), m_hheaTable(nullptr), m_unitsPerEM(0), m_unitsPerEM_inv(0.f) { }

        /**
         * Creates Metrics from the `head` and `hhea` tables.
         *
         * @param headTable the `head` table, must outlive this instance
         * @param hheaTable the `hhea` table, must outlive this instance
         */
        Metrics(const ot::table::HeadTable &headTable, const ot::table::HheaTable &hheaTable) noexcept
        : m_headTable(&headTable), m_hheaTable(&hheaTable),
          m_unitsPerEM(headTable.unitsPerEm()),
          m_unitsPerEM_inv(m_unitsPerEM > 0 ? 1.f / float(m_unitsPerEM) : 0.f) {
            computeBBox();
        }

        /// Returns true if both required tables are available.
        constexpr bool isValid() const noexcept { return nullptr != m_headTable && nullptr != m_hheaTable; }

        /**
         * Distance from baseline of highest ascender, a positive value.
         * @return ascent in font-units, sourced from `hhea` table.
         */
        constexpr int32_t ascentFU() const noexcept { return m_hheaTable ? m_hheaTable->ascender() : 0; }

        /**
         * Distance from baseline of highest ascender, a positive value.
         * @return ascent in font em-size [0..1], sourced from `hhea` table.
         */
        constexpr float ascent() const noexcept { return scale(ascentFU()); }

        /**
         * Distance from baseline of lowest descender, a negative value.
         * @return descent in font-units, sourced from `hhea` table.
         */
        constexpr int32_t descentFU() const noexcept { return m_hheaTable ? m_hheaTable->descender() : 0; }

        /**
         * Distance from baseline of lowest descender, a negative value.
         * @return descend in font em-size [0..1], sourced from `hhea` table.
         */
        constexpr float descent() const noexcept { return scale(descentFU()); }

        /**
         * Typographic line gap, a positive value.
         * @return line-gap in font-units, sourced from `hhea` table.
         */
        constexpr int32_t lineGapFU() const noexcept { return m_hheaTable ? m_hheaTable->lineGap() : 0; }

        /**
         * Typographic line gap, a positive value.
         * @return line-gap in font em-size [0..1], sourced from `hhea` table.
         */
        constexpr float lineGap() const noexcept { return scale(lineGapFU()); }

        /**
         * max(lsb + (xMax-xMin)), a positive value.
         * @return max-extend in font-units, sourced from `hhea` table.
         */
        constexpr int32_t maxExtendFU() const noexcept { return m_hheaTable ? m_hheaTable->xMaxExtent() : 0; }

        /**
         * max(lsb + (xMax-xMin)), a positive value.
         * @return max-extend in font em-size [0..1], sourced from `hhea` table.
         */
        constexpr float maxExtend() const noexcept { return scale(maxExtendFU()); }

        /**
         * Returns the font's units per EM from the `head` table. One em square covers one glyph.
         *
         * Promoted to `int32_t` to simplify geometric arithmetic, see `scale()`.
         */
        constexpr int32_t unitsPerEM() const noexcept { return m_unitsPerEM; }

        /// Inverse of `unitsPerEM()`, zero if `unitsPerEM()` is zero.
        constexpr float unitsPerEMInv() const noexcept { return m_unitsPerEM_inv; }

        /**
         * Returns fractional font em-size [0..1], i.e. funits divided by `unitsPerEM()`, i.e.
         * <pre>
         *    return funits / head.unitsPerEM;
         * </pre>
         * @param funits smallest font unit, where `unitsPerEM()` square covers whole glyph
         * @return fractional font em-size [0..1]
         */
        constexpr float scale(const int32_t funits) const noexcept { return float(funits) * m_unitsPerEM_inv; }

        /**
         * @param dest AABBox3f instance set to this metrics boundary in font-units
         * @return the given and set AABBox3f 'dest' in font units
         */
        constexpr jau::math::geom::AABBox3f &boundsFU(jau::math::geom::AABBox3f &dest) const noexcept {
            dest = m_bbox;
            return dest;
        }

        /**
         * @param dest AABBox3f instance set to this metrics boundary in font em-size [0..1]
         * @return the given and set AABBox3f 'dest' in font em-size [0..1]
         */
        jau::math::geom::AABBox3f &bounds(jau::math::geom::AABBox3f &dest) const noexcept {
            return dest.copy(m_bbox).scale2(m_unitsPerEM_inv);
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'Metrics'\n-------------");
            jau_append_string(sb, "\n    ascentFU:      %d", ascentFU());
            jau_append_string(sb, "\n    descentFU:     %d", descentFU());
            jau_append_string(sb, "\n    lineGapFU:     %d", lineGapFU());
            jau_append_string(sb, "\n    maxExtendFU:   %d", maxExtendFU());
            jau_append_string(sb, "\n    unitsPerEM:    %d", unitsPerEM());
            jau_append_string(sb, "\n    bbox:          %s", m_bbox.toString());
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const Metrics &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2

#endif  // JAU_FONT_TYPECAST_METRICS_HPP_
