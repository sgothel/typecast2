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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESC_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESC_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/glyfcompdesccomp.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc2.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot::table {

    class GlyfTable;  // forward declaration, see 'glyf' table

    /**
     * Glyph description for composite glyphs.  Composite glyphs are made up of one
     * or more simple glyphs, usually with some sort of transformation applied to
     * each.
     */
    class GlyfCompositeDescript final : public GlyfDescript {
      private:
        std::vector<GlyfCompositeComp> m_components;

// FIXME CLONE
#if 0
      protected:
        std::shared_ptr<GlyfDescript> clone_sub() final { return std::make_shared<GlyfCompositeDescript>(*this); }
#endif

      public:
        GlyfCompositeDescript() noexcept = default;

        GlyfCompositeDescript(const GlyfCompositeDescript &) = delete;
        GlyfCompositeDescript &operator=(const GlyfCompositeDescript &) = delete;

        GlyfCompositeDescript(GlyfCompositeDescript &&) noexcept = default;
        GlyfCompositeDescript &operator=(GlyfCompositeDescript &&) noexcept = default;

        /**
         * Creates a GlyfCompositeDescript from the given reader.
         *
         * A composite glyph starts with two uint16 values ("flags" and
         * "glyphIndex," i.e. the index of the first contour in this composite
         * glyph); the data then varies according to "flags").
         *
         * @param parentTable See parentTable().
         * @param glyphIndex See glyphIndex().
         * @param di byte-stream, must be in big-endian mode
         */
        GlyfCompositeDescript(GlyfTable *const parentTable, const uint16_t glyphIndex, jau::io::ByteStream &di) noexcept;

      protected:
        void invalidate_impl() noexcept override {
            m_components.clear();
            GlyfDescript::invalidate_impl();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<GlyfCompositeDescript>(); }

        constexpr int32_t numberOfContours() const noexcept override { return -1; }

        uint16_t endPtOfContours(const uint16_t contour) const noexcept override {
            const GlyfCompositeComp *const c = compositeCompEndPt(contour);
            if (nullptr != c) {
                const GlyfDescript *const gd = referencedGlyph(*c);
                if (nullptr != gd) {
                    return static_cast<uint16_t>(gd->endPtOfContours(contour - c->firstContour()) + c->firstIndex());
                }
            }
            return 0;
        }

        uint8_t flags(const uint16_t i) const noexcept override {
            const GlyfCompositeComp *const c = compositeComp(i);
            if (nullptr != c) {
                const GlyfDescript *const gd = referencedGlyph(*c);
                if (nullptr != gd) {
                    return gd->flags(i - c->firstIndex());
                }
            }
            return 0;
        }

        int16_t xCoordinate(const uint16_t i) const noexcept override {
            const GlyfCompositeComp *const c = compositeComp(i);
            if (nullptr != c) {
                const GlyfDescript *const gd = referencedGlyph(*c);
                if (nullptr != gd) {
                    const size_t n = i - c->firstIndex();
                    const int32_t x = gd->xCoordinate(n);
                    const int32_t y = gd->yCoordinate(n);
                    return c->transformX(x, y);
                }
            }
            return 0;
        }

        int16_t yCoordinate(const uint16_t i) const noexcept override {
            const GlyfCompositeComp *const c = compositeComp(i);
            if (nullptr != c) {
                const GlyfDescript *const gd = referencedGlyph(*c);
                if (nullptr != gd) {
                    const size_t n = i - c->firstIndex();
                    const int32_t x = gd->xCoordinate(n);
                    const int32_t y = gd->yCoordinate(n);
                    return c->transformY(x, y);
                }
            }
            return 0;
        }

        constexpr bool isComposite() const noexcept override { return true; }

        uint16_t pointCount() const noexcept override {
            if (m_components.empty()) {
                return 0;
            }
            const GlyfCompositeComp &last = lastComponent();
            const GlyfDescript *const gd = referencedGlyph(last);
            if (nullptr != gd) {
                return last.firstIndex() + gd->pointCount();
                // FIXME gd is buggy
                // FIXME this->parentTable is buggy
                // last OK
            }
            return 0;
        }

        uint16_t contourCount() const noexcept override {
            if (m_components.empty()) {
                return 0;
            }
            const GlyfCompositeComp &last = lastComponent();
            const GlyfDescript *const lastD = referencedGlyph(last);
            return last.firstContour() + (nullptr != lastD ? lastD->contourCount() : 0);
        }

        /**
         * The number of GlyfCompositeComp in this GlyfCompositeDescript.
         *
         * @see component(size_t)
         */
        constexpr size_t componentCount() const noexcept { return m_components.size(); }

        /**
         * The GlyfCompositeComp with the given index, or nullptr if out of range.
         *
         * @see componentCount()
         */
        const GlyfCompositeComp *component(const size_t i) const noexcept {
            return i < m_components.size() ? &m_components[i] : nullptr;
        }

        /// The first point index of the component with the given index, or -1 if out of range.
        int32_t componentIndex(const size_t i) const noexcept {
            return i < m_components.size() ? m_components[i].firstIndex() : -1;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "        Composite Glyph\n");
            jau_append_string(sb, "        ---------------\n");
            jau_append_string(sb, "%s", GlyfDescript::toString());
            jau_append_string(sb, "\n\n");
            const size_t n = m_components.size();
            for (size_t i = 0; i < n; ++i) {
                const GlyfCompositeComp &comp = m_components[i];
                jau_append_string(sb, "        Component\n");
                jau_append_string(sb, "        ---------\n");
                jau_append_string(sb, "%s", comp.toString());
                jau_append_string(sb, "\n\n");
            }
            return sb;
        }

      private:
        const GlyfDescript *referencedGlyph(const GlyfCompositeComp &c) const noexcept;

        const GlyfCompositeComp &lastComponent() const noexcept {
            return m_components.back();
        }

        const GlyfCompositeComp *compositeComp(const uint16_t i) const noexcept {
            const size_t n = m_components.size();
            for (size_t j = 0; j < n; ++j) {
                const GlyfCompositeComp &c = m_components[j];
                const GlyfDescript *const gd = referencedGlyph(c);
                if (nullptr != gd) {
                    if (c.firstIndex() <= i &&
                        i < c.firstIndex() + gd->pointCount()) {
                        return &c;
                    }
                }
            }
            return nullptr;
        }

        const GlyfCompositeComp *compositeCompEndPt(const uint16_t i) const noexcept {
            const size_t n = m_components.size();
            for (size_t j = 0; j < n; ++j) {
                const GlyfCompositeComp &c = m_components[j];
                const GlyfDescript *const gd = referencedGlyph(c);
                if (nullptr != gd) {
                    if (c.firstContour() <= i &&
                        i < c.firstContour() + gd->contourCount()) {
                        return &c;
                    }
                }
            }
            return nullptr;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYFCOMPDESC_HPP_
