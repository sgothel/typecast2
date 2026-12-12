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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_CMAP_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_CMAP_HPP_

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/id.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Character-to-glyph mapping subtable
     *
     * Abstract base class of the 'cmap' subtable formats 0, 2, 4, 6 and 12,
     * any other format is handled by CmapFormatUnknown.
     *
     * @see Cmap
     */
    class CmapFormat : public Validity<CmapFormat> {
      public:
        /**
         * Character code range of a mapping subtable
         *
         * @see CmapFormat
         */
        class Range final {
          private:
            uint32_t m_startCode;
            uint32_t m_endCode;

          public:
            Range() noexcept = default;

            Range(const Range &) noexcept = default;
            Range &operator=(const Range &) noexcept = default;
            Range(Range &&) noexcept = default;
            Range &operator=(Range &&) noexcept = default;

            constexpr Range(const uint32_t startCode, const uint32_t endCode) noexcept
            : m_startCode(startCode), m_endCode(endCode) { }

            /// First character code of the range
            constexpr uint32_t startCode() const noexcept { return m_startCode; }

            /// Last character code of the range, inclusive
            constexpr uint32_t endCode() const noexcept { return m_endCode; }

            /// number of character code, i.e. range: `endCode() - startCode() + 1`.
            constexpr uint32_t count() const noexcept { return m_endCode - m_startCode + 1; }
        };

        CmapFormat() noexcept = default;

        CmapFormat(const CmapFormat &) noexcept = default;
        CmapFormat &operator=(const CmapFormat &) noexcept = default;
        CmapFormat(CmapFormat &&) noexcept = default;
        CmapFormat &operator=(CmapFormat &&) noexcept = default;

        /**
         * The format version.
         *
         * @see CmapFormat0
         * @see CmapFormat2
         * @see CmapFormat4
         * @see CmapFormat6
         * @see CmapFormat12
         */
        virtual uint16_t format() const noexcept = 0;

        /**
         * The length in bytes of the subtable.
         *
         * Note: `uint16_t` for the formats 0, 2, 4 and 6, `uint32_t` for format 12,
         * widened to `uint32_t` here for the polymorphic interface.
         */
        virtual uint32_t length() const noexcept = 0;

        /**
         * The language ID.
         *
         * Note: `uint16_t` for the formats 0, 2, 4 and 6, `uint32_t` for format 12,
         * widened to `uint32_t` here for the polymorphic interface.
         */
        virtual uint32_t language() const noexcept = 0;

        /// Number of character code ranges covered by this subtable.
        virtual uint32_t rangeCount() const noexcept = 0;

        /**
         * Returns the range at the given index.
         *
         * @param index index of the range, must be below rangeCount()
         * @return the range, a default-constructed Range{} if index is out of range
         */
        virtual Range range(const size_t index) const noexcept = 0;

        /**
         * Maps the given character to the index of the glyph to use for this
         * character.
         *
         * @param charCode the character code to map
         * @return the uint16_t glyph index, 0 if the character code is not mapped
         *
         * @see GlyfTable
         */
        virtual uint16_t mapCharCode(const uint32_t charCode) const noexcept = 0;

        /**
         * Reads the subtable of the given format from binary encoding.
         *
         * The byte-stream must be positioned right after the format selector,
         * i.e. on the `length` field of the subtable.
         *
         * @param format the subtable format
         * @param in byte-stream, must be in big-endian mode
         * @return the CmapFormat instance, or nullptr on read failure
         */
        static std::shared_ptr<CmapFormat> create(const uint16_t format, jau::io::ByteStream &in) noexcept;

        /// Returns a string representation of this subtable.
        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "    format:         %u", format());
            jau_append_string(sb, "\n    length:         %u", length());
            jau_append_string(sb, "\n    language:       %u", language());
            return sb;
        }
    };
    typedef std::shared_ptr<CmapFormat> CmapFormatSRef;

    /**
     * Format 0: Byte encoding table
     *
     * Simple Macintosh cmap table, mapping only the ASCII character set to glyphs.
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cmap#format-0-byte-encoding-table
     * @see CmapFormat
     */
    class CmapFormat0 final : public CmapFormat {
      private:
        uint16_t m_length;
        uint16_t m_language;
        std::array<uint8_t, 256> m_glyphIdArray;

      public:
        CmapFormat0(const CmapFormat0 &) noexcept = default;
        CmapFormat0 &operator=(const CmapFormat0 &) noexcept = default;
        CmapFormat0(CmapFormat0 &&) noexcept = default;
        CmapFormat0 &operator=(CmapFormat0 &&) noexcept = default;

        /**
         * Creates a CmapFormat0 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormat0(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_length) ||
                !in.readU16(m_language))
            {
                invalidate();
                return;
            }
            const size_t count = m_glyphIdArray.size();
            if (count != in.read(&m_glyphIdArray[0], count)) {
                invalidate();
                return;
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_length = 0;
            m_language = 0;
            m_glyphIdArray.fill(0);
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormat0>(); }

        uint16_t format() const noexcept final { return 0u; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        constexpr uint32_t rangeCount() const noexcept final { return 1u; }

        constexpr Range range(const size_t index) const noexcept final {
            return 0u == index ? Range{ 0u, 255u } : Range{};
        }

        /// glyphIdArray, glyph index for the character code
        constexpr const std::array<uint8_t, 256> &glyphIdArray() const noexcept { return m_glyphIdArray; }

        uint16_t mapCharCode(const uint32_t charCode) const noexcept final {
            return charCode < 256u ? uint32_t(m_glyphIdArray[charCode]) : 0u;
        }

        std::string toString() const noexcept final {
            std::string sb = CmapFormat::toString();
            jau_append_string(sb, "\n    glyphIdArray:");
            for (size_t i = 0; i < m_glyphIdArray.size(); ++i) {
                if (0u == i % 16u) {
                    jau_append_string(sb, "\n      ");
                }
                jau_append_string(sb, "%3u ", uint32_t(m_glyphIdArray[i]));
            }
            jau_append_string(sb, "\n");
            return sb;
        }
    };

    /**
     * Format 2: High-byte mapping through table
     *
     * Multi-byte mapping scheme, used for Asian TrueType fonts.
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cmap#format-2-high-byte-mapping-through-table
     * @see CmapFormat
     */
    class CmapFormat2 final : public CmapFormat {
      private:
        /**
         * Single subheader record of the format 2 subtable
         *
         * @see CmapFormat2
         */
        class SubHeader final : public Validity<SubHeader>{
          private:
            uint16_t m_firstCode;      ///< uint16 First valid low byte for this SubHeader
            uint16_t m_entryCount;     ///< uint16 Number of valid low bytes for this SubHeader
            int16_t m_idDelta;         ///< sint16 Glyph index delta, modulo 65536
            uint16_t m_idRangeOffset;  ///< uint16 Offset into glyph index array, or 0
            uint32_t m_arrayIndex;     ///< computed index into glyph index array

          public:
            SubHeader() noexcept = default;

            SubHeader(const SubHeader &) noexcept = default;
            SubHeader &operator=(const SubHeader &) noexcept = default;
            SubHeader(SubHeader &&) noexcept = default;
            SubHeader &operator=(SubHeader &&) noexcept = default;

            /**
             * Creates a SubHeader from binary encoding.
             *
             * @param in byte-stream, must be in big-endian mode
             * @param pos stream position before this subheader, see CmapFormat2
             * @param indexArrayOffset stream position of the glyph index array
             */
            SubHeader(jau::io::ByteStream &in, const size_t pos, const size_t indexArrayOffset) noexcept {
                if (in.readU16(m_firstCode) &&
                    in.readU16(m_entryCount) &&
                    in.readS16(m_idDelta) &&
                    in.readU16(m_idRangeOffset)) {
                    // Calculate the relative offset into the glyph index array
                    const size_t off = pos + 8 + m_idRangeOffset;
                    m_arrayIndex = off >= indexArrayOffset ? uint32_t((off - indexArrayOffset) / 2u) : 0u;
                    setValid();
                }
            }

            constexpr uint16_t firstCode() const noexcept { return m_firstCode; }
            constexpr uint16_t entryCount() const noexcept { return m_entryCount; }
            constexpr int16_t idDelta() const noexcept { return m_idDelta; }
            constexpr uint16_t idRangeOffset() const noexcept { return m_idRangeOffset; }

            /// Computed index into the glyph index array of the glyph corresponding to firstCode
            constexpr uint32_t arrayIndex() const noexcept { return m_arrayIndex; }
        };

        uint16_t m_length;
        uint16_t m_language;
        std::array<uint16_t, 256> m_subHeaderKeys;  ///< uint16[256], value is subHeader index * 8
        std::vector<SubHeader> m_subHeaders;
        std::vector<uint16_t> m_glyphIndexArray;  ///< uint16, low byte mapping of 2-byte characters

      public:
        CmapFormat2(const CmapFormat2 &) = default;
        CmapFormat2 &operator=(const CmapFormat2 &) = default;
        CmapFormat2(CmapFormat2 &&) noexcept = default;
        CmapFormat2 &operator=(CmapFormat2 &&) noexcept = default;

        /**
         * Creates a CmapFormat2 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormat2(jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_length = 0;
            m_language = 0;
            m_subHeaderKeys.fill(0);
            m_subHeaders.clear();
            m_glyphIndexArray.clear();
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormat2>(); }

        uint16_t format() const noexcept final { return 2u; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        uint32_t rangeCount() const noexcept final { return uint32_t(m_subHeaders.size()); }

        Range range(const size_t index) const noexcept final {
            if (index >= m_subHeaders.size()) {
                return Range{};
            }
            const SubHeader &sh = m_subHeaders[index];

            // Find the high-byte (if any)
            uint32_t highByte = 0u;
            if (0u != index) {
                const size_t keyCount = m_subHeaderKeys.size();
                for (size_t i = 0; i < keyCount; ++i) {
                    if (m_subHeaderKeys[i] / 8u == index) {
                        highByte = uint32_t(i) << 8;
                        break;
                    }
                }
            }

            return Range(sh.firstCode() | highByte,
                         (sh.firstCode() + sh.entryCount() - 1u) | highByte);
        }

        /// subHeaderKeys, value is subHeader index * 8
        constexpr const std::array<uint16_t, 256> &subHeaderKeys() const noexcept { return m_subHeaderKeys; }

        constexpr const std::vector<SubHeader> &subHeaders() const noexcept { return m_subHeaders; }

        constexpr const std::vector<uint16_t> &glyphIndexArray() const noexcept { return m_glyphIndexArray; }

        uint16_t mapCharCode(const uint32_t charCode) const noexcept final;

        std::string toString() const noexcept final;
    };

    /**
     * Format 4: Segment mapping to delta values
     *
     * This is the standard character-to-glyph-index mapping table for the Windows
     * platform for fonts that support Unicode BMP characters.
     *
     * This format is used when the character codes for the characters represented
     * by a font fall into several contiguous ranges, possibly with holes in some or
     * all of the ranges (that is, some of the codes in a range may not have a
     * representation in the font). The format-dependent data is divided into three
     * parts, which must occur in the following order:
     *
     * 1. A four-word header gives parameters for an optimized search of the segment list;
     * 2. Four parallel arrays describe the segments (one segment for each contiguous range of codes);
     * 3. A variable-length array of glyph IDs (unsigned words).
     *
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cmap#format-4-segment-mapping-to-delta-values
     * @see CmapFormat
     */
    class CmapFormat4 final : public CmapFormat {
      private:
        uint16_t m_length;                      ///< uint16 length in bytes of the subtable
        uint16_t m_language;                    ///< uint16 language
        uint16_t m_segCountX2;                  ///< uint16 2 * segCount
        uint16_t m_searchRange;                 ///< uint16 2 * (2**floor(log2(segCount)))
        uint16_t m_entrySelector;               ///< uint16 log2(searchRange/2)
        uint16_t m_rangeShift;                  ///< uint16 2 * segCount - searchRange
        std::vector<uint16_t> m_endCode;        ///< uint16[segCount] end characterCode per segment, last=0xFFFF
        std::vector<uint16_t> m_startCode;      ///< uint16[segCount] start character code per segment
        std::vector<uint16_t> m_idDelta;        ///< uint16[segCount] delta for all character codes in segment
        std::vector<uint16_t> m_idRangeOffset;  ///< uint16[segCount] offsets into glyphIdArray or 0
        std::vector<uint16_t> m_glyphIdArray;   ///< uint16[] glyph index array, arbitrary length

      public:
        CmapFormat4(const CmapFormat4 &) = default;
        CmapFormat4 &operator=(const CmapFormat4 &) = default;
        CmapFormat4(CmapFormat4 &&) noexcept = default;
        CmapFormat4 &operator=(CmapFormat4 &&) noexcept = default;

        /**
         * Creates a CmapFormat4 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormat4(jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_length = 0;
            m_language = 0;
            m_segCountX2 = 0;
            m_searchRange = 0;
            m_entrySelector = 0;
            m_rangeShift = 0;
            m_endCode.clear();
            m_startCode.clear();
            m_idDelta.clear();
            m_idRangeOffset.clear();
            m_glyphIdArray.clear();
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormat4>(); }

        uint16_t format() const noexcept final { return 4u; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        uint32_t rangeCount() const noexcept final { return uint32_t(m_endCode.size()); }

        Range range(const size_t index) const noexcept final {
            return index < m_endCode.size() ? Range(m_startCode[index], m_endCode[index]) : Range{};
        }

        constexpr const std::vector<uint16_t> &endCode() const noexcept { return m_endCode; }
        constexpr const std::vector<uint16_t> &startCode() const noexcept { return m_startCode; }
        constexpr const std::vector<uint16_t> &idDelta() const noexcept { return m_idDelta; }
        constexpr const std::vector<uint16_t> &idRangeOffset() const noexcept { return m_idRangeOffset; }
        constexpr const std::vector<uint16_t> &glyphIdArray() const noexcept { return m_glyphIdArray; }

        /// searchRange, for binary search
        constexpr uint16_t searchRange() const noexcept { return m_searchRange; }

        /// entrySelector, for binary search
        constexpr uint16_t entrySelector() const noexcept { return m_entrySelector; }

        /// rangeShift, for binary search
        constexpr uint16_t rangeShift() const noexcept { return m_rangeShift; }

        uint16_t mapCharCode(const uint32_t charCode) const noexcept final {
            const size_t segCount = m_endCode.size();
            for (size_t i = 0; i < segCount; ++i) {
                if (m_endCode[i] >= charCode) {
                    if (m_startCode[i] <= charCode) {
                        if (m_idRangeOffset[i] > 0u) {
                            const size_t glyphIndexIdx =
                            m_idRangeOffset[i] / 2u + (charCode - m_startCode[i]) - (segCount - i);
                            if (glyphIndexIdx >= m_glyphIdArray.size()) {
                                // Java prints 'error: Array out of bounds' and falls through
                                return 0u;
                            }
                            return uint32_t(m_glyphIdArray[glyphIndexIdx]);
                        }
                        return (m_idDelta[i] + charCode) % 65536u;
                    }
                    break;
                }
            }
            return 0u;
        }

        std::string toString() const noexcept final;
    };

    /**
     * Format 6: Trimmed table mapping
     *
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cmap#format-6-trimmed-table-mapping
     * @see CmapFormat
     */
    class CmapFormat6 final : public CmapFormat {
      private:
        uint16_t m_length;
        uint16_t m_language;
        uint16_t m_firstCode;
        uint16_t m_entryCount;
        std::vector<uint16_t> m_glyphIdArray;

      public:
        CmapFormat6(const CmapFormat6 &) = default;
        CmapFormat6 &operator=(const CmapFormat6 &) = default;
        CmapFormat6(CmapFormat6 &&) noexcept = default;
        CmapFormat6 &operator=(CmapFormat6 &&) noexcept = default;

        /**
         * Creates a CmapFormat6 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormat6(jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_length = 0;
            m_language = 0;
            m_firstCode = 0;
            m_entryCount = 0;
            m_glyphIdArray.clear();
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormat6>(); }

        uint16_t format() const noexcept final { return 6u; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        constexpr uint32_t rangeCount() const noexcept final { return 1u; }

        /**
         * Returns the single trimmed range.
         *
         * Note: as in the Java original, `endCode()` reports the entry count
         * and not `firstCode() + entryCount() - 1`.
         *
         * @param index must be 0
         */
        constexpr Range range(const size_t index) const noexcept final {
            return 0u == index ? Range(m_firstCode, m_entryCount) : Range{};
        }

        constexpr uint16_t firstCode() const noexcept { return m_firstCode; }
        constexpr uint16_t entryCount() const noexcept { return m_entryCount; }
        constexpr const std::vector<uint16_t> &glyphIdArray() const noexcept { return m_glyphIdArray; }

        uint16_t mapCharCode(const uint32_t charCode) const noexcept final {
            return (m_firstCode <= charCode && charCode < m_firstCode + m_entryCount) ? // NOLINT(modernize-use-integer-sign-comparison)
                m_glyphIdArray[charCode - m_firstCode] : 0u;
        }

        std::string toString() const noexcept final;
    };

    /**
     * Format 12: Segmented coverage
     *
     * This is the standard character-to-glyph-index mapping table for the Windows
     * platform for fonts supporting Unicode supplementary-plane characters
     * (U+10000 to U+10FFFF).
     *
     * Format 12 is similar to CmapFormat4 in that it defines
     * segments for sparse representation. It differs, however, in that it uses
     * 32-bit character codes.
     *
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cmap#format-12-segmented-coverage
     * @see CmapFormat
     */
    class CmapFormat12 final : public CmapFormat {
      private:
        uint16_t m_reserved;  ///< uint16 reserved, set to 0
        uint32_t m_length;    ///< uint32 length in bytes of the subtable, including header
        uint32_t m_language;  ///< uint32 reserved, set to 0
        uint32_t m_nGroups;
        std::vector<uint32_t> m_startCharCode;
        std::vector<uint32_t> m_endCharCode;
        std::vector<uint32_t> m_startGlyphId;

      public:
        CmapFormat12(const CmapFormat12 &) = default;
        CmapFormat12 &operator=(const CmapFormat12 &) = default;
        CmapFormat12(CmapFormat12 &&) noexcept = default;
        CmapFormat12 &operator=(CmapFormat12 &&) noexcept = default;

        /**
         * Creates a CmapFormat12 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormat12(jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_reserved = 0;
            m_length = 0;
            m_language = 0;
            m_nGroups = 0;
            m_startCharCode.clear();
            m_endCharCode.clear();
            m_startGlyphId.clear();
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormat12>(); }

        uint16_t format() const noexcept final { return 12u; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        uint32_t rangeCount() const noexcept final { return m_nGroups; }

        Range range(const size_t index) const noexcept final {
            return index < m_nGroups ? Range(m_startCharCode[index], m_endCharCode[index]) : Range{};
        }

        constexpr const std::vector<uint32_t> &startCharCode() const noexcept { return m_startCharCode; }
        constexpr const std::vector<uint32_t> &endCharCode() const noexcept { return m_endCharCode; }
        constexpr const std::vector<uint32_t> &startGlyphId() const noexcept { return m_startGlyphId; }

        uint16_t mapCharCode(const uint32_t charCode) const noexcept final {
            const size_t nGroups = m_nGroups;
            for (size_t i = 0; i < nGroups; ++i) {
                if (m_endCharCode[i] >= charCode) {
                    if (m_startCharCode[i] <= charCode) {
                        return uint16_t(charCode - m_startCharCode[i] + m_startGlyphId[i]);
                    }
                    break;
                }
            }
            return 0u;
        }

        std::string toString() const noexcept final;
    };

    /**
     * When we encounter a cmap format we don't understand, we can use this class
     * to hold the bare minimum information about it.
     *
     * @see CmapFormat
     */
    class CmapFormatUnknown final : public CmapFormat {
      private:
        uint16_t m_format;
        uint32_t m_length;    ///< uint16 for formats < 8, uint32 otherwise
        uint32_t m_language;  ///< uint16 for formats < 8, uint32 otherwise

      public:
        constexpr CmapFormatUnknown() noexcept = default;

        CmapFormatUnknown(const CmapFormatUnknown &) noexcept = default;
        CmapFormatUnknown &operator=(const CmapFormatUnknown &) noexcept = default;
        CmapFormatUnknown(CmapFormatUnknown &&) noexcept = default;
        CmapFormatUnknown &operator=(CmapFormatUnknown &&) noexcept = default;

        /**
         * Creates a CmapFormatUnknown from binary encoding.
         *
         * @param format the unknown subtable format
         * @param in byte-stream, must be in big-endian mode
         */
        CmapFormatUnknown(const uint16_t format, jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_format = 0;
            m_length = 0;
            m_language = 0;
        }
      public:
        jau::type_info classType() const noexcept final { return jau::make_ctti<CmapFormatUnknown>(); }

        uint16_t format() const noexcept final { return m_format; }

        uint32_t length() const noexcept final { return m_length; }

        uint32_t language() const noexcept final { return m_language; }

        constexpr uint32_t rangeCount() const noexcept final { return 0u; }

        constexpr Range range(const size_t) const noexcept final { return Range{}; }

        constexpr uint16_t mapCharCode(const uint32_t) const noexcept final { return 0u; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "    format:         %u", m_format);
            jau_append_string(sb, "\n    length:         %u", m_length);
            jau_append_string(sb, "\n    language:       %u", m_language);
            return sb;
        }
    };

    /**
     * Encoding record
     *
     * The array of encoding records specifies particular encodings and the offset
     * to the subtable for each encoding.
     *
     * @see Cmap
     */
    class CmapIndexEntry final : public Validity<CmapIndexEntry> {
      private:
        uint16_t m_platformId;
        uint16_t m_encodingId;
        uint32_t m_offset;
        CmapFormatSRef m_format;

      public:
        CmapIndexEntry() noexcept = default;

        CmapIndexEntry(const CmapIndexEntry &) = default;
        CmapIndexEntry &operator=(const CmapIndexEntry &) = default;
        CmapIndexEntry(CmapIndexEntry &&) noexcept = default;
        CmapIndexEntry &operator=(CmapIndexEntry &&) noexcept = default;

        /**
         * Creates a CmapIndexEntry from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CmapIndexEntry(jau::io::ByteStream &in) noexcept {
            if (in.readU16(m_platformId) &&
                in.readU16(m_encodingId) &&
                in.readU32(m_offset)) {
                setValid();
            }
        }

      protected:
        void invalidate_impl() noexcept final {
            m_format = nullptr;
        }
      public:
        /**
         * uint16 Platform ID.
         *
         * Complete details on platform IDs and platform-specific encoding and
         * language IDs are provided in the Name table.
         *
         * @see id::platformName()
         */
        constexpr uint16_t platformId() const noexcept { return m_platformId; }

        /**
         * uint16 Platform-specific encoding ID.
         *
         * The platform ID and platform-specific encoding ID in the encoding record
         * are used to specify a particular character encoding. In the case of the
         * Macintosh platform, a language field within the mapping subtable is also
         * used for this purpose.
         *
         * @see id::encodingName()
         */
        constexpr uint16_t encodingId() const noexcept { return m_encodingId; }

        /**
         * Offset32 Byte offset from beginning of table to the subtable for this encoding.
         */
        constexpr uint32_t offset() const noexcept { return m_offset; }

        /**
         * Returns the subtable of this encoding record.
         *
         * @return the CmapFormat, nullptr if not resolved yet
         */
        const CmapFormatSRef& format() const noexcept { return m_format; }

        /// Sets the subtable of this encoding record.
        void setFormat(const std::shared_ptr<CmapFormat> &format) noexcept { m_format = format; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "    Index entry\n    -----------\n");
            jau_append_string(sb, "    platformId:     %u (%s)\n",
                              m_platformId, id::platformName(uint8_t(m_platformId)));
            jau_append_string(sb, "    encodingId:     %u (%s)\n",
                              m_encodingId, id::encodingName(uint8_t(m_platformId), uint8_t(m_encodingId)));
            jau_append_string(sb, "    offset:         %u", m_offset);
            if (nullptr != m_format) {
                jau_append_string(sb, "\n%s", m_format->toString());
            }
            return sb;
        }
    };

    /**
     * Character to Glyph Index Mapping Table
     *
     * This table defines the mapping of character codes to the glyph index values
     * used in the font. It may contain more than one subtable, in order to support
     * more than one character encoding scheme.
     *
     * ## Overview
     *
     * This table defines mapping of character codes to a default glyph index.
     * Different subtables may be defined that each contain mappings for different
     * character encoding schemes. The table header indicates the character
     * encodings for which subtables are present.
     *
     * Regardless of the encoding scheme, character codes that do not correspond to
     * any glyph in the font should be mapped to glyph index 0. The glyph at this
     * location must be a special glyph representing a missing character, commonly
     * known as .notdef.
     *
     * Each subtable is in one of seven possible formats and begins with a format
     * field indicating the format used. The first four formats - formats 0, 2, 4
     * and 6 - were originally defined prior to Unicode 2.0. These formats allow for
     * 8-bit single-byte, 8-bit multi-byte, and 16-bit encodings. With the
     * introduction of supplementary planes in Unicode 2.0, the Unicode addressable
     * code space extends beyond 16 bits. To accommodate this, three additional
     * formats were added - formats 8, 10 and 12 - that allow for 32-bit encoding
     * schemes.
     *
     * Other enhancements in Unicode led to the addition of other subtable formats.
     * Subtable format 13 allows for an efficient mapping of many characters to a
     * single glyph; this is useful for "last-resort" fonts that provide fallback
     * rendering for all possible Unicode characters with a distinct fallback glyph
     * for different Unicode ranges. Subtable format 14 provides a unified mechanism
     * for supporting Unicode variation sequences.
     *
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/cmap
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class CmapTable final : public Table<CmapTable> {
      private:
        uint16_t m_version;  ///< uint16 table version number, remains 0 for the newer subtable formats
        uint16_t m_numTables;
        std::vector<CmapIndexEntry> m_entries;

      public:
        constexpr CmapTable() noexcept = default;

        CmapTable(CmapTable &&) noexcept = default;
        CmapTable &operator=(CmapTable &&) noexcept = default;

        /**
         * Reads a Cmap from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_numTables = 0;
            m_entries.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return CMAP; }

        /**
         * uint16 Table version number.
         *
         * Note: The 'cmap' table version number remains 0
         * for fonts that make use of the newer subtable formats.
         */
        constexpr uint16_t version() const noexcept { return m_version; }

        /// Number of encoding tables that follow.
        constexpr uint16_t numberOfTables() const noexcept { return m_numTables; }

        /**
         * Returns the i-th encoding record.
         *
         * @param i index of the encoding record
         * @return the CmapIndexEntry, a default-constructed one if out of range
         */
        const CmapIndexEntry &cmapIndexEntry(const size_t i) const noexcept {
            static const CmapIndexEntry emptyCmapIndexEntry{};
            return i < m_entries.size() ? m_entries[i] : emptyCmapIndexEntry;
        }

        /**
         * Returns the subtable for the given platform and encoding ID.
         *
         * @param platformId platform ID
         * @param encodingId platform-specific encoding ID
         * @return the CmapFormat, nullptr if not found
         */
        const CmapFormatSRef& cmapFormat(const uint16_t platformId, const uint16_t encodingId) const noexcept {
            static CmapFormatSRef none;
            // Find the requested format
            for (const auto & e : m_entries) {
                if (e.platformId() == platformId && e.encodingId() == encodingId) {
                    return e.format();
                }
            }
            return none;
        }

        std::string toString() const noexcept final;
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_CMAP_HPP_
