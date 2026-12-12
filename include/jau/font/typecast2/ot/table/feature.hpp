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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_FEATURE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_FEATURE_HPP_

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>

#include <jau/font/typecast2/ot/table/langsys.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Feature record of the 'GSUB'/'GPOS' FeatureList table
     *
     * A single record of the FeatureList table, storing a feature tag
     * along with an offset to the corresponding Feature table.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see Feature
     */
    class FeatureRecord final {
      private:
        bool m_valid = false;
        uint32_t m_tag;     ///< 4-character feature tag, big-endian
        uint16_t m_offset;  ///< Offset16 to Feature table, from beginning of FeatureList table

      public:
        FeatureRecord(const FeatureRecord &) noexcept = default;
        FeatureRecord &operator=(const FeatureRecord &) noexcept = default;
        FeatureRecord(FeatureRecord &&) noexcept = default;
        FeatureRecord &operator=(FeatureRecord &&) noexcept = default;

        /**
         * Creates a FeatureRecord from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        FeatureRecord(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU32Raw(m_tag) &&
                      in.readU16(m_offset);
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// 4-character feature tag, big-endian.
        constexpr uint32_t tag() const noexcept { return m_tag; }

        /// Offset16 to Feature table, from beginning of FeatureList table.
        constexpr uint16_t offset() const noexcept { return m_offset; }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Feature Tag:       %s", misc::toStringTag(m_tag));
            jau_append_string(sb, "\n             Offset:            %u", m_offset);
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const FeatureRecord &v) {
        out << v.toString();
        return out;
    }

    /**
     * Feature table of the 'GSUB'/'GPOS' FeatureList table
     *
     * A feature table contains the feature parameters and the array of
     * lookup indexes to be applied when the feature is activated.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     */
    class Feature final : public Validity<Feature> {
      private:
        uint16_t m_featureParams;                 ///< Offset16 to feature parameters table, from beginning of Feature table, 0 = NULL
        uint16_t m_lookupCount;                   ///< Number of lookup indexes in this table
        std::vector<uint16_t> m_lookupListIndex;  ///< Array of indexes into the LookupList table

      public:
        Feature(const Feature &) = default;
        Feature &operator=(const Feature &) = default;
        Feature(Feature &&) noexcept = default;
        Feature &operator=(Feature &&) noexcept = default;

        /**
         * Creates a Feature from binary encoding.
         *
         * @param in byte-stream positioned at start of Feature table, must be in big-endian mode
         */
        Feature(jau::io::ByteStream &in) noexcept {
            // Start reading
            if (!in.readU16(m_featureParams) ||
                !in.readU16(m_lookupCount))
            {
                invalidate();
                return;
            }
            if (m_lookupCount > 0u) {
                const size_t count = m_lookupCount;
                if(!reserve_noexcept(count, m_lookupListIndex)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t idx;
                    if (!in.readU16(idx)) {
                        invalidate();
                        return;
                    }
                    m_lookupListIndex.push_back(idx);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_featureParams = 0;
            m_lookupCount = 0;
            m_lookupListIndex.clear();
        }
      public:
        /// Offset16 to feature parameters table, from beginning of Feature table, 0 = NULL.
        constexpr uint16_t featureParams() const noexcept { return m_featureParams; }

        /// Number of lookup indexes in this table.
        constexpr uint16_t lookupCount() const noexcept { return m_lookupCount; }

        /// Array of indexes into the LookupList table.
        constexpr const std::vector<uint16_t> &lookupListIndexes() const noexcept { return m_lookupListIndex; }

        /// Returns the i-th lookup list index, 0 if out of range.
        constexpr uint16_t lookupListIndex(const size_t i) const noexcept {
            return i < m_lookupListIndex.size() ? m_lookupListIndex[i] : 0u;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Feature Params:    %u", m_featureParams);
            jau_append_string(sb, "\n             Lookup Count:        %u", m_lookupCount);
            for (uint16_t i : m_lookupListIndex) {
                jau_append_string(sb, "\n             Lookup Index:      %u", i);
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const Feature &v) {
        out << v.toString();
        return out;
    }

    /**
     * FeatureList table of the 'GSUB'/'GPOS' table
     *
     * The FeatureList table stores the list of features and their corresponding
     * Feature tables, referenced by 4-character feature tags.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/openlayout
     * @see FeatureRecord
     * @see Feature
     */
    class FeatureList final {
      private:
        bool m_valid = false;
        uint16_t m_featureCount;  ///< Number of FeatureRecords
        std::vector<FeatureRecord> m_featureRecords;
        std::vector<Feature> m_features;

      public:
        /// Dummy default ctor
        FeatureList() noexcept = default;

        FeatureList(const FeatureList &) = default;
        FeatureList &operator=(const FeatureList &) = default;
        FeatureList(FeatureList &&) noexcept = default;
        FeatureList &operator=(FeatureList &&) noexcept = default;

        void invalidated() noexcept {
            m_valid = false;
            m_featureCount = 0;
            m_featureRecords.clear();
            m_features.clear();
        }

        /**
         * Reads a FeatureList from binary encoding.
         *
         * The byte-stream must cover the complete 'GSUB'/'GPOS' table, the
         * offset is relative to the beginning of that table.
         *
         * @param in byte-stream covering the complete layout table, must be in big-endian mode
         * @param offset offset to FeatureList table, from beginning of layout table
         */
        bool read(jau::io::ByteStream &in, const size_t offset) noexcept {
            invalidated();

            // Ensure we're in the right place
            if (in.seek(offset) != offset) {
                invalidated();
                return false;
            }

            // Start reading
            if (!in.readU16(m_featureCount)) {
                invalidated();
                return false;
            }
            if (m_featureCount > 0u) {
                const size_t count = m_featureCount;
                if(!reserve_noexcept(count, m_featureRecords)) {
                    invalidated();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    FeatureRecord record(in);
                    if (!record.isValid()) {
                        invalidated();
                        return false;
                    }
                    m_featureRecords.push_back(record);
                }
            }
            if (m_featureCount > 0u) {
                const size_t count = m_featureCount;
                if(!reserve_noexcept(count, m_features)) {
                    invalidated();
                    return false;
                }
                for (size_t i = 0; i < count; ++i) {
                    const size_t featureOffset = offset + m_featureRecords[i].offset();
                    if (in.seek(featureOffset) != featureOffset) {
                        invalidated();
                        return false;
                    }
                    Feature feature(in);
                    if (!feature.isValid()) {
                        invalidated();
                        return false;
                    }
                    m_features.push_back(std::move(feature));
                }
            }
            m_valid = true;
            return true;
        }

        /// Returns true if valid, i.e. all fields read successfully.
        bool isValid() const noexcept { return m_valid; }

        /// Number of FeatureRecords.
        constexpr uint16_t featureCount() const noexcept { return m_featureCount; }

        /// Array of FeatureRecords.
        constexpr const std::vector<FeatureRecord> &featureRecords() const noexcept { return m_featureRecords; }

        /// Returns the i-th Feature record, nullptr if out of range.
        const FeatureRecord *featureRecord(const size_t i) const noexcept {
            return i < m_featureRecords.size() ? &m_featureRecords[i] : nullptr;
        }

        /// Returns the i-th Feature table, nullptr if out of range.
        const Feature *feature(const size_t i) const noexcept {
            return i < m_features.size() ? &m_features[i] : nullptr;
        }

        /**
         * Finds the Feature table for the given 4-character feature tag,
         * if indexed by the given LangSys table.
         *
         * @param langSys language system table to test the feature index against
         * @param tag 4-character feature tag, e.g. "liga"
         * @return pointer to the corresponding Feature table, nullptr if not found,
         *         not indexed by langSys, or tag length != 4
         */
        const Feature *findFeature(const LangSys &langSys, const std::string_view tag) const noexcept {
            if (tag.size() != 4) {
                return nullptr;
            }
            const uint32_t tagVal = misc::fromStringTag(tag);
            for (size_t i = 0; i < m_featureRecords.size(); ++i) {
                if (m_featureRecords[i].tag() == tagVal) {
                    if (langSys.featureIndexed(uint16_t(i))) {
                        return &m_features[i];
                    }
                }
            }
            return nullptr;
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "             Feature Count:     %u", m_featureCount);
            jau_append_string(sb, "\n             Feature Records:");
            for (const FeatureRecord &r : m_featureRecords) {
                jau_append_string(sb, "\n%s", r.toString());
            }
            for (size_t i = 0; i < m_features.size(); ++i) {
                jau_append_string(sb, "\n\n             Feature %s\n%s", misc::toStringTag(m_featureRecords[i].tag()), m_features[i].toString());
            }
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const FeatureList &v) {
        out << v.toString();
        return out;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_FEATURE_HPP_
