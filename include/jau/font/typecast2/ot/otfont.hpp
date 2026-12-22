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

#ifndef JAU_FONT_TYPECAST_OT_OTFONT_HPP_
#define JAU_FONT_TYPECAST_OT_OTFONT_HPP_

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/ot/table/cmap.hpp>
// #include <jau/font/typecast2/ot/table/gsub.hpp> // TODO: Complete and use
#include <jau/font/typecast2/ot/table/head.hpp>
#include <jau/font/typecast2/ot/table/hhea.hpp>
#include <jau/font/typecast2/ot/table/hmtx.hpp>
#include <jau/font/typecast2/ot/table/maxp.hpp>
#include <jau/font/typecast2/ot/table/name.hpp>
#include <jau/font/typecast2/ot/table/os2.hpp>
#include <jau/font/typecast2/ot/table/post.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/tabledir.hpp>
#include <jau/font/typecast2/ot/table/vhea.hpp>
#include <jau/font/typecast2/ot/glyph.hpp>

namespace jau::font::typecast2::ot {

    /**
     * The TrueType font.
     *
     * Base class of the font implementations, providing access to the required font tables.
     * Converted from Java `OTFont`.
     *
     * Note that the Java `DataInputStream` marked at start with read-ahead set to the known
     * stream length maps to a `jau::io::ByteStream` w/ `setMark()` set accordingly.
     * @see table::TableDirectory
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class OTFont : public Validity<OTFont> {
      private:
        table::TableDirectory m_tableDirectory;
        table::Os2Table m_os2Table;
        table::CmapTable m_cmapTable;
        table::HeadTable m_headTable;
        table::HheaTable m_hheaTable;
        table::HmtxTable m_hmtxTable;
        table::MaxpTable m_maxpTable;
        table::NameTable m_nameTable;
        table::PostTable m_postTable;
        table::VheaTable m_vheaTable;
        // table::GsubTableWIP m_gsubTable;  ///< TODO: Complete and use

      protected:
        /**
         * Seeks the input stream to the table w/ the given tag.
         *
         * @param tableDirectory the table directory to look up the table entry
         * @param in input stream marked at start with read-ahead set to known stream length
         * @param tablesOrigin the point the table offsets are calculated from
         * @param tag the table tag
         * @return the length of the table, 0 if the entry is not found or the stream seek failed
         */
        uint32_t seekTable(const table::TableDirectory &tableDirectory, jau::io::ByteStream &in,
                           const uint32_t tablesOrigin, const uint32_t tag) noexcept {
            if (!in.seekMark()) {
                return 0;
            }
            const table::TableDirectory::Entry *entry = tableDirectory.entryByTag(tag);
            if (nullptr == entry || !entry->isValid()) {
                return 0;
            }
            const size_t offset = tablesOrigin + entry->offset();
            if (offset != in.discard(offset)) {
                return 0;
            }
            return entry->length();
        }

        void invalidate_impl() noexcept override {
            m_os2Table.invalidate("OTFont invalidated");
            m_cmapTable.invalidate("OTFont invalidated");
            m_headTable.invalidate("OTFont invalidated");
            m_hheaTable.invalidate("OTFont invalidated");
            m_hmtxTable.invalidate("OTFont invalidated");
            m_maxpTable.invalidate("OTFont invalidated");
            m_nameTable.invalidate("OTFont invalidated");
            m_postTable.invalidate("OTFont invalidated");
            m_vheaTable.invalidate("OTFont invalidated");
            // m_gsubTable.invalidate("OTFont invalidated"); // TODO: Complete and use
            m_tableDirectory = table::TableDirectory();
        }

      public:
        constexpr OTFont() noexcept = default;

        OTFont(const OTFont &) noexcept = delete;
        OTFont &operator=(const OTFont &) noexcept = delete;

        OTFont(OTFont &&) noexcept = default;
        OTFont &operator=(OTFont &&) noexcept = default;

        /**
         * Read an OT font.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         * @param tableDirectory the Table Directory with all font tables
         * @param tablesOrigin The point the table offsets are calculated from.
         *                     Once again, in a regular TTF file, this will be zero.
         *                     In a TTC is is also zero, but within a Mac resource,
         *                     it is the beginning of the individual font resource data.
         */
        bool read(jau::io::ByteStream &in, const table::TableDirectory &tableDirectory, const uint32_t tablesOrigin) noexcept
        {
            invalidate("read start");
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate("input stream not big-endian");
                return false;
            }
            if (!tableDirectory) {
                invalidate("table directory invalid");
                return false;
            }
            m_tableDirectory = tableDirectory;

