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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_VDMX_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_VDMX_HPP_

#include <string>
#include <vector>

#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * The Vertical Device Metrics table for TrueType outlines.
     *
     * This stores precomputed vertical device metrics,
     * providing glyph height information scaled to specific pixel sizes.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/vdmx
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class VdmxTable final : public Table<VdmxTable> {
      public:
        /// Single 'VDMX' ratio record: char-set id and x/y start/end ratios
        class Ratio : public Validity {
          private:
            uint8_t m_bCharSet;
            uint8_t m_xRatio;
            uint8_t m_yStartRatio;
            uint8_t m_yEndRatio;

          public:
            Ratio() noexcept = default;

            Ratio(const Ratio &) noexcept = default;
            Ratio &operator=(const Ratio &) noexcept = default;
            Ratio(Ratio &&) noexcept = default;
            Ratio &operator=(Ratio &&) noexcept = default;

            Ratio(jau::io::ByteStream &in) noexcept {
                if (4 == in.read(&m_bCharSet, 4)) {
                    setValid();
                }
                /**
                m_valid = in.readU8(m_bCharSet) &&
                          in.readU8(m_xRatio) &&
                          in.readU8(m_yStartRatio) &&
                          in.readU8(m_yEndRatio);
                */
            }

          public:
            jau::type_info classType() const noexcept final { return jau::make_ctti<Ratio>(); }

            constexpr uint8_t bCharSet() const noexcept { return m_bCharSet; }
            constexpr uint8_t xRatio() const noexcept { return m_xRatio; }
            constexpr uint8_t yStartRatio() const noexcept { return m_yStartRatio; }
            constexpr uint8_t yEndRatio() const noexcept { return m_yEndRatio; }
        };

        /// Single 'VDMX' height record: Y pel height with max and min Y extent
        class VTableRecord : public Validity<VTableRecord> {
          private:
            uint16_t m_yPelHeight;
            int16_t m_yMax;
            int16_t m_yMin;

          public:
            VTableRecord() noexcept = default;

            VTableRecord(const VTableRecord &) noexcept = default;
            VTableRecord &operator=(const VTableRecord &) noexcept = default;
            VTableRecord(VTableRecord &&) noexcept = default;
            VTableRecord &operator=(VTableRecord &&) noexcept = default;

            VTableRecord(jau::io::ByteStream &in) noexcept {
                if (in.readU16(m_yPelHeight) &&
                    in.readS16(m_yMax) &&
                    in.readS16(m_yMin)) {
                    setValid();
                }
            }

        public:
            constexpr uint16_t yPelHeight() const noexcept { return m_yPelHeight; }
            constexpr int16_t yMax() const noexcept { return m_yMax; }
            constexpr int16_t yMin() const noexcept { return m_yMin; }
        };

        /// Single 'VDMX' height record group: start/end Y pel height with per-height records
        class Group : public Validity {
          private:
            uint16_t m_recs;
            uint8_t m_startsz;
            uint8_t m_endsz;
            std::vector<VTableRecord> m_entry;

          public:
            Group() noexcept = default;

            Group(const Group &) = default;
            Group &operator=(const Group &) = default;
            Group(Group &&) noexcept = default;
            Group &operator=(Group &&) noexcept = default;

            Group(jau::io::ByteStream &in) noexcept {
                if (!in.readU16(m_recs) ||
                    !in.readU8(m_startsz) ||
                    !in.readU8(m_endsz))
                {
                    invalidate();
                    return;
                }
                if (m_recs > 0) {
                    const size_t recs = m_recs;
                    if (!reserve_noexcept(recs, m_entry)) {
                        invalidate();
                        return;
                    }
                    for (size_t i = 0; i < recs; ++i) {
                        VTableRecord record(in);
                        if (!record.isValid()) {
                            invalidate();
                            return;
                        }
                        m_entry.push_back(record);
                    }
                }
                setValid();
            }

          protected:
            void invalidate_impl() noexcept final {
                m_startsz = 0;
                m_endsz = 0;
                m_entry.clear();
            }
          public:
            constexpr uint16_t recs() const noexcept { return m_recs; }
            constexpr uint8_t startSZ() const noexcept { return m_startsz; }
            constexpr uint8_t endSZ() const noexcept { return m_endsz; }
            constexpr const std::vector<VTableRecord> &entry() const noexcept { return m_entry; }
            const VTableRecord &entry(const size_t i) const noexcept {
                static const VTableRecord emptyVTableRecord{};
                return i < m_entry.size() ? m_entry[i] : emptyVTableRecord;
            }
        };

      private:
        uint16_t m_version;
        uint16_t m_numRecs;
        uint16_t m_numRatios;
        std::vector<Ratio> m_ratRange;
        std::vector<uint16_t> m_offset;
        std::vector<Group> m_groups;

      public:
        constexpr VdmxTable() noexcept = default;

        VdmxTable(VdmxTable &&) noexcept = default;
        VdmxTable &operator=(VdmxTable &&) noexcept = default;

        /**
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version) ||
                !in.readU16(m_numRecs) ||
                !in.readU16(m_numRatios))
            {
                invalidate();
                return false;
            }
            if (m_numRatios > 0) {
                const size_t numRatios = m_numRatios;
                if (!reserve_noexcept(numRatios, m_ratRange)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numRatios; ++i) {
                    Ratio ratio(in);
                    if (!ratio.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_ratRange.push_back(ratio);
                }
            }
            if (m_numRatios > 0) {
                const size_t numRatios = m_numRatios;
                if (!resize_noexcept(numRatios, m_offset)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numRatios; ++i) {
                    if (!in.readU16(m_offset[i])) {
                        invalidate();
                        return false;
                    }
                }
            }
            if (m_numRecs > 0) {
                const size_t numRecs = m_numRecs;
                if (!reserve_noexcept(numRecs, m_groups)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numRecs; ++i) {
                    Group group(in);
                    if (!group.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_groups.push_back(std::move(group));
                }
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numRecs = 0;
            m_numRatios = 0;
            m_ratRange.clear();
            m_offset.clear();
            m_groups.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return VDMX; }

        constexpr uint16_t version() const noexcept { return m_version; }
        constexpr uint16_t numRecs() const noexcept { return m_numRecs; }
        constexpr uint16_t numRatios() const noexcept { return m_numRatios; }
        constexpr const std::vector<Ratio> &ratios() const noexcept { return m_ratRange; }
        constexpr const std::vector<uint16_t> &offset() const noexcept { return m_offset; }
        constexpr uint16_t offset(const size_t i) const noexcept {
            return i < m_offset.size() ? m_offset[i] : 0;
        }
        constexpr const std::vector<Group> &groups() const noexcept { return m_groups; }
        const Group &group(const size_t i) const noexcept {
            static const Group emptyGroup{};
            return i < m_groups.size() ? m_groups[i] : emptyGroup;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'VDMX' Table - Precomputed Vertical Device Metrics\n"
                                  "--------------------------------------------------\n");
            jau_append_string(sb, "  Version:                 %u\n", m_version);
            jau_append_string(sb, "  Number of Hgt Records:   %u\n", m_numRecs);
            jau_append_string(sb, "  Number of Ratio Records: %u\n", m_numRatios);
            for (size_t i = 0; i < m_ratRange.size(); ++i) {
                const Ratio &ratio = m_ratRange[i];
                jau_append_string(sb, "\n    Ratio Record #%u\n", uint32_t(i + 1));
                jau_append_string(sb, "\tCharSetId     %u\n", ratio.bCharSet());
                jau_append_string(sb, "\txRatio        %u\n", ratio.xRatio());
                jau_append_string(sb, "\tyStartRatio   %u\n", ratio.yStartRatio());
                jau_append_string(sb, "\tyEndRatio     %u\n", ratio.yEndRatio());
                jau_append_string(sb, "\tRecord Offset %u\n", m_offset[i]);
            }
            jau_append_string(sb, "\n   VDMX Height Record Groups\n"
                                  "   -------------------------\n");
            for (size_t i = 0; i < m_groups.size(); ++i) {
                const Group &group = m_groups[i];
                jau_append_string(sb, "   %u.   Number of Hgt Records  %u\n",
                                  uint32_t(i + 1), group.recs());
                jau_append_string(sb, "        Starting Y Pel Height  %u\n", group.startSZ());
                jau_append_string(sb, "        Ending Y Pel Height    %u\n", group.endSZ());
                const auto &entry = group.entry();
                const size_t recs = entry.size();
                for (size_t j = 0; j < recs; ++j) {
                    const VTableRecord &record = entry[j];
                    jau_append_string(sb, "\n            %u. Pel Height= %u\n",
                                      uint32_t(j + 1), record.yPelHeight());
                    jau_append_string(sb, "               yMax=       %d\n", record.yMax());
                    jau_append_string(sb, "               yMin=       %d\n", record.yMin());
                }
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_VDMX_HPP_
