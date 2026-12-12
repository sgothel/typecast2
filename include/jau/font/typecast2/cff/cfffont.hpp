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

#ifndef JAU_FONT_TYPECAST2_CFF_CFFFONT_HPP_
#define JAU_FONT_TYPECAST2_CFF_CFFFONT_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <jau/validity.hpp>

#include <jau/font/typecast2/cff/charset.hpp>
#include <jau/font/typecast2/cff/charstring.hpp>
#include <jau/font/typecast2/cff/dict.hpp>
#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {
    class CffTable;
}

namespace jau::font::typecast2::cff {

    /**
     * CFF font
     *
     * A single CFF font program within a CFF table, referencing the table's buffer
     * and String INDEX, and backed by its top DICT, CharStrings INDEX, private DICT,
     * charset and charstrings.
     *
     * Note: In contrast to the Java original, the charstrings reference this font
     * instance and its CharStrings INDEX data, hence this instance shall neither be
     * copied nor moved after creation; Cff constructs its fonts in-place accordingly.
     *
     * @see Cff
     * @see CharstringType2
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CffFont final : public Validity<CffFont> {
      private:
        const ot::table::CffTable *m_table;  ///< The CFF table this font belongs to, not owned, must outlive this instance
        Dict m_topDict;
        Index m_charStringsIndex;
        Dict m_privateDict;
        Index m_localSubrIndex;
        std::shared_ptr<Charset> m_charset;
        std::vector<CharstringType2> m_charstrings;

        enum class Private { nonce };

        void rebind(const ot::table::CffTable *newTable) noexcept { m_table = newTable; }
        friend ot::table::CffTable; // allow rebind

      public:
        constexpr CffFont() = default;

        CffFont(const CffFont &o, Private)
        : Validity(o),
          m_table(nullptr),
          m_topDict(o.m_topDict),
          m_charStringsIndex(o.m_charStringsIndex),
          m_privateDict(o.m_privateDict),
          m_localSubrIndex(o.m_localSubrIndex),
          m_charset(o.m_charset ? o.m_charset->clone() : nullptr),
          m_charstrings(o.m_charstrings)
        {}
        CffFont &operator=(const CffFont &) = delete;

        CffFont(CffFont &&o) noexcept
        : Validity(std::move(o)),
          m_table(nullptr),
          m_topDict(std::move(o.m_topDict)),
          m_charStringsIndex(std::move(o.m_charStringsIndex)),
          m_privateDict(std::move(o.m_privateDict)),
          m_localSubrIndex(std::move(o.m_localSubrIndex)),
          m_charset(std::move(o.m_charset)),
          m_charstrings(std::move(o.m_charstrings))
        {
            if (isValid()) {
                for( CharstringType2 &rc : m_charstrings) {
                    rc.rebind(this);
                }
            } else {
                invalidate();
            }
        }
        CffFont &operator=(CffFont &&o) noexcept {
            if (this == &o) {
                return *this;
            }
            ValidityType::operator=(std::move(o));
            m_table = nullptr;
            m_topDict = std::move(o.m_topDict);
            m_charStringsIndex = std::move(o.m_charStringsIndex);
            m_privateDict = std::move(o.m_privateDict);
            m_localSubrIndex = std::move(o.m_localSubrIndex);
            m_charset = std::move(o.m_charset);
            m_charstrings = std::move(o.m_charstrings);
            if (isValid()) {
                for( CharstringType2 &rc : m_charstrings) {
                    rc.rebind(this);
                }
            } else {
                invalidate();
            }
            return *this;
        }

        std::shared_ptr<cff::CffFont> clone(ot::table::CffTable *newTable) {
            if (!isValid()) {
                return std::make_shared<CffFont>();
            }
            std::shared_ptr<CffFont> r = std::make_shared<CffFont>(*this, Private::nonce);
            r->rebind(newTable);
            r->setValid();
            for( CharstringType2 &rc : r->m_charstrings) {
                rc.rebind(this);
            }
            return r;
        }

        /**
         * Creates a CffFont from the given CFF table and top DICT.
         *
         * @param table the CFF table, must outlive this instance
         * @param index the font index within the table
         * @param topDict the top DICT of this font
         */
        bool read(const ot::table::CffTable &table, const int32_t index, const Dict &topDict) noexcept;

      protected:
        void invalidate_impl() noexcept override {
            m_table = nullptr;
            m_topDict = Dict{};
            m_charStringsIndex.invalidate();
            m_privateDict = Dict{};
            m_localSubrIndex.invalidate();
            m_charset = nullptr;
            m_charstrings.clear();
        }

      public:
        /// Returns the CFF table this font belongs to, not owned, must outlive this instance
        constexpr const ot::table::CffTable *table() const noexcept { return m_table; }

        /// Returns the CharStrings INDEX, !isValid() if this instance is invalid
        const Index &charStringsIndex() const noexcept { return m_charStringsIndex; }

        /// Returns the private DICT
        constexpr const Dict &privateDict() const noexcept { return m_privateDict; }

        /// Returns the local Subrs INDEX, !isValid() if this font has no local subrs or is invalid
        const Index &localSubrIndex() const noexcept { return m_localSubrIndex; }

        /// Returns the charset, nullptr if this instance is invalid
        const Charset *charset() const noexcept { return m_charset.get(); }

        /**
         * Returns the charstring of the glyph with the given glyph ID,
         * nullptr if the glyph ID is out of range.
         */
        const Charstring *charstring(const size_t gid) const noexcept {
            return gid < m_charstrings.size() ? &m_charstrings[gid] : nullptr;
        }

        /// Returns the number of charstrings
        constexpr size_t charstringCount() const noexcept { return m_charstrings.size(); }
    };

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST2_CFF_CFFFONT_HPP_
