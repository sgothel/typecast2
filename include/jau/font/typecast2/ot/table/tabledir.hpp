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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_TABLEDIR_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_TABLEDIR_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/fixed.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Table Directory
     *
     * The table directory precedes all font data. It contains the list of all
     * tables within the font resource, each with its checksum, file offset and length.
     *
     * Note that the table directory entries are not necessarily sorted by tag,
     * but the entries themselves are required to be sorted by offset.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class TableDirectory final : public Validity<TableDirectory> {
      public:
        /**
         * Single table directory entry
         *
         * @see TableDirectory
         */
        class Entry final : public Validity<Entry>{
          private:
            uint32_t m_tag;  ///< Table tag as four-character code, e.g. Table::head
            uint32_t m_checksum;
            uint32_t m_offset;
            uint32_t m_length;

          public:
            Entry() noexcept = default;

            Entry(const Entry &) noexcept = default;
            Entry &operator=(const Entry &) noexcept = default;
            Entry(Entry &&) noexcept = default;
            Entry &operator=(Entry &&) noexcept = default;

            /**
             * Creates a table directory entry from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            Entry(jau::io::ByteStream &in) noexcept {
                if (in.readU32Raw(m_tag) &&
                    in.readU32(m_checksum) &&
                    in.readU32(m_offset) &&
                    in.readU32(m_length)) {
                    setValid();
                }
            }

            /// Table tag as four-character code, e.g. Table::head
            constexpr uint32_t tag() const noexcept { return m_tag; }

            constexpr uint32_t checksum() const noexcept { return m_checksum; }

            /// Offset of the table relative to the start of the font resource.
            constexpr uint32_t offset() const noexcept { return m_offset; }

            /// Length of the table in bytes.
            constexpr uint32_t length() const noexcept { return m_length; }

            /**
             * Converts the table tag back to its four-character string representation.
             *
             * @see misc::toStringTag()
             */
            std::string tagAsString() const noexcept { return misc::toStringTag(m_tag); }

            std::string toString() const noexcept final {
                std::string sb;
                jau::reserve_string(sb, 64 + 1);
                jau_append_string(sb, "'%s' - chksm = 0x%x, off = 0x%x, len = %u",
                                  misc::toStringTag(m_tag), m_checksum, m_offset, m_length);
                return sb;
            }
        };

      private:
        uint32_t m_version;
        uint16_t m_numTables;
        uint16_t m_searchRange;
        uint16_t m_entrySelector;
        uint16_t m_rangeShift;
        std::vector<Entry> m_entries;

      public:
        TableDirectory() noexcept = default;

        TableDirectory(const TableDirectory &) = default;
        TableDirectory &operator=(const TableDirectory &) = default;
        TableDirectory(TableDirectory &&) noexcept = default;
        TableDirectory &operator=(TableDirectory &&) noexcept = default;

        /**
         * Creates a table directory from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        TableDirectory(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate("TableDir: Stream not big-endian");
                return;
            }
            if (!in.readU32(m_version) ||
                !in.readU16(m_numTables) ||
                !in.readU16(m_searchRange) ||
                !in.readU16(m_entrySelector) ||
                !in.readU16(m_rangeShift)) {
                invalidate();
                return;
            }
            if (m_numTables > 0u) {
                const size_t numTables = m_numTables;
                if (!reserve_noexcept(numTables, m_entries)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < numTables; ++i) {
                    Entry entry(in);
                    if (!entry.isValid()) {
                        invalidate();
                        return;
                    }
                    m_entries.push_back(entry);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_numTables = 0;
            m_searchRange = 0;
            m_entrySelector = 0;
            m_rangeShift = 0;
            m_entries.clear();
        }

      public:
        /// Fixed 16.16 sfnt version, e.g. 1.0 for the base format.
        float version() const noexcept { return fixed::floatValue(m_version); }

        /// Number of tables in the directory.
        constexpr uint16_t numTables() const noexcept { return m_numTables; }

        /// `2^entrySelector * 16`, the suggested allocation for a binary search.
        constexpr uint16_t searchRange() const noexcept { return m_searchRange; }

        /// `log2(searchRange/16)`, used as maximum index for a binary search.
        constexpr uint16_t entrySelector() const noexcept { return m_entrySelector; }

        /// `endNtables * 16 - searchRange`, the excess of the binary search.
        constexpr uint16_t rangeShift() const noexcept { return m_rangeShift; }

        /// Returns the i-th directory entry, an invalid empty entry if out of range.
        const Entry &entry(const size_t i) const noexcept {
            static const Entry emptyEntry{};
            return i < m_entries.size() ? m_entries[i] : emptyEntry;
        }

        /**
         * Returns the directory entry belonging to the given table tag,
         * or nullptr if the tag is not contained in this directory.
         *
         * @see Table
         */
        const Entry *entryByTag(const uint32_t tag) const noexcept {
            const size_t numEntries = m_entries.size();
            for (size_t i = 0; i < numEntries; ++i) {
                if (m_entries[i].tag() == tag) {
                    return &m_entries[i];
                }
            }
            return nullptr;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "Offset Table\n------ -----");
            jau_append_string(sb, "\n  sfnt version:  %f", fixed::floatValue(m_version));
            jau_append_string(sb, "\n  numTables:     %u", m_numTables);
            jau_append_string(sb, "\n  searchRange:   %u", m_searchRange);
            jau_append_string(sb, "\n  entrySelector: %u", m_entrySelector);
            jau_append_string(sb, "\n  rangeShift:    %u", m_rangeShift);
            jau_append_string(sb, "\n\n");
            const size_t numEntries = m_entries.size();
            for (size_t i = 0; i < numEntries; ++i) {
                jau_append_string(sb, "  %-2u: %s\n", uint32_t(i), m_entries[i].toString());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_TABLEDIR_HPP_
