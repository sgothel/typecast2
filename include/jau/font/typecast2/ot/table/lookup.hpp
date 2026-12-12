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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LOOKUP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LOOKUP_HPP_

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/functional.hpp>
#include <jau/font/typecast2/ot/table/feature.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/lookupsub.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Factory function type for creating LookupSubtable instances.
     *
     * The factory is responsible for positioning the byte-stream at the given absolute
     * offset, e.g. via ByteStream::seek(), and returns a shared-pointer to the created subtable, or nullptr on failure.
     */
    using LookupSubtableFactory = jau::function<std::shared_ptr<LookupSubtable>(const uint16_t type, jau::io::ByteStream &in, const size_t offset)>;

    /**
     * Lookup table of the 'GSUB'/'GPOS' LookupList table
     *
     * A lookup table contains the lookup type, the lookup flag and an array
     * of offsets to the corresponding subtables.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gpos
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see LookupSubtableFactory
     * @see LookupSubtable
     */
    class Lookup final {
      public:
        // LookupFlag bit enumeration
        static constexpr uint16_t IGNORE_BASE_GLYPHS = 0x0002u;     ///< Ignore attachment to base glyphs
        static constexpr uint16_t IGNORE_BASE_LIGATURES = 0x0004u;  ///< Ignore attachment to base ligatures
        static constexpr uint16_t IGNORE_BASE_MARKS = 0x0008u;      ///< Ignore attachment to base marks
        static constexpr uint16_t MARK_ATTACHMENT_TYPE = 0xFF00u;   ///< Mark attachment type, bits 8-15

      private:
        bool m_valid = false;
        uint16_t m_type;                                           ///< Lookup type, see GSUB/GPOS subtable formats
        uint16_t m_flag;                                           ///< Lookup flags, @see IGNORE_BASE_GLYPHS et al.
        uint16_t m_subTableCount;                                  ///< Number of subtable offsets in this table
        std::vector<uint16_t> m_subTableOffsets;                   ///< Offset16 array to subtables, from beginning of Lookup table
        std::vector<std::shared_ptr<LookupSubtable>> m_subTables;  ///< Subtables created via factory

        void clear() noexcept {
            m_valid = false;
            m_type = 0;
            m_flag = 0;
            m_subTableCount = 0;
            m_subTableOffsets.clear();
            m_subTables.clear();
        }

      public:
        /**
         * Creates a Lookup from binary encoding.
         *
         * The byte-stream must cover the complete 'GSUB'/'GPOS' table, the
         * offset is relative to the beginning of that table. The factory must
         * not be empty, subtable creation failure invalidates the Lookup.
         *
         * @param factory subtable factory, positions the stream at the absolute offset itself
         * @param in byte-stream covering the complete layout table, must be in big-endian mode
         * @param offset offset to Lookup table, from beginning of layout table
         */
        Lookup(const LookupSubtableFactory &factory, jau::io::ByteStream &in, const size_t offset) noexcept {
            // Ensure we're in the right place
            if (in.seek(offset) != offset) {
                clear();
                return;
            }

            // Start reading
            if (!in.readU16(m_type) ||
                !in.readU16(m_flag) ||
                !in.readU16(m_subTableCount))
            {
                clear();
                return;
            }
            if (m_subTableCount > 0u) {
                const size_t count = m_subTableCount;
                if(!reserve_noexcept(count, m_subTableOffsets, m_subTables)) {
                    clear();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t subTableOffset;
                    if (!in.readU16(subTableOffset)) {
                        clear();
                        return;
                    }
                    m_subTableOffsets.push_back(subTableOffset);
                }
            }

            // Read the subtables via the factory
            if (m_subTableCount > 0u) {
                if (!factory) {
                    clear();
                    return;
                } else {
                    const size_t count = m_subTableCount;
                    for (size_t i = 0; i < count; ++i) {
                        const size_t subTableOffset = offset + m_subTableOffsets[i];
                        std::shared_ptr<LookupSubtable> subTable = factory(m_type, in, subTableOffset);
                        if (nullptr == subTable) {
                            clear();
                            return;
                        }
                        m_subTables.push_back(std::move(subTable));
                    }
                }
            }
            m_valid = true;
        }

        Lookup(const Lookup &) = default;
        Lookup &operator=(const Lookup &) = default;
        Lookup(Lookup &&) noexcept = default;
        Lookup &operator=(Lookup &&) noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// Lookup type, see GSUB/GPOS subtable formats.
        constexpr uint16_t type() const noexcept { return m_type; }

        /// Lookup flags, @see IGNORE_BASE_GLYPHS et al.
        constexpr uint16_t flag() const noexcept { return m_flag; }

        /// Number of subtable offsets in this table.
        constexpr uint16_t subTableCount() const noexcept { return m_subTableCount; }

        /// Offset16 array to subtables, from beginning of Lookup table.
        constexpr const std::vector<uint16_t> &subTableOffsets() const noexcept { return m_subTableOffsets; }

        /// Subtables created via factory.
        constexpr const std::vector<std::shared_ptr<LookupSubtable>> &subTables() const noexcept { return m_subTables; }

        /// Returns the i-th subtable offset, 0 if out of range.
        constexpr uint16_t subTableOffset(const size_t i) const noexcept {
            return i < m_subTableOffsets.size() ? m_subTableOffsets[i] : 0u;
        }

        /// Returns the i-th subtable, nullptr if out of range.
        const LookupSubtable *subtable(const size_t i) const noexcept {
            return i < m_subTables.size() ? m_subTables[i].get() : nullptr;
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Lookup Type:       %u", m_type);
            jau_append_string(sb, "\n             Lookup Flag:         0x%x", m_flag);
            jau_append_string(sb, "\n             SubTable Count:      %u", m_subTableCount);
            for (uint16_t m_subTableOffset : m_subTableOffsets) {
                jau_append_string(sb, "\n             SubTable Offset:    %u", m_subTableOffset);
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const Lookup &v) {
        out << v.toString();
        return out;
    }

    /**
     * LookupList table of the 'GSUB'/'GPOS' table
     *
     * The LookupList table stores the list of lookups and their corresponding
     * Lookup tables, referenced by Offset16 arrays.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see LookupSubtableFactory
     * @see Lookup
     */
    class LookupList final {
      private:
        bool m_valid = false;
        uint16_t m_lookupCount;                 ///< Number of Lookup tables
        std::vector<uint16_t> m_lookupOffsets;  ///< Offset16 array to Lookup tables, from beginning of LookupList table
        std::vector<Lookup> m_lookups;

      public:
        /// Dummy default ctor
        LookupList() noexcept = default;

        LookupList(const LookupList &) = default;
        LookupList &operator=(const LookupList &) = default;
        LookupList(LookupList &&) noexcept = default;
        LookupList &operator=(LookupList &&) noexcept = default;

        void clear() noexcept {
            m_valid = false;
            m_lookupCount = 0;
            m_lookups.clear();
        }

        /**
         * Reads a LookupList from binary encoding.
         *
         * The byte-stream must cover the complete 'GSUB'/'GPOS' table, the
         * offset is relative to the beginning of that table. The factory must
         * not be empty, subtable creation failure invalidates the LookupList.
         *
         * @param factory subtable factory, positions the stream at the absolute offset itself
         * @param in byte-stream covering the complete layout table, must be in big-endian mode
         * @param offset offset to LookupList table, from beginning of layout table
         */
        bool read(const LookupSubtableFactory &factory, jau::io::ByteStream &in, const size_t offset) noexcept {
            clear();

            // Ensure we're in the right place
            if (in.seek(offset) != offset) {
                clear();
                return false;
            }

            // Start reading
            if (!in.readU16(m_lookupCount)) {
                clear();
                return false;
            }
            if (m_lookupCount > 0u) {
                const size_t count = m_lookupCount;
                if(!reserve_noexcept(count, m_lookupOffsets)) {
                    clear();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t lookupOffset;
                    if (!in.readU16(lookupOffset)) {
                        clear();
                        return false;
                    }
                    m_lookupOffsets.push_back(lookupOffset);
                }
            }
            if (m_lookupCount > 0u) {
                const size_t count = m_lookupCount;
                if(!reserve_noexcept(count, m_lookups)) {
                    clear();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    const size_t lookupOffset = offset + m_lookupOffsets[i];
                    if (in.seek(lookupOffset) != lookupOffset) {
                        clear();
                        return false;
                    }
                    Lookup lookup(factory, in, lookupOffset);
                    if (!lookup.isValid()) {
                        clear();
                        return false;
                    }
                    m_lookups.push_back(std::move(lookup));
                }
            }
            m_valid = true;
            return true;
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// Number of Lookup tables.
        constexpr uint16_t lookupCount() const noexcept { return m_lookupCount; }

        /// Offset16 array to Lookup tables, from beginning of LookupList table.
        constexpr const std::vector<uint16_t> &lookupOffsets() const noexcept { return m_lookupOffsets; }

        /// Returns the i-th lookup offset, 0 if out of range.
        constexpr uint16_t lookupOffset(const size_t i) const noexcept {
            return i < m_lookupOffsets.size() ? m_lookupOffsets[i] : 0u;
        }

        /// Returns the i-th Lookup table, nullptr if out of range.
        const Lookup *lookup(const size_t i) const noexcept {
            return i < m_lookups.size() ? &m_lookups[i] : nullptr;
        }

        /**
         * Returns the Lookup table of the given Feature at the given index.
         *
         * The Feature's lookup list index array maps the index to the
         * corresponding Lookup table of this list.
         *
         * @see Feature::lookupCount()
         * @see Feature::lookupListIndex()
         */
        const Lookup *lookup(const Feature &feature, const size_t index) const noexcept {
            if (index < feature.lookupCount()) {
                const size_t i = feature.lookupListIndex(index);
                return i < m_lookups.size() ? &m_lookups[i] : nullptr;
            }
            return nullptr;
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Lookup Count:      %u", m_lookupCount);
            jau_append_string(sb, "\n             Lookup Offsets:");
            for (uint16_t m_lookupOffset : m_lookupOffsets) {
                jau_append_string(sb, "\n             Lookup Offset:     %u", m_lookupOffset);
            }
            for (size_t i = 0; i < m_lookups.size(); ++i) {
                jau_append_string(sb, "\n\n             Lookup %u\n%s", uint32_t(i), m_lookups[i].toString());
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const LookupList &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LOOKUP_HPP_
