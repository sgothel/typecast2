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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_BASE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_BASE_HPP_

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Baseline table - 'BASE'
     *
     * The BASE table defines a common baseline for the font with respect to horizontal writing.
     * It specifies, for each axis, a list of baseline tags and scripts with their baseline
     * coordinates and min/max values.
     *
     * Converted from Java `BaseTable`, whose nested classes are converted to nested C++ classes here.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
     * @see Table
     */
    class BaseTable final : public Table<BaseTable> {
      public:
        /**
         * Baseline coordinate
         *
         * A baseline coordinate, either a simple coordinate (format 1),
         * a reference to another glyph and coordinate point (format 2),
         * or a reference to a device table (format 3).
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseCoord : public Validity<BaseCoord> {
          public:
            BaseCoord() noexcept = default;

            BaseCoord(const BaseCoord &) noexcept = default;
            BaseCoord &operator=(const BaseCoord &) noexcept = default;
            BaseCoord(BaseCoord &&) noexcept = default;
            BaseCoord &operator=(BaseCoord &&) noexcept = default;

            /// Returns the baseline coordinate format, 1, 2 or 3.
            virtual uint16_t format() const noexcept = 0;

            /// Returns the coordinate value.
            virtual int16_t coordinate() const noexcept = 0;

            /**
             * Reads a Baseline coordinate from binary encoding.
             *
             * @param in byte-stream positioned at the start of this coordinate, must be in big-endian mode
             * @return the BaseCoord instance, or nullptr on unsupported format or read failure
             */
            static std::shared_ptr<BaseCoord> read(jau::io::ByteStream &in) noexcept;
        };

        /**
         * Baseline coordinate, Format 1
         *
         * A simple coordinate value.
         * @see BaseCoord
         */
        class BaseCoordFormat1 final : public BaseCoord {
          private:
            int16_t m_coordinate;

          public:
            BaseCoordFormat1() noexcept = default;

            BaseCoordFormat1(const BaseCoordFormat1 &) noexcept = default;
            BaseCoordFormat1 &operator=(const BaseCoordFormat1 &) noexcept = default;
            BaseCoordFormat1(BaseCoordFormat1 &&) noexcept = default;
            BaseCoordFormat1 &operator=(BaseCoordFormat1 &&) noexcept = default;

            /**
             * Creates a Baseline coordinate format 1 from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseCoordFormat1(jau::io::ByteStream &in) noexcept {
                if (in.readS16(m_coordinate)) {
                    setValid();
                }
            }

            constexpr uint16_t format() const noexcept override { return 1; }

            constexpr int16_t coordinate() const noexcept override { return m_coordinate; }
        };

        /**
         * Baseline coordinate, Format 2
         *
         * A coordinate value relative to a point on a reference glyph.
         * @see BaseCoord
         */
        class BaseCoordFormat2 final : public BaseCoord {
          private:
            int16_t m_coordinate;
            uint16_t m_referenceGlyph;
            uint16_t m_baseCoordPoint;

          public:
            BaseCoordFormat2() noexcept = default;

            BaseCoordFormat2(const BaseCoordFormat2 &) noexcept = default;
            BaseCoordFormat2 &operator=(const BaseCoordFormat2 &) noexcept = default;
            BaseCoordFormat2(BaseCoordFormat2 &&) noexcept = default;
            BaseCoordFormat2 &operator=(BaseCoordFormat2 &&) noexcept = default;

            /**
             * Creates a Baseline coordinate format 2 from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseCoordFormat2(jau::io::ByteStream &in) noexcept {
                if (in.readS16(m_coordinate) &&
                    in.readU16(m_referenceGlyph) &&
                    in.readU16(m_baseCoordPoint)) {
                    setValid();
                }
            }

            constexpr uint16_t format() const noexcept override { return 2; }

            constexpr int16_t coordinate() const noexcept override { return m_coordinate; }

            constexpr uint16_t referenceGlyph() const noexcept { return m_referenceGlyph; }

            constexpr uint16_t baseCoordPoint() const noexcept { return m_baseCoordPoint; }
        };

        /**
         * Baseline coordinate, Format 3
         *
         * A coordinate value relative to a device table.
         * @see BaseCoord
         */
        class BaseCoordFormat3 final : public BaseCoord {
          private:
            int16_t m_coordinate;
            uint16_t m_deviceTableOffset;

          public:
            BaseCoordFormat3() noexcept = default;

            BaseCoordFormat3(const BaseCoordFormat3 &) noexcept = default;
            BaseCoordFormat3 &operator=(const BaseCoordFormat3 &) noexcept = default;
            BaseCoordFormat3(BaseCoordFormat3 &&) noexcept = default;
            BaseCoordFormat3 &operator=(BaseCoordFormat3 &&) noexcept = default;

            /**
             * Creates a Baseline coordinate format 3 from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseCoordFormat3(jau::io::ByteStream &in) noexcept {
                if (in.readS16(m_coordinate) &&
                    in.readU16(m_deviceTableOffset)) {
                    setValid();
                }
            }

            constexpr uint16_t format() const noexcept override { return 3; }

            constexpr int16_t coordinate() const noexcept override { return m_coordinate; }

            constexpr uint16_t deviceTableOffset() const noexcept { return m_deviceTableOffset; }
        };

        /**
         * Feature min/max record
         *
         * Associates a feature tag with its min and max coordinate offsets.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class FeatMinMaxRecord final : public Validity<FeatMinMaxRecord>{
          private:
            uint32_t m_tag;
            uint16_t m_minCoordOffset;
            uint16_t m_maxCoordOffset;

          public:
            FeatMinMaxRecord() noexcept = default;

            FeatMinMaxRecord(const FeatMinMaxRecord &) noexcept = default;
            FeatMinMaxRecord &operator=(const FeatMinMaxRecord &) noexcept = default;
            FeatMinMaxRecord(FeatMinMaxRecord &&) noexcept = default;
            FeatMinMaxRecord &operator=(FeatMinMaxRecord &&) noexcept = default;

            /**
             * Creates a feature min/max record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            FeatMinMaxRecord(jau::io::ByteStream &in) noexcept {
                if (in.readU32Raw(m_tag) &&
                    in.readU16(m_minCoordOffset) &&
                    in.readU16(m_maxCoordOffset)) {
                    setValid();
                }
            }

            /// Feature tag as four-character code.
            constexpr uint32_t tag() const noexcept { return m_tag; }

            constexpr uint16_t minCoordOffset() const noexcept { return m_minCoordOffset; }

            constexpr uint16_t maxCoordOffset() const noexcept { return m_maxCoordOffset; }
        };

        /**
         * Min/max values of a baseline coordinate for a script or language system
         *
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class MinMax final : public Validity<MinMax>{
          private:
            uint16_t m_minCoordOffset;
            uint16_t m_maxCoordOffset;
            uint16_t m_featMinMaxCount;
            std::vector<FeatMinMaxRecord> m_featMinMaxRecords;

          public:
            MinMax() noexcept = default;

            MinMax(const MinMax &) = default;
            MinMax &operator=(const MinMax &) = default;
            MinMax(MinMax &&) noexcept = default;
            MinMax &operator=(MinMax &&) noexcept = default;

            /**
             * Creates a MinMax from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param minMaxOffset absolute offset of this MinMax within the table buffer
             */
            MinMax(jau::io::ByteStream &in, const uint32_t minMaxOffset) noexcept {
                if (in.seek(minMaxOffset) != minMaxOffset) {
                    return;
                }
                if (!in.readU16(m_minCoordOffset) ||
                    !in.readU16(m_maxCoordOffset) ||
                    !in.readU16(m_featMinMaxCount)) {
                    return;
                }
                const size_t count = m_featMinMaxCount;
                if (count > 0u && !reserve_noexcept(count, m_featMinMaxRecords)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    FeatMinMaxRecord record(in);
                    if (!record.isValid()) {
                        return;
                    }
                    m_featMinMaxRecords.push_back(record);
                }
                setValid();
            }

            constexpr uint16_t minCoordOffset() const noexcept { return m_minCoordOffset; }

            constexpr uint16_t maxCoordOffset() const noexcept { return m_maxCoordOffset; }

            constexpr uint16_t featMinMaxCount() const noexcept { return m_featMinMaxCount; }

            constexpr const std::vector<FeatMinMaxRecord> &featMinMaxRecords() const noexcept {
                return m_featMinMaxRecords;
            }
        };

        /**
         * Baseline coordinates of a script or language system
         *
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseValues final : public Validity<BaseValues> {
          private:
            uint16_t m_defaultIndex;
            uint16_t m_baseCoordCount;
            std::vector<uint16_t> m_baseCoordOffsets;
            std::vector<std::shared_ptr<BaseCoord>> m_baseCoords;

          public:
            BaseValues() noexcept = default;

            BaseValues(const BaseValues &) = default;
            BaseValues &operator=(const BaseValues &) = default;
            BaseValues(BaseValues &&) noexcept = default;
            BaseValues &operator=(BaseValues &&) noexcept = default;

            /**
             * Creates BaseValues from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param baseValuesOffset absolute offset of this BaseValues within the table buffer
             */
            BaseValues(jau::io::ByteStream &in, const uint32_t baseValuesOffset) noexcept {
                if (in.seek(baseValuesOffset) != baseValuesOffset) {
                    return;
                }
                if (!in.readU16(m_defaultIndex) ||
                    !in.readU16(m_baseCoordCount)) {
                    return;
                }
                const size_t count = m_baseCoordCount;
                if (!reserve_noexcept(count, m_baseCoordOffsets) ||
                    !reserve_noexcept(count, m_baseCoords)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t offset;
                    if (!in.readU16(offset)) {
                        return;
                    }
                    m_baseCoordOffsets.push_back(offset);
                }
                for (size_t i = 0; i < count; ++i) {
                    // Unsupported formats are skipped, mirroring the Java original which leaves the entry null.
                    m_baseCoords.push_back(BaseCoord::read(in));
                }
                setValid();
            }

          public:
            constexpr uint16_t defaultIndex() const noexcept { return m_defaultIndex; }

            constexpr uint16_t baseCoordCount() const noexcept { return m_baseCoordCount; }

            /// Base coordinate offsets, relative to the BaseValues offset.
            constexpr const std::vector<uint16_t> &baseCoordOffsets() const noexcept { return m_baseCoordOffsets; }

            /// Base coordinate records, nullptr entries for unsupported formats.
            constexpr const std::vector<std::shared_ptr<BaseCoord>> &baseCoords() const noexcept { return m_baseCoords; }

            std::string toString() const noexcept override {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "BaseValuesT: defaultIndex = %u, baseCoordCount = %u",
                                  m_defaultIndex, m_baseCoordCount);
                return sb;
            }
        };

        /**
         * Baseline language system record
         *
         * Associates a language system tag with its min/max offset.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseLangSysRecord final : public Validity<BaseLangSysRecord> {
          private:
            uint32_t m_baseLangSysTag;
            uint16_t m_minMaxOffset;

          public:
            BaseLangSysRecord() noexcept = default;

            BaseLangSysRecord(const BaseLangSysRecord &) noexcept = default;
            BaseLangSysRecord &operator=(const BaseLangSysRecord &) noexcept = default;
            BaseLangSysRecord(BaseLangSysRecord &&) noexcept = default;
            BaseLangSysRecord &operator=(BaseLangSysRecord &&) noexcept = default;

            /**
             * Creates a baseline language system record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseLangSysRecord(jau::io::ByteStream &in) noexcept {
                if (in.readU32Raw(m_baseLangSysTag) &&
                    in.readU16(m_minMaxOffset))
                {
                    setValid();
                }
            }

          public:
            /// Language system tag as four-character code.
            constexpr uint32_t baseLangSysTag() const noexcept { return m_baseLangSysTag; }

            constexpr uint16_t minMaxOffset() const noexcept { return m_minMaxOffset; }
        };

        /**
         * Baseline script
         *
         * Baseline values and min/max values of a single baseline script.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseScript final : public Validity<BaseScript> {
          private:
            uint32_t m_thisOffset;  ///< Absolute offset of this BaseScript within the table buffer
            uint16_t m_baseValuesOffset;
            uint16_t m_defaultMinMaxOffset;
            uint16_t m_baseLangSysCount;
            std::vector<BaseLangSysRecord> m_baseLangSysRecords;
            BaseValues m_baseValues;
            std::vector<MinMax> m_minMax;

          public:
            BaseScript() noexcept = default;

            BaseScript(const BaseScript &) = default;
            BaseScript &operator=(const BaseScript &) = default;
            BaseScript(BaseScript &&) noexcept = default;
            BaseScript &operator=(BaseScript &&) noexcept = default;

            /**
             * Creates a BaseScript from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param baseScriptOffset absolute offset of this BaseScript within the table buffer
             */
            BaseScript(jau::io::ByteStream &in, const uint32_t baseScriptOffset) noexcept
            : m_thisOffset(baseScriptOffset) {
                if (in.seek(baseScriptOffset) != baseScriptOffset) {
                    return;
                }
                if (!in.readU16(m_baseValuesOffset) ||
                    !in.readU16(m_defaultMinMaxOffset) ||
                    !in.readU16(m_baseLangSysCount)) {
                    return;
                }
                const size_t count = m_baseLangSysCount;
                if (!reserve_noexcept(count, m_baseLangSysRecords)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    BaseLangSysRecord record(in);
                    if (!record.isValid()) {
                        return;
                    }
                    m_baseLangSysRecords.push_back(record);
                }
                if (m_baseValuesOffset > 0u) {
                    BaseValues baseValues(in, baseScriptOffset + m_baseValuesOffset);
                    if (!baseValues.isValid()) {
                        return;
                    }
                    m_baseValues = std::move(baseValues);
                }
                if (!reserve_noexcept(count, m_minMax)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    MinMax minMax(in, baseScriptOffset + m_baseLangSysRecords[i].minMaxOffset());
                    if (!minMax.isValid()) {
                        return;
                    }
                    m_minMax.push_back(std::move(minMax));
                }
                setValid();
            }

          public:
            /// Absolute offset of this BaseScript within the table buffer
            constexpr uint32_t thisOffset() const noexcept { return m_thisOffset; }

            /// Offset of BaseValues, relative to thisOffset(), 0 if not present.
            constexpr uint16_t baseValuesOffset() const noexcept { return m_baseValuesOffset; }

            /// Offset of the default MinMax, relative to thisOffset().
            constexpr uint16_t defaultMinMaxOffset() const noexcept { return m_defaultMinMaxOffset; }

            constexpr uint16_t baseLangSysCount() const noexcept { return m_baseLangSysCount; }

            constexpr const std::vector<BaseLangSysRecord> &baseLangSysRecords() const noexcept {
                return m_baseLangSysRecords;
            }

            bool hasBaseValues() const noexcept { return m_baseValues.isValid(); }

            /// BaseValues or nullptr if baseValuesOffset() is 0.
            const BaseValues &baseValues() const noexcept {
                return m_baseValues;
            }

            /// MinMax records, one per baseLangSysRecords() entry.
            constexpr const std::vector<MinMax> &minMax() const noexcept { return m_minMax; }

            std::string toString() const noexcept final {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "\nBaseScript BaseScriptT%x", m_thisOffset);
                jau_append_string(sb, "\nBaseValuesT%x", m_thisOffset + m_baseValuesOffset);
                jau_append_string(sb, "\nMinMaxT%x", m_thisOffset + m_defaultMinMaxOffset);
                jau_append_string(sb, "\n%x", m_baseLangSysCount);
                //              for (int i = 0; i < _baseLangSysCount; ++i) {
                //                  sb.append("\n                          ; BaseScriptRecord[").append(i);
                //                  sb.append("]\n'").append(tagAsString(_baseScriptRecord[i].getBaseScriptTag())).append("'");
                //                  sb.append("\nBaseScriptT").append(Integer.toHexString(_thisOffset + _baseScriptRecord[i].getBaseScriptOffset()));
                //              }
                //              for (int i = 0; i < _baseScriptCount; ++i) {
                //                  sb.append("\n").append(_baseScripts[i].toString());
                //              }
                if (m_baseValues) {
                    jau_append_string(sb, "\n%s", m_baseValues);
                }
                return sb;
            }
        };

        /**
         * Baseline script record
         *
         * Associates a baseline script tag with its offset.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseScriptRecord final : public Validity<BaseScriptRecord> {
          private:
            uint32_t m_baseScriptTag;
            uint16_t m_baseScriptOffset;

          public:
            BaseScriptRecord() noexcept = default;

            BaseScriptRecord(const BaseScriptRecord &) noexcept = default;
            BaseScriptRecord &operator=(const BaseScriptRecord &) noexcept = default;
            BaseScriptRecord(BaseScriptRecord &&) noexcept = default;
            BaseScriptRecord &operator=(BaseScriptRecord &&) noexcept = default;

            /**
             * Creates a baseline script record from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             */
            BaseScriptRecord(jau::io::ByteStream &in) noexcept {
                if (in.readU32Raw(m_baseScriptTag) &&
                    in.readU16(m_baseScriptOffset))
                {
                    setValid();
                }
            }

          public:
            /// Baseline script tag as four-character code.
            constexpr uint32_t baseScriptTag() const noexcept { return m_baseScriptTag; }

            constexpr uint16_t baseScriptOffset() const noexcept { return m_baseScriptOffset; }
        };

        /**
         * Baseline script list
         *
         * The list of baseline scripts of an axis.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseScriptList final : public Validity<BaseScriptList> {
          private:
            uint32_t m_thisOffset;  ///< Absolute offset of this BaseScriptList within the table buffer
            uint16_t m_baseScriptCount;
            std::vector<BaseScriptRecord> m_baseScriptRecords;
            std::vector<BaseScript> m_baseScripts;

          public:
            BaseScriptList() noexcept = default;

            BaseScriptList(const BaseScriptList &) = default;
            BaseScriptList &operator=(const BaseScriptList &) = default;
            BaseScriptList(BaseScriptList &&) noexcept = default;
            BaseScriptList &operator=(BaseScriptList &&) noexcept = default;

            /**
             * Creates a BaseScriptList from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param baseScriptListOffset absolute offset of this BaseScriptList within the table buffer
             */
            BaseScriptList(jau::io::ByteStream &in, const uint32_t baseScriptListOffset) noexcept
            : m_thisOffset(baseScriptListOffset) {
                if (in.seek(baseScriptListOffset) != baseScriptListOffset) {
                    return;
                }
                if (!in.readU16(m_baseScriptCount)) {
                    return;
                }
                const size_t count = m_baseScriptCount;
                if (!reserve_noexcept(count, m_baseScriptRecords) ||
                    !reserve_noexcept(count, m_baseScripts)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    BaseScriptRecord record(in);
                    if (!record.isValid()) {
                        return;
                    }
                    m_baseScriptRecords.push_back(record);
                }
                for (size_t i = 0; i < count; ++i) {
                    BaseScript script(in, baseScriptListOffset + m_baseScriptRecords[i].baseScriptOffset());
                    if (!script.isValid()) {
                        return;
                    }
                    m_baseScripts.push_back(std::move(script));
                }
                setValid();
            }

          public:
            /// Absolute offset of this BaseScriptList within the table buffer
            constexpr uint32_t thisOffset() const noexcept { return m_thisOffset; }

            constexpr uint16_t baseScriptCount() const noexcept { return m_baseScriptCount; }

            constexpr const std::vector<BaseScriptRecord> &baseScriptRecords() const noexcept {
                return m_baseScriptRecords;
            }

            constexpr const std::vector<BaseScript> &baseScripts() const noexcept { return m_baseScripts; }

            std::string toString() const noexcept final {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "\nBaseScriptList BaseScriptListT%x", m_thisOffset);
                jau_append_string(sb, "\n%x", m_baseScriptCount);
                for (size_t i = 0; i < m_baseScriptRecords.size(); ++i) {
                    jau_append_string(sb, "\n                          ; BaseScriptRecord[%u]", uint32_t(i));
                    jau_append_string(sb, "\n'%s'", misc::toStringTag(m_baseScriptRecords[i].baseScriptTag()));
                    jau_append_string(sb, "\nBaseScriptT%x", m_thisOffset + m_baseScriptRecords[i].baseScriptOffset());
                }
                for (const auto & m_baseScript : m_baseScripts) {
                    jau_append_string(sb, "\n%s", m_baseScript.toString());
                }
                return sb;
            }
        };

        /**
         * Baseline tag list
         *
         * The list of baseline identification tags of an axis.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class BaseTagList final : public Validity<BaseTagList> {
          private:
            uint32_t m_thisOffset;  ///< Absolute offset of this BaseTagList within the table buffer
            uint16_t m_baseTagCount;
            std::vector<uint32_t> m_baselineTags;

          public:
            BaseTagList() noexcept = default;

            BaseTagList(const BaseTagList &) = default;
            BaseTagList &operator=(const BaseTagList &) = default;
            BaseTagList(BaseTagList &&) noexcept = default;
            BaseTagList &operator=(BaseTagList &&) noexcept = default;

            /**
             * Creates a BaseTagList from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param baseTagListOffset absolute offset of this BaseTagList within the table buffer
             */
            BaseTagList(jau::io::ByteStream &in, const uint32_t baseTagListOffset) noexcept
            : m_thisOffset(baseTagListOffset) {
                if (in.seek(baseTagListOffset) != baseTagListOffset) {
                    return;
                }
                if (!in.readU16(m_baseTagCount)) {
                    return;
                }
                const size_t count = m_baseTagCount;
                if (!reserve_noexcept(count, m_baselineTags)) {
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint32_t tag;
                    if (!in.readU32Raw(tag)) {
                        return;
                    }
                    m_baselineTags.push_back(tag);
                }
                setValid();
            }

          public:
            /// Absolute offset of this BaseTagList within the table buffer
            constexpr uint32_t thisOffset() const noexcept { return m_thisOffset; }

            constexpr uint16_t baseTagCount() const noexcept { return m_baseTagCount; }

            /// Baseline tags as four-character codes.
            constexpr const std::vector<uint32_t> &baselineTags() const noexcept { return m_baselineTags; }

            std::string toString() const noexcept final {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "\nBaseTagList BaseTagListT%x", m_thisOffset);
                jau_append_string(sb, "\n%x", m_baseTagCount);
                for (unsigned int m_baselineTag : m_baselineTags) {
                    jau_append_string(sb, "\n'%s'", misc::toStringTag(m_baselineTag));
                }
                return sb;
            }
        };

        /**
         * Baseline axis
         *
         * A single axis of the 'BASE' table, i.e. a baseline tag list and a baseline script list.
         * @see https://learn.microsoft.com/en-us/typography/opentype/spec/base
         */
        class Axis final : public Validity<Axis> {
          private:
            uint32_t m_thisOffset;  ///< Absolute offset of this Axis within the table buffer
            uint16_t m_baseTagListOffset;
            uint16_t m_baseScriptListOffset;
            BaseTagList m_baseTagList;
            BaseScriptList m_baseScriptList;

          public:
            Axis() noexcept = default;

            Axis(const Axis &) = default;
            Axis &operator=(const Axis &) = default;
            Axis(Axis &&) noexcept = default;
            Axis &operator=(Axis &&) noexcept = default;

            /**
             * Creates an Axis from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param axisOffset absolute offset of this Axis within the table buffer
             */
            Axis(jau::io::ByteStream &in, const uint32_t axisOffset) noexcept
            : m_thisOffset(axisOffset) {
                if (in.seek(axisOffset) != axisOffset) {
                    return;
                }
                if (!in.readU16(m_baseTagListOffset) ||
                    !in.readU16(m_baseScriptListOffset)) {
                    return;
                }
                if (m_baseTagListOffset != 0u) {
                    BaseTagList baseTagList(in, axisOffset + m_baseTagListOffset);
                    if (!baseTagList.isValid()) {
                        return;
                    }
                    m_baseTagList = std::move(baseTagList);
                }
                if (m_baseScriptListOffset != 0u) {
                    BaseScriptList baseScriptList(in, axisOffset + m_baseScriptListOffset);
                    if (!baseScriptList.isValid()) {
                        return;
                    }
                    m_baseScriptList = std::move(baseScriptList);
                }
                setValid();
            }

          public:
            /// Absolute offset of this Axis within the table buffer
            constexpr uint32_t thisOffset() const noexcept { return m_thisOffset; }

            /// Offset of BaseTagList, relative to thisOffset(), 0 if not present.
            constexpr uint16_t baseTagListOffset() const noexcept { return m_baseTagListOffset; }

            /// Offset of BaseScriptList, relative to thisOffset(), 0 if not present.
            constexpr uint16_t baseScriptListOffset() const noexcept { return m_baseScriptListOffset; }

            bool hasBaseTagList() const noexcept { return m_baseTagList.isValid(); }

            /// BaseTagList or nullptr if baseTagListOffset() is 0.
            const BaseTagList &baseTagList() const noexcept { return m_baseTagList; }

            bool hasBaseScriptList() const noexcept { return m_baseScriptList.isValid(); }

            /// BaseScriptList or nullptr if baseScriptListOffset() is 0.
            const BaseScriptList &baseScriptList() const noexcept { return m_baseScriptList; }

            std::string toString() const noexcept final {
                std::string sb;
                jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
                jau_append_string(sb, "\nAxis AxisT%x", m_thisOffset);
                jau_append_string(sb, "\nBaseTagListT%x", m_thisOffset + m_baseTagListOffset);
                jau_append_string(sb, "\nBaseScriptListT%x", m_thisOffset + m_baseScriptListOffset);
                if (m_baseTagList) {
                    jau_append_string(sb, "\n%s", m_baseTagList);
                }
                if (m_baseScriptList) {
                    jau_append_string(sb, "\n%s", m_baseScriptList);
                }
                return sb;
            }
        };

      private:
        uint32_t m_version;
        uint16_t m_horizAxisOffset;
        uint16_t m_vertAxisOffset;
        Axis m_horizAxis;
        Axis m_vertAxis;

      public:
        BaseTable() noexcept = default;

        BaseTable(BaseTable &&) noexcept = default;
        BaseTable &operator=(BaseTable &&) noexcept = default;

        /**
         * Creates a 'BASE' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length total table length in bytes
         */
        BaseTable(jau::io::ByteStream &in, const uint32_t length) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            // Load entire table into a buffer, since the axes are accessed via absolute offsets
            io::secure_vector<uint8_t> buffer;
            if (!resize_noexcept(length, buffer) || length != in.read(buffer.data(), length)) {
                invalidate();
                return;
            }
            jau::io::ByteStream_SecMemory dis(std::move(buffer), jau::io::iomode_t::read, lb_endian_t::big);

            if (!dis.readU32(m_version) ||
                !dis.readU16(m_horizAxisOffset) ||
                !dis.readU16(m_vertAxisOffset)) {
                invalidate();
                return;
            }
            if (m_horizAxisOffset != 0u) {
                Axis horizAxis(dis, m_horizAxisOffset);
                if (!horizAxis.isValid()) {
                    invalidate();
                    return;
                }
                m_horizAxis = std::move(horizAxis);
            }
            if (m_vertAxisOffset != 0u) {
                Axis vertAxis(dis, m_vertAxisOffset);
                if (!vertAxis.isValid()) {
                    invalidate();
                    return;
                }
                m_vertAxis = std::move(vertAxis);
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_horizAxis.invalidate();
            m_vertAxis.invalidate();
        }

      public:
        constexpr uint32_t type() const noexcept final { return BASE; }

        /// Raw version value as unsigned 16.16 fixed-point.
        constexpr uint32_t versionNumber() const noexcept { return m_version; }

        /// Version as float, converted from the unsigned 16.16 fixed-point value.
        constexpr float version() const noexcept { return float(m_version) / 65536.0f; }

        /// Offset of the horizontal axis, 0 if not present.
        constexpr uint16_t horizAxisOffset() const noexcept { return m_horizAxisOffset; }

        /// Offset of the vertical axis, 0 if not present.
        constexpr uint16_t vertAxisOffset() const noexcept { return m_vertAxisOffset; }

        bool hasHorizAxis() const noexcept { return m_horizAxis.isValid(); }

        /// Horizontal Axis or nullptr if horizAxisOffset() is 0.
        const Axis &horizAxis() const noexcept { return m_horizAxis; }

        bool hasVertAxis() const noexcept { return m_vertAxis.isValid(); }

        /// Vertical Axis or nullptr if vertAxisOffset() is 0.
        const Axis &vertAxis() const noexcept { return m_vertAxis; }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "; 'BASE' Table - Baseline\n;-------------------------------------\n\n");
            jau_append_string(sb, "BASEHeader BASEHeaderT%x", 0u);
            jau_append_string(sb, "\n%x", m_version);
            jau_append_string(sb, "\nAxisT%x", m_horizAxisOffset);
            jau_append_string(sb, "\nAxisT%x", m_vertAxisOffset);
            if (m_horizAxis) {
                jau_append_string(sb, "\n%s", m_horizAxis);
            }
            if (m_vertAxis) {
                jau_append_string(sb, "\n%s", m_vertAxis);
            }
            return sb;
        }
    };

    inline std::shared_ptr<BaseTable::BaseCoord> BaseTable::BaseCoord::read(jau::io::ByteStream &in) noexcept {
        uint16_t format;
        if (!in.readU16(format)) {
            return nullptr;
        }
        std::shared_ptr<BaseCoord> coord = nullptr;
        if (1u == format) {
            std::shared_ptr<BaseCoordFormat1> c1 = nullptr;
            if (do_noexcept([&]() { c1 = std::make_shared<BaseCoordFormat1>(in); }) && c1->isValid()) {
                coord = c1;
            }
        } else if (2u == format) {
            std::shared_ptr<BaseCoordFormat2> c2 = nullptr;
            if (do_noexcept([&]() { c2 = std::make_shared<BaseCoordFormat2>(in); }) && c2->isValid()) {
                coord = c2;
            }
        } else if (3u == format) {
            std::shared_ptr<BaseCoordFormat3> c3 = nullptr;
            if (do_noexcept([&]() { c3 = std::make_shared<BaseCoordFormat3>(in); }) && c3->isValid()) {
                coord = c3;
            }
        }
        return coord;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_BASE_HPP_
