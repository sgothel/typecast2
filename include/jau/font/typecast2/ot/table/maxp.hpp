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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_MAXP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_MAXP_HPP_

#include <string>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Maximum Profile Table
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/maxp
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class MaxpTable final : public Table<MaxpTable> {
      private:
        uint32_t m_versionNumber;
        uint16_t m_numGlyphs;
        uint16_t m_maxPoints;
        uint16_t m_maxContours;
        uint16_t m_maxCompositePoints;
        uint16_t m_maxCompositeContours;
        uint16_t m_maxZones;
        uint16_t m_maxTwilightPoints;
        uint16_t m_maxStorage;
        uint16_t m_maxFunctionDefs;
        uint16_t m_maxInstructionDefs;
        uint16_t m_maxStackElements;
        uint16_t m_maxSizeOfInstructions;
        uint16_t m_maxComponentElements;
        uint16_t m_maxComponentDepth;

      public:
        constexpr MaxpTable() noexcept = default;

        MaxpTable &operator=(const MaxpTable &) noexcept = delete;
        MaxpTable(MaxpTable &&) noexcept = default;
        MaxpTable &operator=(MaxpTable &&) noexcept = default;

        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_versionNumber)) {
                invalidate();
                return false;
            }
            // CFF fonts use version 0.5, TrueType fonts use version 1.0
            if (m_versionNumber == 0x00005000u) {
                if (!in.readU16(m_numGlyphs)) {
                    invalidate();
                    return false;
                }
            } else if (m_versionNumber == 0x00010000u) {
                if (!in.readU16(m_numGlyphs) ||
                    !in.readU16(m_maxPoints) ||
                    !in.readU16(m_maxContours) ||
                    !in.readU16(m_maxCompositePoints) ||
                    !in.readU16(m_maxCompositeContours) ||
                    !in.readU16(m_maxZones) ||
                    !in.readU16(m_maxTwilightPoints) ||
                    !in.readU16(m_maxStorage) ||
                    !in.readU16(m_maxFunctionDefs) ||
                    !in.readU16(m_maxInstructionDefs) ||
                    !in.readU16(m_maxStackElements) ||
                    !in.readU16(m_maxSizeOfInstructions) ||
                    !in.readU16(m_maxComponentElements) ||
                    !in.readU16(m_maxComponentDepth))
                {
                    invalidate();
                    return false;
                }
            } else {
                invalidate();
                return false; // unknown version
            }
            return setValid();
        }

      public:
        constexpr uint32_t type() const noexcept override { return MAXP; }

        float versionNumber() const noexcept { return fixed::floatValue(m_versionNumber); }

        constexpr uint16_t numGlyphs() const noexcept { return m_numGlyphs; }
        constexpr uint16_t maxPoints() const noexcept { return m_maxPoints; }
        constexpr uint16_t maxContours() const noexcept { return m_maxContours; }
        constexpr uint16_t maxCompositePoints() const noexcept { return m_maxCompositePoints; }
        constexpr uint16_t maxCompositeContours() const noexcept { return m_maxCompositeContours; }
        constexpr uint16_t maxZones() const noexcept { return m_maxZones; }
        constexpr uint16_t maxTwilightPoints() const noexcept { return m_maxTwilightPoints; }
        constexpr uint16_t maxStorage() const noexcept { return m_maxStorage; }
        constexpr uint16_t maxFunctionDefs() const noexcept { return m_maxFunctionDefs; }
        constexpr uint16_t maxInstructionDefs() const noexcept { return m_maxInstructionDefs; }
        constexpr uint16_t maxStackElements() const noexcept { return m_maxStackElements; }
        constexpr uint16_t maxSizeOfInstructions() const noexcept { return m_maxSizeOfInstructions; }
        constexpr uint16_t maxComponentElements() const noexcept { return m_maxComponentElements; }
        constexpr uint16_t maxComponentDepth() const noexcept { return m_maxComponentDepth; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'maxp' Table - Maximum Profile\n------------------------------");
            jau_append_string(sb, "\n        'maxp' version:         %f", fixed::floatValue(m_versionNumber));
            jau_append_string(sb, "\n        numGlyphs:              %u", m_numGlyphs);
            if (m_versionNumber == 0x00010000u) {
                jau_append_string(sb, "\n        maxPoints:              %u", m_maxPoints);
                jau_append_string(sb, "\n        maxContours:            %u", m_maxContours);
                jau_append_string(sb, "\n        maxCompositePoints:     %u", m_maxCompositePoints);
                jau_append_string(sb, "\n        maxCompositeContours:   %u", m_maxCompositeContours);
                jau_append_string(sb, "\n        maxZones:               %u", m_maxZones);
                jau_append_string(sb, "\n        maxTwilightPoints:      %u", m_maxTwilightPoints);
                jau_append_string(sb, "\n        maxStorage:             %u", m_maxStorage);
                jau_append_string(sb, "\n        maxFunctionDefs:        %u", m_maxFunctionDefs);
                jau_append_string(sb, "\n        maxInstructionDefs:     %u", m_maxInstructionDefs);
                jau_append_string(sb, "\n        maxStackElements:       %u", m_maxStackElements);
                jau_append_string(sb, "\n        maxSizeOfInstructions:  %u", m_maxSizeOfInstructions);
                jau_append_string(sb, "\n        maxComponentElements:   %u", m_maxComponentElements);
                jau_append_string(sb, "\n        maxComponentDepth:      %u", m_maxComponentDepth);
            } else {
                jau_append_string(sb, "\n");
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_MAXP_HPP_
