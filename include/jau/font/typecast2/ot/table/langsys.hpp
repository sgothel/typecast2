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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LANGSYS_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LANGSYS_HPP_

#include <string>
#include <string_view>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {
    /**
     * Language system table of the 'GSUB'/'GPOS' Script table
     *
     * A language-system table stores the lookup order and the feature
     * indexes required for a specific language within a script.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     */
    class LangSys final : public Validity<LangSys> {
      private:
        uint16_t m_lookupOrder;                ///< Offset16 to LookupOrder table, from beginning of LangSys table
        uint16_t m_reqFeatureIndex;            ///< Index of required feature in FeatureList table, 0xFFFF = no required feature
        uint16_t m_featureCount;               ///< Number of feature indexes in this table
        std::vector<uint16_t> m_featureIndex;  ///< Array of indexes into the FeatureList table

      public:
        LangSys() noexcept = default;

        LangSys(const LangSys &) = default;
        LangSys &operator=(const LangSys &) = default;
        LangSys(LangSys &&) noexcept = default;
        LangSys &operator=(LangSys &&) noexcept = default;

        /**
         * Creates a LangSys from binary encoding.
         *
         * @param in byte-stream positioned at start of LangSys table, must be in big-endian mode
         */
        LangSys(jau::io::ByteStream &in) noexcept {
            // Start reading
            if (!in.readU16(m_lookupOrder) ||
                !in.readU16(m_reqFeatureIndex) ||
                !in.readU16(m_featureCount))
            {
                invalidate();
                return;
            }
            if (m_featureCount > 0u) {
                const size_t count = m_featureCount;
                if(!reserve_noexcept(count, m_featureIndex)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t idx;
                    if (!in.readU16(idx)) {
                        invalidate();
                        return;
                    }
                    m_featureIndex.push_back(idx);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_lookupOrder = 0;
            m_reqFeatureIndex = 0;
            m_featureIndex.clear();
        }

      public:
        /// Offset16 to LookupOrder table, from beginning of LangSys table.
        constexpr uint16_t lookupOrder() const noexcept { return m_lookupOrder; }

        /// Index of required feature in FeatureList table, 0xFFFF = no required feature.
        constexpr uint16_t reqFeatureIndex() const noexcept { return m_reqFeatureIndex; }

        /// Number of feature indexes in this table.
        constexpr uint16_t featureCount() const noexcept { return m_featureCount; }

        /// Array of indexes into the FeatureList table.
        constexpr const std::vector<uint16_t> &featureIndexes() const noexcept { return m_featureIndex; }

        /// Returns the i-th feature index, 0 if out of range.
        constexpr uint16_t featureIndex(const size_t i) const noexcept {
            return i < m_featureIndex.size() ? m_featureIndex[i] : 0u;
        }

        /// Returns true if the given feature index is present in this table.
        constexpr bool featureIndexed(const uint16_t n) const noexcept {
            for (const uint16_t idx : m_featureIndex) {
                if (idx == n) {
                    return true;
                }
            }
            return false;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Lookup Order:      %u", m_lookupOrder);
            jau_append_string(sb, "\n             Req. Feature:        %u", m_reqFeatureIndex);
            jau_append_string(sb, "\n             Feature Count:     %u", m_featureCount);
            for (unsigned short i : m_featureIndex) {
                jau_append_string(sb, "\n             Feature Index:     %u", i);
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const LangSys &v) {
        out << v.toString();
        return out;
    }
}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LANGSYS_HPP_
