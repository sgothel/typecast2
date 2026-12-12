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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GSUB_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GSUB_HPP_

#include <string_view>

#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/script.hpp>
#include <jau/font/typecast2/ot/table/feature.hpp>
#include <jau/font/typecast2/ot/table/lookupsub.hpp>
#include <jau/font/typecast2/ot/table/lookup.hpp>
#include <jau/font/typecast2/ot/table/singlesubst.hpp>
#include <jau/font/typecast2/ot/table/ligature.hpp>

namespace jau::font::typecast2::ot::table {
    /**
     * Glyph Substitution Table
     *
     * TODO: To be completed - Work in Progress (WIP)
     *
     * The GSUB table begins with a header that contains a version number
     * for the table. Version 1.0 contains offsets to three tables:
     * ScriptList, FeatureList and LookupList.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class GsubTableWIP final : public Table<GsubTableWIP> {
      private:
        uint32_t m_version;            ///< majorVersion.minorVersion, unsigned 16.16 fixed-point
        uint16_t m_scriptListOffset;   ///< Offset16 to ScriptList table, from beginning of GSUB table
        uint16_t m_featureListOffset;  ///< Offset16 to FeatureList table, from beginning of GSUB table
        uint16_t m_lookupListOffset;   ///< Offset16 to LookupList table, from beginning of GSUB table
        ScriptList m_scriptList;
        FeatureList m_featureList;
        LookupList m_lookupList;

      public:
        constexpr GsubTableWIP() noexcept = default;

        GsubTableWIP(GsubTableWIP &&) noexcept = default;
        GsubTableWIP &operator=(GsubTableWIP &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in, uint32_t length) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            // GSUB Header
            if (!in.readU32(m_version) ||
                !in.readU16(m_scriptListOffset) ||
                !in.readU16(m_featureListOffset) ||
                !in.readU16(m_lookupListOffset))
            {
                invalidate();
                return false;
            }
            io::secure_vector<uint8_t> buffer;
            if (!resize_noexcept(length, buffer) || length != in.read(buffer.data(), length)) {
                invalidate();
                return false;
            }
            jau::io::ByteStream_SecMemory dis(std::move(buffer), jau::io::iomode_t::read, lb_endian_t::big);

            // Script List
            if (!m_scriptList.read(dis, m_scriptListOffset)) {
                invalidate();
                return false;
            }
            // Feature List
            if (!m_featureList.read(dis, m_featureListOffset)) {
                invalidate();
                return false;
            }
            // Lookup List
            if (!m_lookupList.read(jau::bind_free(&GsubTableWIP::read), dis, m_lookupListOffset)) {
                invalidate();
                return false;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_scriptListOffset = 0;
            m_featureListOffset = 0;
            m_lookupListOffset = 0;
            m_scriptList.clear();
            m_featureList.invalidated();
            m_lookupList.clear();
        }

      public:
        constexpr uint32_t type() const noexcept final { return GSUB; }

        float version() const noexcept { return fixed::floatValue(m_version); }
        constexpr uint16_t majorVersion() const noexcept { return m_version >> 16; }
        constexpr uint16_t minorVersion() const noexcept { return m_version & 0xFFFFu; }

        constexpr uint16_t scriptList() const noexcept { return m_scriptListOffset; }
        constexpr uint16_t featureList() const noexcept { return m_featureListOffset; }
        constexpr uint16_t lookupList() const noexcept { return m_lookupListOffset; }

        /**
         * 1 - Single - Replace one glyph with one glyph
         * 2 - Multiple - Replace one glyph with more than one glyph
         * 3 - Alternate - Replace one glyph with one of many glyphs
         * 4 - Ligature - Replace multiple glyphs with one glyph
         * 5 - Context - Replace one or more glyphs in context
         * 6 - Chaining - Context Replace one or more glyphs in chained context
         */
        static std::shared_ptr<LookupSubtable> read(const uint32_t type, jau::io::ByteStream &in, const size_t offset) noexcept {
            (void)in;
            (void)offset;
            std::shared_ptr<LookupSubtable> s = nullptr;
            switch (type) {
                case 1:
                    s = SingleSubst::read(in, offset);
                    break;
                case 2:
                    // s = MultipleSubst::read(in, offset);
                    break;
                case 3:
                    // s = AlternateSubst::read(in, offset);
                    break;
                case 4:
                    s = LigatureSubst::read(in, offset);
                    break;
                case 5:
                    // s = ContextSubst::read(in, offset);
                    break;
                case 6:
                    // s = ChainingSubst::read(in, offset);
                    break;
                default:
                    s = nullptr;
                    break;
            }
            return s;
        }

        /**
         * @see #read
         */
        static constexpr std::string_view lookupTypeAsString(const uint32_t type) noexcept {
            switch (type) {
                case 1: return "Single";
                case 2: return "Multiple";
                case 3: return "Alternate";
                case 4: return "Ligature";
                case 5: return "Context";
                case 6: return "Chaining";
                default: return "Unknown";
            }
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'GSUB' Table - Glyph Substitution\n--------------------------------");
            jau_append_string(sb, "\n        'GSUB' version:  %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n        scriptList:      %u", m_scriptListOffset);
            jau_append_string(sb, "\n        featureList:     %u", m_featureListOffset);
            jau_append_string(sb, "\n        lookupList:      %u", m_lookupListOffset);
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GSUB_HPP_
