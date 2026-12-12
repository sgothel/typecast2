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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_SCRIPT_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_SCRIPT_HPP_

#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "jau/font/typecast2/misc/typetools.hpp"

#include <jau/cpp_lang_util.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/langsys.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * LangSys record of the 'GSUB'/'GPOS' Script table
     *
     * A single record of the Script table's LangSysRecords array, storing
     * a language system table along with the corresponding language system tag.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see LangSys
     */
    class LangSysRecord final {
      private:
        bool m_valid = false;
        uint32_t m_tag;     ///< 4-character language system tag, big-endian
        uint16_t m_offset;  ///< Offset16 to LangSys table, from beginning of Script table

      public:
        /**
         * Creates a LangSysRecord from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        LangSysRecord(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU32Raw(m_tag) &&
                      in.readU16(m_offset);
        }

        LangSysRecord(const LangSysRecord &) noexcept = default;
        LangSysRecord &operator=(const LangSysRecord &) noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// 4-character language system tag, big-endian.
        constexpr uint32_t tag() const noexcept { return m_tag; }

        /// Offset16 to LangSys table, from beginning of Script table.
        constexpr uint16_t offset() const noexcept { return m_offset; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Lang Tag:          %s", misc::toStringTag(m_tag));
            jau_append_string(sb, "\n             Offset:            %u", m_offset);
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const LangSysRecord &v) {
        out << v.toString();
        return out;
    }

    /**
     * Script record of the 'GSUB'/'GPOS' ScriptList table
     *
     * A single record of the ScriptList table, storing a script tag
     * along with an offset to the corresponding Script table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see Script
     */
    class ScriptRecord final {
      private:
        bool m_valid = false;
        uint32_t m_tag;     ///< 4-character script tag, big-endian
        uint16_t m_offset;  ///< Offset16 to Script table, from beginning of ScriptList table

      public:
        /**
         * Creates a ScriptRecord from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        ScriptRecord(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU32Raw(m_tag) &&
                      in.readU16(m_offset);
        }

        ScriptRecord(const ScriptRecord &) noexcept = default;
        ScriptRecord &operator=(const ScriptRecord &) noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// 4-character script tag, big-endian.
        constexpr uint32_t tag() const noexcept { return m_tag; }

        /// Offset16 to Script table, from beginning of ScriptList table.
        constexpr uint16_t offset() const noexcept { return m_offset; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Script Tag:        %s", misc::toStringTag(m_tag));
            jau_append_string(sb, "\n             Offset:            %u", m_offset);
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const ScriptRecord &v) {
        out << v.toString();
        return out;
    }

    /**
     * Script table of the 'GSUB'/'GPOS' ScriptList table
     *
     * A script table contains the default language system and an array
     * of language-system records with their corresponding LangSys tables.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see ScriptRecord
     * @see LangSysRecord
     * @see LangSys
     */
    class Script final {
      private:
        bool m_valid = false;
        uint16_t m_defaultLangSysOffset;  ///< Offset16 to DefaultLangSys table, from beginning of Script table, 0 = NULL
        uint16_t m_langSysCount;          ///< Number of LangSysRecords
        std::vector<LangSysRecord> m_langSysRecords;
        LangSys m_defaultLangSys;
        std::vector<LangSys> m_langSys;

        void clear() noexcept {
            m_valid = false;
            m_defaultLangSysOffset = 0;
            m_langSysCount = 0;
            m_langSysRecords.clear();
            m_defaultLangSys.invalidate();
            m_langSys.clear();
        }

      public:
        /**
         * Creates a Script from binary encoding.
         *
         * The byte-stream must cover the complete 'GSUB'/'GPOS' table, the
         * offset is relative to the beginning of that table.
         *
         * @param in byte-stream covering the complete layout table, must be in big-endian mode
         * @param offset offset to Script table, from beginning of layout table
         */
        Script(jau::io::ByteStream &in, const size_t offset) noexcept {
            // Ensure we're in the right place
            if (in.seek(offset) != offset) {
                clear();
                return;
            }

            // Start reading
            if (!in.readU16(m_defaultLangSysOffset) ||
                !in.readU16(m_langSysCount))
            {
                clear();
                return;
            }
            if (m_langSysCount > 0u) {
                const size_t count = m_langSysCount;
                if(!reserve_noexcept(count, m_langSysRecords)) {
                    clear();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    LangSysRecord record(in);
                    if (!record.isValid()) {
                        clear();
                        return;
                    }
                    m_langSysRecords.push_back(record);
                }
            }

            // Read the LangSys tables
            if (m_langSysCount > 0u) {
                const size_t count = m_langSysCount;
                if(!reserve_noexcept(count, m_langSys)) {
                    clear();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    const size_t langSysOffset = offset + m_langSysRecords[i].offset();
                    if (in.seek(langSysOffset) != langSysOffset) {
                        clear();
                        return;
                    }
                    LangSys langSys(in);
                    if (!langSys.isValid()) {
                        clear();
                        return;
                    }
                    m_langSys.push_back(std::move(langSys));
                }
            }
            if (m_defaultLangSysOffset > 0u) {
                const size_t defaultLangSysOffset = offset + m_defaultLangSysOffset;
                if (in.seek(defaultLangSysOffset) != defaultLangSysOffset) {
                    clear();
                    return;
                }
                LangSys langSys(in);
                if (!langSys.isValid()) {
                    clear();
                    return;
                }
                m_defaultLangSys = std::move(langSys);
            }
            m_valid = true;
        }

        Script(const Script &) noexcept = default;
        Script &operator=(const Script &) noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// Offset16 to DefaultLangSys table, from beginning of Script table, 0 = NULL.
        constexpr uint16_t defaultLangSysOffset() const noexcept { return m_defaultLangSysOffset; }

        /// Number of LangSysRecords.
        constexpr uint16_t langSysCount() const noexcept { return m_langSysCount; }

        /// Array of LangSysRecords.
        constexpr const std::vector<LangSysRecord> &langSysRecords() const noexcept { return m_langSysRecords; }

        /// Returns the i-th LangSys record, nullptr if out of range.
        const LangSysRecord *langSysRecord(const size_t i) const noexcept {
            return i < m_langSysRecords.size() ? &m_langSysRecords[i] : nullptr;
        }

        /// Returns the default LangSys table, which is !isValid() if not present (offset 0 = NULL).
        const LangSys &defaultLangSys() const noexcept { return m_defaultLangSys; }

        /// Returns the i-th LangSys table, nullptr if out of range.
        const LangSys *langSys(const size_t i) const noexcept {
            return i < m_langSys.size() ? &m_langSys[i] : nullptr;
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Default LangSys:   %u", m_defaultLangSysOffset);
            jau_append_string(sb, "\n             LangSys Count:       %u", m_langSysCount);
            jau_append_string(sb, "\n             LangSys Records:");
            for (const LangSysRecord &r : m_langSysRecords) {
                jau_append_string(sb, "\n%s", r.toString());
            }
            for (size_t i = 0; i < m_langSys.size(); ++i) {
                jau_append_string(sb, "\n\n             LangSys %u\n%s", uint32_t(i), m_langSys[i].toString());
            }
            if (m_defaultLangSys) {
                jau_append_string(sb, "\n\n             Default LangSys\n%s", m_defaultLangSys);
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const Script &v) {
        out << v.toString();
        return out;
    }

    /**
     * ScriptList table of the 'GSUB'/'GPOS' table
     *
     * The ScriptList table stores the list of scripts and their corresponding
     * Script tables, referenced by 4-character script tags.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see ScriptRecord
     * @see Script
     */
    class ScriptList final {
      private:
        bool m_valid = false;
        uint16_t m_scriptCount;  ///< Number of ScriptRecords
        std::vector<ScriptRecord> m_scriptRecords;
        std::vector<Script> m_scripts;

      public:
        /// Dummy default ctor
        ScriptList() noexcept = default;

        ScriptList(const ScriptList &) = default;
        ScriptList &operator=(const ScriptList &) = default;
        ScriptList(ScriptList &&) noexcept = default;
        ScriptList &operator=(ScriptList &&) noexcept = default;

        void clear() noexcept {
            m_valid = false;
            m_scriptCount = 0;
            m_scriptRecords.clear();
            m_scripts.clear();
        }

        /**
         * Reads a ScriptList from binary encoding.
         *
         * The byte-stream must cover the complete 'GSUB'/'GPOS' table, the
         * offset is relative to the beginning of that table.
         *
         * @param in byte-stream covering the complete layout table, must be in big-endian mode
         * @param offset offset to ScriptList table, from beginning of layout table
         */
        bool read(jau::io::ByteStream &in, const size_t offset) noexcept {
            clear();

            // Ensure we're in the right place
            if (in.seek(offset) != offset) {
                clear();
                return false;
            }

            // Start reading
            if (!in.readU16(m_scriptCount)) {
                clear();
                return false;
            }
            if (m_scriptCount > 0u) {
                const size_t count = m_scriptCount;
                if(!reserve_noexcept(count, m_scriptRecords)) {
                    clear();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    ScriptRecord record(in);
                    if (!record.isValid()) {
                        clear();
                        return false;
                    }
                    m_scriptRecords.push_back(record);
                }
            }
            if (m_scriptCount > 0u) {
                const size_t count = m_scriptCount;
                if(!reserve_noexcept(count, m_scripts)) {
                    clear();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    const size_t scriptOffset = offset + m_scriptRecords[i].offset();
                    if (in.seek(scriptOffset) != scriptOffset) {
                        clear();
                        return false;
                    }
                    Script script(in, scriptOffset);
                    if (!script.isValid()) {
                        clear();
                        return false;
                    }
                    m_scripts.push_back(std::move(script));
                }
            }
            m_valid = true;
            return true;
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// Number of ScriptRecords.
        constexpr uint16_t scriptCount() const noexcept { return m_scriptCount; }

        /// Array of ScriptRecords.
        constexpr const std::vector<ScriptRecord> &scriptRecords() const noexcept { return m_scriptRecords; }

        /// Returns the i-th Script record, nullptr if out of range.
        const ScriptRecord *scriptRecord(const size_t i) const noexcept {
            return i < m_scriptRecords.size() ? &m_scriptRecords[i] : nullptr;
        }

        /// Returns the i-th Script table, nullptr if out of range.
        const Script *script(const size_t i) const noexcept {
            return i < m_scripts.size() ? &m_scripts[i] : nullptr;
        }

        /**
         * Finds the Script table for the given 4-character script tag.
         *
         * @param tag 4-character script tag, e.g. "latn"
         * @return pointer to the corresponding Script table, nullptr if not found or tag length != 4
         */
        const Script *findScript(const std::string_view tag) const noexcept {
            if (tag.size() != 4) {
                return nullptr;
            }
            const uint32_t tagVal = misc::fromStringTag(tag);
            for (size_t i = 0; i < m_scriptRecords.size(); ++i) {
                if (m_scriptRecords[i].tag() == tagVal) {
                    return &m_scripts[i];
                }
            }
            return nullptr;
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Script Count:      %u", m_scriptCount);
            jau_append_string(sb, "\n             Script Records:");
            for (const ScriptRecord &r : m_scriptRecords) {
                jau_append_string(sb, "\n%s", r.toString());
            }
            for (size_t i = 0; i < m_scripts.size(); ++i) {
                jau_append_string(sb, "\n\n             Script %s\n%s", misc::toStringTag(m_scriptRecords[i].tag()), m_scripts[i].toString());
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const ScriptList &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_SCRIPT_HPP_
