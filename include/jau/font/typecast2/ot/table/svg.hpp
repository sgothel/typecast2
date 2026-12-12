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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_SVG_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_SVG_HPP_

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    class SvgTable;

    /**
     * Each SVG document record specifies a range of glyph IDs (from
     * startGlyphID to endGlyphID, inclusive), and the location of its
     * associated SVG document in the SVG table.
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/svg
     * @see SVG
     */
    class SVGDocumentRecord final {
      private:
        bool m_valid = false;
        uint16_t m_startGlyphId;
        uint16_t m_endGlyphId;
        uint32_t m_svgDocOffset;
        uint32_t m_svgDocLength;
        std::string m_document;

      public:
        SVGDocumentRecord() noexcept = default;

        /**
         * Creates a SVGDocumentRecord from binary encoding.
         *
         * The SVG document itself is not yet available, see readDoc().
         *
         * @param in byte-stream, must be in big-endian mode
         */
        SVGDocumentRecord(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU16(m_startGlyphId) &&
                      in.readU16(m_endGlyphId) &&
                      in.readU32(m_svgDocOffset) &&
                      in.readU32(m_svgDocLength);
        }

        SVGDocumentRecord(const SVGDocumentRecord &) noexcept = default;
        SVGDocumentRecord &operator=(const SVGDocumentRecord &) noexcept = default;

        /// Returns true if valid, i.e. all fields read successfully incl. the SVG document via readDoc().
        bool isValid() const noexcept { return m_valid; }

        /**
         * Reads the SVG document from the given reader.
         *
         * The stream must be positioned at the start of the SVG document data.
         * In case of a stream failure or an unsupported gzip-encoded document,
         * isValid() returns false afterwards.
         *
         * @param in byte-stream positioned at start of the SVG document data, must be in big-endian mode
         */
        void readDoc(jau::io::ByteStream &in) noexcept {
            if (!m_valid) {
                return;
            }
            // Length of the SVG document data. Must be non-zero.
            const size_t len = m_svgDocLength;
            if (len < 3u) {
                // Java would fail here on zero-length or truncated document data
                m_valid = false;
                return;
            }
            std::string doc;
            if (!resize_noexcept(len, doc)) {
                m_valid = false;
                return;
            }
            if (len != in.read(doc.data(), len)) {
                m_valid = false;
                return;
            }
            if (0x1F == static_cast<uint8_t>(doc[0]) &&
                0x8B == static_cast<uint8_t>(doc[1]) &&
                0x08 == static_cast<uint8_t>(doc[2])) {
                // Gzip encoded document.
                // TODO gzip decompression is not supported by jaulib yet, cannot decode the document.
                // Gzip encoded document.
                // try (GZIPInputStream in = new GZIPInputStream(new ByteArrayInputStream(doc))) {
                //    readDoc(in);
                // }
                m_valid = false;
                return;
            }
            m_document = std::move(doc);
        }

        /// uint16 - The first glyph ID for the range covered by this record.
        constexpr uint16_t startGlyphId() const noexcept { return m_startGlyphId; }

        /// uint16 - The last glyph ID for the range covered by this record.
        constexpr uint16_t endGlyphId() const noexcept { return m_endGlyphId; }

        /// Offset32 - Offset from the beginning of the SVGDocumentList to an SVG document. Must be non-zero.
        constexpr uint32_t svgDocOffset() const noexcept { return m_svgDocOffset; }

        /// uint32 - Length of the SVG document data. Must be non-zero.
        constexpr uint32_t svgDocLength() const noexcept { return m_svgDocLength; }

        /// The SVG document as XML string.
        std::string_view document() const noexcept { return m_document; }

        /// @see document()
        void setDocument(const std::string_view document) noexcept {
            m_document.assign(document);
        }

        std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "    SVG document record\n");
            jau_append_string(sb, "    -------------------\n");
            jau_append_string(sb, "      startGlyphID: %u\n", m_startGlyphId);
            jau_append_string(sb, "      endGlyphID:   %u\n", m_endGlyphId);
            jau_append_string(sb, "      svg:          %s", m_document);
            return sb;
        }
    };

    inline std::ostream &operator<<(std::ostream &out, const SVGDocumentRecord &v) {
        out << v.toString();
        return out;
    }

    /**
     * The SVG (Scalable Vector Graphics) table
     *
     * This table contains SVG descriptions for some or all of the glyphs in the font.
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/svg
     * @see SVGDocumentRecord
     */
    class SvgTable : public Table<SvgTable> {
      public:
        /// Table version (starting at 0), see version()
        static constexpr uint16_t VERSION = 0u;

      private:
        uint16_t m_version;
        std::vector<SVGDocumentRecord> m_documentRecords;

      public:
        SvgTable() noexcept = default;

        SvgTable(SvgTable &&) noexcept = default;
        SvgTable &operator=(SvgTable &&) noexcept = default;

        /**
         * Creates a SVG table.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU16(m_version)) {
                invalidate();
                return false;
            }
            // Offset to the SVG Document List, from the start of the SVG table.
            // Must be non-zero.
            uint32_t offsetToSVGDocumentList;
            if (!in.readU32(offsetToSVGDocumentList)) {
                invalidate();
                return false;
            }
            if (offsetToSVGDocumentList < 6u || (offsetToSVGDocumentList - 6u) != in.discard(offsetToSVGDocumentList - 6u)) {
                invalidate();
                return false;
            }

            // SVG Document List starts here.
            // uint16 Number of SVG document records. Must be non-zero.
            uint16_t numEntries;
            if (!in.readU16(numEntries)) {
                invalidate();
                return false;
            }
            const size_t numEntriesSize = numEntries;
            uint32_t offset = 2u;
            if (numEntriesSize > 0u) {
                if (!reserve_noexcept(numEntriesSize, m_documentRecords)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numEntriesSize; ++i) {
                    SVGDocumentRecord record(in);
                    if (!record.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_documentRecords.push_back(std::move(record));
                }
            }
            offset += numEntriesSize * 12u;

            // Sort the records in order of increasing svgDocOffset,
            // c.f. Java System.arraycopy() + Arrays.sort() on a copy of the records.
            std::vector<size_t> recordsInOffsetOrder;
            if (!reserve_noexcept(numEntriesSize, recordsInOffsetOrder)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < numEntriesSize; ++i) {
                recordsInOffsetOrder.push_back(i);
            }
            std::stable_sort(recordsInOffsetOrder.begin(), recordsInOffsetOrder.end(), // NOLINT(modernize-use-ranges)
                             [this](const size_t a, const size_t b) noexcept {
                                 return m_documentRecords[a].svgDocOffset() < m_documentRecords[b].svgDocOffset();
                             });

            uint32_t lastOffset = 0u;
            for (size_t n = 0; n < numEntriesSize; ++n) {
                const size_t idx = recordsInOffsetOrder[n];
                SVGDocumentRecord &record = m_documentRecords[idx];

                const uint32_t docOffset = record.svgDocOffset();
                if (docOffset == lastOffset) {
                    // Pointing to the same document.
                    if (n == 0u) {
                        // Java would access recordsInOffsetOrder[-1] here, guard instead.
                        invalidate();
                        return false;
                    }
                    record.setDocument(m_documentRecords[recordsInOffsetOrder[n - 1u]].document());
                } else {
                    // assert skip >= 0;
                    if (docOffset < offset) {
                        invalidate();
                        return false;
                    }
                    const uint32_t skip = docOffset - offset;
                    if (skip != in.discard(skip)) {
                        invalidate();
                        return false;
                    }
                    offset = docOffset;
                }
                lastOffset = offset;
                record.readDoc(in);
                if (!record.isValid()) {
                    invalidate();
                    return false;
                }
                offset += record.svgDocLength();
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_documentRecords.clear();
        }
      public:
        constexpr uint32_t type() const noexcept final { return Table::SVG; }

        /// uint16 Table version (starting at 0). Set to @see VERSION.
        constexpr uint16_t version() const noexcept { return m_version; }

        /**
         * Records must be sorted in order of increasing startGlyphID. For any given
         * record, the startGlyphID must be less than or equal to the endGlyphID of
         * that record, and also must be greater than the endGlyphID of any previous
         * record.
         *
         * Note: Two or more records can point to the same SVG document. In this
         * way, a single SVG document can provide glyph descriptions for
         * discontinuous glyph ID ranges.
         */
        constexpr const std::vector<SVGDocumentRecord> &documentRecords() const noexcept { return m_documentRecords; }

        /// Returns the i-th document record, nullptr if out of range.
        const SVGDocumentRecord *documentRecord(const size_t i) const noexcept {
            return i < m_documentRecords.size() ? &m_documentRecords[i] : nullptr;
        }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "SVG Table\n---------");
            jau_append_string(sb, "\n  Version: %u", m_version);
            jau_append_string(sb, "\n  Number of records: %zu", m_documentRecords.size());
            for (const SVGDocumentRecord &record : m_documentRecords) {
                jau_append_string(sb, "\n\n%s", record.toString());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_SVG_HPP_