            // Load some prerequisite tables
            // (These are tables that are referenced by other tables, so we need to load
            // them first)
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::HEAD)) {
                invalidate();
                return false;
            }
            if (!m_headTable.read(in)) {
                invalidate("head invalid");
                return false;
            }

            // 'hhea' is required by 'hmtx'
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::HHEA)) {
                invalidate("hhea zero size");
                return false;
            }
            if (!m_hheaTable.read(in)) {
                invalidate("hhea invalid");
                return false;
            }

            // 'maxp' is required by 'glyf', 'hmtx', 'loca', and 'vmtx'
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::MAXP)) {
                invalidate("maxp zero size");
                return false;
            }
            if (!m_maxpTable.read(in)) {
                invalidate("maxp invalid");
                return false;
            }

            // 'vhea' is required by 'vmtx'
            if (seekTable(tableDirectory, in, tablesOrigin, table::TableID::VHEA) > 0) {
                if (!m_vheaTable.read(in)) {
                    invalidate("vhea invalid");
                    return false;
                }
            }

            // 'post' is required by 'glyf'
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::POST)) {
                invalidate("post zero size");
                return false;
            }
            if (!m_postTable.read(in)) {
                invalidate("post invalid");
                return false;
            }

            // Load all the other required tables
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::CMAP)) {
                invalidate("cmap zero size");
                return false;
            }
            if (!m_cmapTable.read(in)) {
                invalidate("cmap invalid");
                return false;
            }
            const uint32_t hmtxLength = seekTable(tableDirectory, in, tablesOrigin, table::TableID::HMTX);
            if (0 == hmtxLength) {
                invalidate("hmtx zero size");
                return false;
            }
            if (!m_hmtxTable.read(in, hmtxLength, m_hheaTable, m_maxpTable)) {
                invalidate("htmx invalid");
                return false;
            }
            const uint32_t nameLength = seekTable(tableDirectory, in, tablesOrigin, table::TableID::NAME);
            if (0 == nameLength) {
                invalidate("name zero size");
                return false;
            }
            if (!m_nameTable.read(in, nameLength)) {
                invalidate("name invalid");
                return false;
            }
            if (0 == seekTable(tableDirectory, in, tablesOrigin, table::TableID::OS_2)) {
                invalidate("OS/2 zero size");
                return false;
            }
            if (!m_os2Table.read(in)) {
                invalidate("OS/2 invalid");
                return false;
            }

            // TODO: Complete and use 'GSUB' table
            // m_gsubTable.reset();

            return setValid();
        }

        /// TableDirectory with all font tables.
        constexpr const table::TableDirectory &tableDirectory() const noexcept { return m_tableDirectory; }

        constexpr const table::Os2Table &os2Table() const noexcept { return m_os2Table; }

        constexpr const table::CmapTable &cmapTable() const noexcept { return m_cmapTable; }

        constexpr const table::HeadTable &headTable() const noexcept { return m_headTable; }

        constexpr const table::HheaTable &hheaTable() const noexcept { return m_hheaTable; }

        constexpr const table::HmtxTable &hmtxTable() const noexcept { return m_hmtxTable; }

        constexpr const table::MaxpTable &maxpTable() const noexcept { return m_maxpTable; }

        constexpr const table::NameTable &nameTable() const noexcept { return m_nameTable; }

        constexpr const table::PostTable &postTable() const noexcept { return m_postTable; }

        constexpr const table::VheaTable &vheaTable() const noexcept { return m_vheaTable; }

        /**
         * Returns the Gsub table, currently always nullptr.
         *
         * TODO: Complete and use
         */
        // constexpr const table::Gsub *gsubTable() const noexcept {
        constexpr const void *gsubTable() const noexcept {
            // TODO: Complete and use
            // return m_gsubTable ? &m_gsubTable : nullptr;
            return nullptr;
        }

        constexpr int32_t ascent() const noexcept { return m_hheaTable ? m_hheaTable.ascender() : 0; }

        constexpr int32_t descent() const noexcept { return m_hheaTable ? m_hheaTable.descender() : 0; }

        constexpr uint16_t numGlyphs() const noexcept { return m_maxpTable ? m_maxpTable.numGlyphs() : 0; }

        /** Return number of {@link Glyph} IDs available, i.e. retrievable via glyph(uint16_t) [0..count). */
        virtual uint16_t glyphCount() const noexcept = 0;

        /** Create the {@link Glyph} using given ID, see glyphCount(). */
        virtual Glyph createGlyph(const uint16_t i) const noexcept = 0;

        /**
         * Returns the record string of the name record at the given index.
         *
         * @see table::Name::recordsRecordString()
         */
        jau::cstring_view name(const uint16_t nameIndex) const noexcept {
            return m_nameTable ? m_nameTable.recordsRecordString(nameIndex) : jau::cstring_view();
        }

        /**
         * Appends all name record strings to the given string, separated by the given separator.
         *
         * @see table::NameRecord::recordString()
         */
        void allNames(std::string &sb, const std::string_view separator) const noexcept {
            if (m_nameTable) {
                const size_t numRecords = m_nameTable.numberOfNameRecords();
                for (size_t i = 0; i < numRecords; ++i) {
                    const table::NameRecord *nr = m_nameTable.record(i);
                    if (nullptr != nr) {
                        sb.append(nr->recordString());
                        sb.append(separator);
                    }
                }
            }
        }

        std::string toString() const noexcept final {
            return m_headTable ? m_headTable.toString() : std::string();
        }

        /**
         * Dumps information of all tables to the given stream.
         */
        virtual void dump(FILE *stream) const noexcept {
            if (nullptr != stream) {
                fputs(m_tableDirectory.toString().c_str(), stream);
                fputs("\n", stream);

                headTable().dump(stream);
                os2Table().dump(stream);
                cmapTable().dump(stream);
                hheaTable().dump(stream);
                hmtxTable().dump(stream);
                maxpTable().dump(stream);
                nameTable().dump(stream);
                postTable().dump(stream);
                vheaTable().dump(stream);
                // dumpTable(stream, gsubTable()); // TODO: Complete and use
            }
        }
    };

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_OTFONT_HPP_
