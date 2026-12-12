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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GPOS_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GPOS_HPP_

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {
    /**
     * Glyph Positioning Table
     *
     * TODO: To be completed
     *
     * The GPOS table begins with a header that contains a version number
     * for the table. Two versions are defined:
     * - Version 1.0 contains offsets to three tables: ScriptList, FeatureList and LookupList.
     * - Version 1.1 also includes an offset to a FeatureVariations table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gpos
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class GposTableWIP final : public Table<GposTableWIP> {
      private:
        uint32_t m_version;                  ///< majorVersion.minorVersion, unsigned 16.16 fixed-point
        uint16_t m_scriptListOffset;         ///< Offset16 to ScriptList table, from beginning of GPOS table
        uint16_t m_featureListOffset;        ///< Offset16 to FeatureList table, from beginning of GPOS table
        uint16_t m_lookupListOffset;         ///< Offset16 to LookupList table, from beginning of GPOS table
        uint32_t m_featureVariationsOffset;  ///< Offset32 to FeatureVariations table, version 1.1+, may be NULL

      public:
        constexpr GposTableWIP() noexcept = default;

        GposTableWIP(GposTableWIP &&) noexcept = default;
        GposTableWIP &operator=(GposTableWIP &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            // GPOS Header: uint16 majorVersion, uint16 minorVersion
            if (!in.readU32(m_version) ||
                !in.readU16(m_scriptListOffset) ||
                !in.readU16(m_featureListOffset) ||
                !in.readU16(m_lookupListOffset))
            {
                invalidate();
                return false;
            }
            // GPOS Header version 1.1: additional Offset32 featureVariationsOffset (may be NULL)
            if ((m_version & 0xFFFFu) >= 1u) {
                if (!in.readU32(m_featureVariationsOffset)) {
                    invalidate();
                    return false;
                }
            }
            return setValid();
        }

      protected:
        constexpr void invalidate_impl() noexcept final {
            m_scriptListOffset = 0;
            m_featureListOffset = 0;
            m_lookupListOffset = 0;
            m_featureVariationsOffset = 0;
        }
      public:
        constexpr uint32_t type() const noexcept final { return GPOS; }

        float version() const noexcept { return fixed::floatValue(m_version); }
        constexpr uint16_t majorVersion() const noexcept { return m_version >> 16; }
        constexpr uint16_t minorVersion() const noexcept { return m_version & 0xFFFFu; }

        constexpr uint16_t scriptList() const noexcept { return m_scriptListOffset; }
        constexpr uint16_t featureList() const noexcept { return m_featureListOffset; }
        constexpr uint16_t lookupList() const noexcept { return m_lookupListOffset; }
        constexpr uint32_t featureVariations() const noexcept { return m_featureVariationsOffset; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'GPOS' Table - Glyph Positioning\n--------------------------------");
            jau_append_string(sb, "\n        'GPOS' version:  %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n        scriptList:      %u", m_scriptListOffset);
            jau_append_string(sb, "\n        featureList:     %u", m_featureListOffset);
            jau_append_string(sb, "\n        lookupList:      %u", m_lookupListOffset);
            if ((m_version & 0xFFFFu) >= 1u) {
                jau_append_string(sb, "\n        featureVariations: %u", m_featureVariationsOffset);
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GPOS_HPP_
