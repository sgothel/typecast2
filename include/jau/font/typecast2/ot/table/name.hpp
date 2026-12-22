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
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_NAME_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_NAME_HPP_

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <jau/utf_common.hpp>
#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/id.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Name record of the 'name' table
     *
     * A single record of the 'name' table, containing the platform-specific
     * encoding information and the decoded record string.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/name
     * @see Name
     */
    class NameRecord final : public Validity<NameRecord>{
      private:
        uint16_t m_platformId;
        uint16_t m_encodingId;
        uint16_t m_languageId;
        uint16_t m_nameId;
        uint16_t m_stringLength;
        uint16_t m_stringOffset;
        std::string m_record;

      protected:
        void invalidate_impl() noexcept final {
            m_stringLength = 0;
            m_stringOffset = 0;
            m_record.clear();
        }

      public:
        NameRecord(const NameRecord &) = default;
        NameRecord &operator=(const NameRecord &) = default;
        NameRecord(NameRecord &&) noexcept = default;
        NameRecord &operator=(NameRecord &&) noexcept = default;

        /**
         * Creates a NameRecord from binary encoding.
         *
         * The record string is not yet available, see loadString().
         *
         * @param in byte-stream, must be in big-endian mode
         */
        NameRecord(jau::io::ByteStream &in) noexcept {
            if (in.readU16(m_platformId) &&
                in.readU16(m_encodingId) &&
                in.readU16(m_languageId) &&
                in.readU16(m_nameId) &&
                in.readU16(m_stringLength) &&
                in.readU16(m_stringOffset)) {
                setValid();
            }
        }

        /**
         * Loads the record string from the given byte-stream.
         *
         * The stream must be positioned at the start of the string storage,
         * the record's own string offset is skipped internally.
         * In case of a stream failure, isValid() returns false afterwards.
         *
         * @param in byte-stream positioned at start of string storage, must be in big-endian mode
         */
        void loadString(jau::io::ByteStream &in) noexcept {
            if (!isValid()) {
                invalidate();
                return;
            }
            if (m_stringOffset > 0u && m_stringOffset != in.discard(m_stringOffset)) {
                invalidate();
                return;
            }
            std::u16string u16;
            if (id::platformUnicode == m_platformId || id::platformMicrosoft == m_platformId) {
                // Unicode (big-endian), UTF-16 code units
                const size_t len = m_stringLength / 2;
                if (!reserve_noexcept(len, u16)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < len; ++i) {
                    uint16_t c;
                    if (!in.readU16(c)) {
                        invalidate();
                        return;
                    }
                    u16.push_back(c);
                }
            } else if (id::platformMacintosh == m_platformId || id::platformISO == m_platformId) {
                // Macintosh/ISO encoding, ASCII
                const size_t len = m_stringLength;
                if (!reserve_noexcept(len, u16)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < len; ++i) {
                    uint8_t b;
                    if (!in.readU8(b)) {
                        invalidate();
                        return;
                    }
                    u16.push_back(char16_t(b));
                }
            }
            // Unknown platform: record stays empty, no stream failure
            m_record = jau::utf::utf16ToUtf8(u16);
        }

        /// Platform ID, e.g. @see id::platformUnicode.
        constexpr uint16_t platformId() const noexcept { return m_platformId; }

        /// Specific encoding ID, platform-dependent.
        constexpr uint16_t encodingId() const noexcept { return m_encodingId; }

        /// Language ID, platform-dependent.
        constexpr uint16_t languageId() const noexcept { return m_languageId; }

        /// Name ID, e.g. copyright notice, font family name or style name.
        constexpr uint16_t nameId() const noexcept { return m_nameId; }

        /// The decoded record string, empty if not loaded yet or unknown platform.
        jau::cstring_view recordString() const noexcept { return m_record; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Platform ID:       %u", m_platformId);
            jau_append_string(sb, "\n             Specific ID:       %u", m_encodingId);
            jau_append_string(sb, "\n             Language ID:       %u", m_languageId);
            jau_append_string(sb, "\n             Name ID:           %u", m_nameId);
            jau_append_string(sb, "\n             Length:            %u", m_stringLength);
            jau_append_string(sb, "\n             Offset:            %u", m_stringOffset);
            jau_append_string(sb, "\n             Record:            %s", m_record);
            return sb;
        }
    };

    inline std::ostream & operator << (std::ostream &out, const NameRecord &v) {
        out << v.toString();
        return out;
    }

    /**
     * The naming table
     *
     * The naming table allows multilingual strings to be associated with the
     * OpenType font file. These strings can represent copyright notices, font
     * names, family names, style names, and so on.
     *
     * Other parts of the OpenType font that require these strings can refer to them
     * using a language-independent name ID. In addition to language variants, the
     * table also allows for platform-specific character-encoding variants. Clients
     * that need a particular string can look it up by its platform ID, encoding ID,
     * language ID and name ID. Note that different platforms may have different
     * requirements for the encoding of strings.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/name
     * @see NameRecord
     */
    class NameTable final : public Table<NameTable> {
      private:
        uint16_t m_formatSelector;
        uint16_t m_numberOfNameRecords;
        uint16_t m_stringStorageOffset;
        std::vector<NameRecord> m_records;

      public:
        constexpr NameTable() noexcept = default;

        NameTable(NameTable &&) noexcept = default;
        NameTable &operator=(NameTable &&) noexcept = default;

        /**
         * Creates a Name table.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length the size of the table in bytes
         */
        bool read(jau::io::ByteStream &in, const uint32_t length) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_formatSelector) ||
                !in.readU16(m_numberOfNameRecords) ||
                !in.readU16(m_stringStorageOffset)) {
                invalidate();
                return false;
            }
            const uint16_t numRecords = m_numberOfNameRecords;
            if (!reserve_noexcept(numRecords, m_records)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < numRecords; ++i) {
                NameRecord record(in);
                if (!record.isValid()) {
                    invalidate();
                    return false;
                }
                m_records.push_back(std::move(record));
            }
            if (m_stringStorageOffset > length) {
                invalidate();
                return false;
            } else {
                // Load the string data into a buffer so the records can copy out the
                // bits they are interested in
                const uint32_t bufferLength = length - m_stringStorageOffset;
                io::secure_vector<uint8_t> buffer;
                if (!resize_noexcept(bufferLength, buffer) || bufferLength != in.read(buffer.data(), bufferLength)) {
                    invalidate();
                    return false;
                }
                // Now let the records get their hands on them
                jau::io::ByteStream_SecMemory dis(std::move(buffer), jau::io::iomode_t::read, lb_endian_t::big);
                for (auto & m_record : m_records) {
                    m_record.loadString(dis);
                    if (!m_record.isValid() || 0 != dis.seek(0)) {
                        invalidate();
                        return false;
                    }
                }
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numberOfNameRecords = 0;
            m_stringStorageOffset = 0;
            m_records.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return NAME; }

        /// Format selector, 0 or 1.
        constexpr uint16_t format() const noexcept { return m_formatSelector; }

        /// Number of name records.
        constexpr uint16_t numberOfNameRecords() const noexcept { return m_numberOfNameRecords; }

        /// Offset to start of string storage, from start of table.
        constexpr uint16_t stringStorageOffset() const noexcept { return m_stringStorageOffset; }

        /// Returns the i-th name record, nullptr if out of range.
        const NameRecord *record(const uint16_t i) const noexcept {
            return i < m_records.size() ? &m_records[i] : nullptr;
        }

        /// Returns the record string of the i-th name record, empty string_view if out of range.
        jau::cstring_view recordsRecordString(const uint16_t i) const noexcept {
            return i < m_records.size() ? m_records[i].recordString() : jau::cstring_view();
        }

        /**
         * Return a named record string
         *
         * Searches for the first instance of the given name ID.
         *
         * @see NameRecord::nameId()
         */
        std::string_view recordString(const uint16_t nameId) const noexcept {
            // Search for the first instance of this name ID
            for (const NameRecord &r : m_records) {
                if (r.nameId() == nameId) {
                    return r.recordString();
                }
            }
            return std::string_view();
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, 2*jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'name' Table - Naming Table\n--------------------------------");
            jau_append_string(sb, "\n        'name' format:       %u", m_formatSelector);
            jau_append_string(sb, "\n        count:               %u", m_numberOfNameRecords);
            jau_append_string(sb, "\n        stringOffset:        %u", m_stringStorageOffset);
            jau_append_string(sb, "\n        records:");
            for (const NameRecord &r : m_records) {
                jau_append_string(sb, "\n%s", r.toString());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_NAME_HPP_
