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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_COVERAGE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_COVERAGE_HPP_

#include <memory>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/range.hpp>
#include <jau/io/byte_stream.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Coverage sub-table
     *
     * The coverage table lists all glyph IDs assigned to a structure within
     * a GSUB/GPOS subtable. Format 1 uses a sorted array of glyph IDs,
     * format 2 uses range records.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#coverage-table
     */
    class Coverage {
      public:
        Coverage() noexcept = default;

        Coverage(const Coverage &) = default;
        Coverage &operator=(const Coverage &) = default;
        Coverage(Coverage &&) noexcept = default;
        Coverage &operator=(Coverage &&) noexcept = default;

        virtual ~Coverage() noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully.
        virtual bool isValid() const noexcept = 0;

        /// Returns the coverage table format, 1 or 2.
        virtual uint16_t format() const noexcept = 0;

        /**
         * @param glyphId The ID of the glyph to find.
         * @return The index of the glyph within the coverage, or misc::npos if the glyph can't be found.
         */
        virtual uint32_t findGlyph(const uint16_t glyphId) const noexcept = 0;

        /// Returns the list of glyph IDs covered by this table.
        virtual const std::vector<uint16_t> &glyphIds() const noexcept = 0;

        /**
         * Reads a Coverage table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @return the Coverage instance, or nullptr on unsupported format or read failure
         */
        static std::shared_ptr<Coverage> read(jau::io::ByteStream &in) noexcept;
    };

    /**
     * Coverage sub-table, Format 1
     *
     * Glyph IDs are stored in sorted order, one glyph ID per entry.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#coverage-format-1
     * @see Coverage
     */
    class CoverageFormat1 final : public Coverage {
      private:
        bool m_valid = false;
        uint16_t m_glyphCount;
        std::vector<uint16_t> m_glyphIds;

        void clear() noexcept {
            m_valid = false;
            m_glyphCount = 0;
            m_glyphIds.clear();
        }

      public:
        CoverageFormat1(const CoverageFormat1 &) = default;
        CoverageFormat1 &operator=(const CoverageFormat1 &) = default;
        CoverageFormat1(CoverageFormat1 &&) noexcept = default;
        CoverageFormat1 &operator=(CoverageFormat1 &&) noexcept = default;

        /**
         * Creates a CoverageFormat1 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CoverageFormat1(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_glyphCount)) {
                clear();
                return;
            }
            if (m_glyphCount > 0u) {
                const size_t count = m_glyphCount;
                if (!reserve_noexcept(count, m_glyphIds)) {
                    clear();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t glyphId;
                    if (!in.readU16(glyphId)) {
                        clear();
                        return;
                    }
                    m_glyphIds.push_back(glyphId);
                }
            }
            m_valid = true;
        }

        bool isValid() const noexcept override { return m_valid; }

        constexpr uint16_t format() const noexcept override { return 1; }

        uint32_t findGlyph(const uint16_t glyphId) const noexcept override {
            for (size_t i = 0; i < m_glyphIds.size(); ++i) {
                if (m_glyphIds[i] == glyphId) {
                    return static_cast<uint32_t>(i);
                }
            }
            return misc::npos;
        }

        constexpr const std::vector<uint16_t> &glyphIds() const noexcept override { return m_glyphIds; }
    };

    /**
     * Coverage sub-table, Format 2
     *
     * Glyph IDs are stored as ranges of contiguous glyph IDs, each range
     * mapped to a range of contiguous coverage indexes.
     * Coverage Index (GlyphID) = StartCoverageIndex + GlyphID - Start GlyphID
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#coverage-format-2
     * @see Coverage
     * @see RangeRecord
     */
    class CoverageFormat2 final : public Coverage {
      private:
        bool m_valid = false;
        uint16_t m_rangeCount;
        std::vector<RangeRecord> m_ranges;
        std::vector<uint16_t> m_glyphIds;  ///< Collected glyph IDs of all ranges, see glyphIds()

        void clear() noexcept {
            m_valid = false;
            m_rangeCount = 0;
            m_ranges.clear();
            m_glyphIds.clear();
        }

      public:
        CoverageFormat2(const CoverageFormat2 &) = default;
        CoverageFormat2 &operator=(const CoverageFormat2 &) = default;
        CoverageFormat2(CoverageFormat2 &&) noexcept = default;
        CoverageFormat2 &operator=(CoverageFormat2 &&) noexcept = default;

        /**
         * Creates a CoverageFormat2 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CoverageFormat2(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_rangeCount)) {
                clear();
                return;
            }
            if (m_rangeCount) {
                size_t glyphCount = 0;
                const size_t count = m_rangeCount;
                if (!reserve_noexcept(count, m_ranges)) {
                    clear();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    RangeRecord record(in);
                    if (!record.isValid()) {
                        clear();
                        return;
                    }
                    glyphCount += record.count();
                    m_ranges.push_back(record);
                }
                if (!reserve_noexcept(glyphCount, m_glyphIds)) {
                    clear();
                    return;
                }
                for (const RangeRecord &rec : m_ranges) {
                    for (uint16_t glyphId = rec.start(); glyphId <= rec.end(); ++glyphId) {
                        m_glyphIds.push_back(glyphId);
                    }
                }
            }
            m_valid = true;
        }

        bool isValid() const noexcept override { return m_valid; }

        constexpr uint16_t format() const noexcept override { return 2; }

        uint32_t findGlyph(const uint16_t glyphId) const noexcept override {
            for (const RangeRecord &rec : m_ranges) {
                const uint32_t n = rec.coverageIndex(glyphId);
                if (n != misc::npos) {
                    return n;
                }
            }
            return misc::npos;
        }

        constexpr const std::vector<RangeRecord> &ranges() const noexcept { return m_ranges; }

        constexpr const std::vector<uint16_t> &glyphIds() const noexcept override { return m_glyphIds; }
    };

    inline std::shared_ptr<Coverage> Coverage::read(jau::io::ByteStream &in) noexcept {
        uint16_t format;
        if (!in.readU16(format)) {
            return nullptr;
        }
        std::shared_ptr<Coverage> coverage = nullptr;
        if (1u == format) {
            std::shared_ptr<CoverageFormat1> c1 = nullptr;
            if (do_noexcept([&]() { c1 = std::make_shared<CoverageFormat1>(in); }) && c1->isValid()) {
                coverage = c1;
            }
        } else if (2u == format) {
            std::shared_ptr<CoverageFormat2> c2 = nullptr;
            if (do_noexcept([&]() { c2 = std::make_shared<CoverageFormat2>(in); }) && c2->isValid()) {
                coverage = c2;
            }
        }
        return coverage;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_COVERAGE_HPP_
