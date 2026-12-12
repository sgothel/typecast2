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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_GASP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_GASP_HPP_

#include <string>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    class GaspTable;

    /**
     * Single range record of the 'gasp' table
     *
     * A single record of the 'gasp' table, defining the grid-fitting and
     * scan-conversion behavior for PPEM values up to and including rangeMaxPPEM.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gasp
     * @see Gasp
     */
    class GaspRange final {
      private:
        static constexpr uint16_t GASP_GRIDFIT = 0x0001u;  ///< Bit 0: optimize for grid fidelity
        static constexpr uint16_t GASP_DOGRAY = 0x0002u;   ///< Bit 1: use grayscale anti-aliasing

        bool m_valid = false;
        uint16_t m_rangeMaxPPEM;
        uint16_t m_rangeGaspBehavior;

      public:
        GaspRange() noexcept = default;

        GaspRange(const GaspRange &) noexcept = default;
        GaspRange &operator=(const GaspRange &) noexcept = default;
        GaspRange(GaspRange &&) noexcept = default;
        GaspRange &operator=(GaspRange &&) noexcept = default;

        /**
         * Creates a GaspRange from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        GaspRange(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU16(m_rangeMaxPPEM) &&
                      in.readU16(m_rangeGaspBehavior);
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        constexpr uint16_t rangeMaxPPEM() const noexcept { return m_rangeMaxPPEM; }
        constexpr uint16_t rangeGaspBehavior() const noexcept { return m_rangeGaspBehavior; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "  rangeMaxPPEM:        %u\n", m_rangeMaxPPEM);
            jau_append_string(sb, "  rangeGaspBehavior:   0x%x", m_rangeGaspBehavior);
            if ((m_rangeGaspBehavior & GASP_GRIDFIT) != 0u) {
                jau_append_string(sb, "- GASP_GRIDFIT ");
            }
            if ((m_rangeGaspBehavior & GASP_DOGRAY) != 0u) {
                jau_append_string(sb, "- GASP_DOGRAY");
            }
            return sb;
        }
    };

    /**
     * Gasp Table - Grid-fitting And Scan-conversion Procedure
     *
     * Records which grid-fitting and scan-conversion procedures to be used
     * are to be executed for different pixel sizes.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gasp
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class GaspTable : public Table<GaspTable> {
      private:
        uint16_t m_version;
        uint16_t m_numRanges;
        std::vector<GaspRange> m_ranges;

      public:
        constexpr GaspTable() noexcept = default;

        GaspTable(GaspTable &&) noexcept = default;
        GaspTable &operator=(GaspTable &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            invalidate("read");
            if (in.byteOrder() != jau::lb_endian_t::big) {
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_numRanges))
            {
                return false;
            }
            if (m_numRanges > 0u) {
                const size_t numRanges = m_numRanges;
                if(!reserve_noexcept(numRanges, m_ranges)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numRanges; ++i) {
                    m_ranges.emplace_back(in);
                    if (!m_ranges.back().isValid()) {
                        invalidate();
                        return false;
                    }
                }
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numRanges = 0;
            m_ranges.clear();
        }
      public:
        constexpr uint32_t type() const noexcept override { return GASP; }

        constexpr uint16_t version() const noexcept { return m_version; }
        constexpr uint16_t numberOfRanges() const noexcept { return m_numRanges; }
        constexpr const std::vector<GaspRange> &ranges() const noexcept { return m_ranges; }
        const GaspRange &range(const size_t i) const noexcept {
            static const GaspRange emptyGaspRange{};
            return i < m_ranges.size() ? m_ranges[i] : emptyGaspRange;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'gasp' Table - Grid-fitting And Scan-conversion Procedure\n---------------------------------------------------------");
            jau_append_string(sb, "\n  'gasp' version:      %u", m_version);
            jau_append_string(sb, "\n  numRanges:           %u", m_numRanges);
            for (size_t i = 0; i < m_ranges.size(); ++i) {
                jau_append_string(sb, "\n\n  gasp Range %u\n%s", uint32_t(i), m_ranges[i].toString());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_GASP_HPP_
