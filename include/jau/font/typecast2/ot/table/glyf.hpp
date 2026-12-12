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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GLYF_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GLYF_HPP_

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/glyfdesc2.hpp>
#include <jau/font/typecast2/ot/table/loca.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/io/byte_stream.hpp>
#include <jau/string_util.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Glyph Data
     *
     * This table contains information that describes the glyphs in the font in the
     * TrueType outline format. Information regarding the rasterizer (scaler) refers
     * to the TrueType rasterizer.
     *
     * ## Table Organization
     *
     * The 'glyf' table is comprised of a list of glyph data blocks, each of which
     * provides the description for a single glyph. Glyphs are referenced by
     * identifiers (glyph IDs), which are sequential integers beginning at zero. The
     * total number of glyphs is specified by the numGlyphs field in the 'maxp'
     * table, see Maxp::numGlyphs(). The 'glyf' table does not include any overall
     * table header or records providing offsets to glyph data blocks. Rather, the
     * 'loca' table, see Loca, provides an array of offsets, indexed by glyph IDs,
     * which provide the location of each glyph data block within the 'glyf' table.
     * Note that the 'glyf' table must always be used in conjunction with the 'loca'
     * and 'maxp' tables. The size of each glyph data block is inferred from the
     * difference between two consecutive offsets in the 'loca' table (with one
     * extra offset provided to give the size of the last glyph data block). As a
     * result of the 'loca' format, glyph data blocks within the 'glyf' table must
     * be in glyph ID order.
     *
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/glyf
     */
    class GlyfTable final : public Table<GlyfTable> {
      private:
        std::vector<std::shared_ptr<GlyfDescript>> m_descript;  ///< Owns the glyph descriptions, nullptr for glyphs w/o outline

// FIXME CLONE
#if 0
      protected:
        GlyfTable(const GlyfTable &o) noexcept
        : Table<GlyfTable>(o, false) { }

        GlyfTable clone_table() final {
            GlyfTable t(*this); // partial
            if (!isValid()) {
                return t;
            }
            const size_t count = m_descript.size();
            t.m_descript.reserve(count);
            for (const std::shared_ptr<GlyfDescript> & s : m_descript) {
                t.m_descript.push_back(s->clone(&t));
            }
            setValid();
            return t;
        }
#endif

      public:
        constexpr GlyfTable() noexcept = default;

        GlyfTable(GlyfTable &&o) noexcept
        : BaseType(std::move(o)),
          m_descript(std::move(o.m_descript))
        {
            if (isValid()) {
                for (std::shared_ptr<GlyfDescript> & g : m_descript) {
                    g->rebind(this);
                }
            } else {
                invalidate();
            }
        }
        GlyfTable &operator=(GlyfTable &&o) noexcept {
            if (this == &o) {
                return *this;
            }
            BaseType::operator=(std::move(o));
            m_descript = std::move(o.m_descript);
            if (isValid()) {
                for (std::shared_ptr<GlyfDescript> & g : m_descript) {
                    if (g) {
                        g->rebind(this);
                    }
                }
            } else {
                invalidate();
            }
            return *this;
        }

        /**
         * Reads a Glyf.
         *
         * @param in byte-stream to read from, must be in big-endian mode
         * @param length the length of the table in bytes
         * @param maxp the corresponding Maxp table
         * @param loca the corresponding Loca table
         */
        bool read(jau::io::ByteStream &in, const uint32_t length, const MaxpTable &maxp, const LocaTable &loca) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_descript.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return GLYF; }

        /// Number of glyph descriptions, equal to numGlyphs().
        constexpr uint16_t size() const noexcept { return m_descript.size(); }

        /**
         * Number of glyphs.
         *
         * @see description(size_t)
         */
        constexpr uint16_t numGlyphs() const noexcept { return m_descript.size(); }

        /**
         * The glyph with the given index, nullptr if out of range or the glyph has no outline.
         *
         * @see numGlyphs()
         */
        const GlyfDescript *description(const uint16_t i) const noexcept {
            return i < m_descript.size() ? m_descript[i].get() : nullptr;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'glyf' Table - Glyph Data\n--------------------------");
            jau_append_string(sb, "\n  numGlyphs:        %zu", m_descript.size());
            return sb;
        }

        /// Writes full debug information, including all glyph descriptions, to the given stream.
        void dump(FILE *stream) const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "%s", toString());
            jau_append_string(sb, "\n");
            const size_t cnt = m_descript.size();
            for (size_t n = 0; n < cnt; ++n) {
                const std::shared_ptr<GlyfDescript> &glyph = m_descript[n];
                jau_append_string(sb, "    Glyph %zu: ", n);
                if (!glyph) {
                    jau_append_string(sb, "(none)");
                } else {
                    jau_append_string(sb, "\n%s\n", glyph->toString());
                }
                jau_append_string(sb, "\n");
            }
            fputs(sb.c_str(), stream);
        }
    };
}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GLYF_HPP_
