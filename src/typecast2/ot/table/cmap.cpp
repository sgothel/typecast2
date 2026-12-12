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

#include <array>
#include <string>
#include <vector>

#include <jau/font/typecast2/ot/table/cmap.hpp>

namespace jau::font::typecast2::ot::table {

//
// CmapFormat
//

std::shared_ptr<CmapFormat> CmapFormat::create(const uint16_t format, jau::io::ByteStream &in) noexcept {
    std::shared_ptr<CmapFormat> cmapFormat = nullptr;
    if (0u == format) {
        std::shared_ptr<CmapFormat0> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormat0>(in); }) && s->isValid()) {
            cmapFormat = s;
        }
    } else if (2u == format) {
        std::shared_ptr<CmapFormat2> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormat2>(in); }) && s->isValid()) {
            cmapFormat = s;
        }
    } else if (4u == format) {
        std::shared_ptr<CmapFormat4> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormat4>(in); }) && s->isValid()) {
            cmapFormat = s;
        }
    } else if (6u == format) {
        std::shared_ptr<CmapFormat6> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormat6>(in); }) && s->isValid()) {
            cmapFormat = s;
        }
    } else if (12u == format) {
        std::shared_ptr<CmapFormat12> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormat12>(in); }) && s->isValid()) {
            cmapFormat = s;
        }
    } else {
        std::shared_ptr<CmapFormatUnknown> s = nullptr;
        if (do_noexcept([&]() { s = std::make_shared<CmapFormatUnknown>(format, in); }) && s->isValid()) {
            cmapFormat = s;
        }
    }
    return cmapFormat;
}

//
// CmapFormat2
//

CmapFormat2::CmapFormat2(jau::io::ByteStream &in) noexcept {
    if (!in.readU16(m_length) ||
        !in.readU16(m_language)) {
        invalidate();
        return;
    }
    // Read the subheader keys, noting the highest value, as this will
    // determine the number of subheaders to read.
    size_t highest = 0;
    size_t pos = 4;  // 'length' and 'language'
    const size_t keyCount = m_subHeaderKeys.size();
    for (size_t i = 0; i < keyCount; ++i) {
        if (!in.readU16(m_subHeaderKeys[i])) {
            invalidate();
            return;
        }
        if (m_subHeaderKeys[i] > highest) {
            highest = m_subHeaderKeys[i];
        }
        pos += 2;
    }
    const size_t subHeaderCount = highest / 8u + 1u;
    // The glyph index array directly follows the subheaders
    const size_t indexArrayOffset = pos + 8 * subHeaderCount;
    if (!reserve_noexcept(subHeaderCount, m_subHeaders)) {
        invalidate();
        return;
    }
    // Read the subheaders, once again noting the highest glyph index array
    // index range.
    size_t highestArrayIndex = 0;
    for (size_t i = 0; i < subHeaderCount; ++i) {
        SubHeader subHeader(in, pos, indexArrayOffset);
        if (!subHeader.isValid()) {
            invalidate();
            return;
        }
        pos += 8;
        if (subHeader.arrayIndex() + subHeader.entryCount() > highestArrayIndex) {
            highestArrayIndex = subHeader.arrayIndex() + subHeader.entryCount();
        }
        m_subHeaders.push_back(subHeader);
    }
    if (highestArrayIndex > 0) {
        const size_t count = highestArrayIndex;
        if (!reserve_noexcept(count, m_glyphIndexArray)) {
            invalidate();
            return;
        }
        for (size_t i = 0; i < count; ++i) {
            if (!in.readU16(m_glyphIndexArray[i])) {
                invalidate();
                return;
            }
        }
    }
    setValid();
}

uint16_t CmapFormat2::mapCharCode(const uint32_t charCode) const noexcept {
    // Get the appropriate subheader
    size_t index = 0;
    const uint32_t highByte = charCode >> 8;
    if (0u != highByte) {
        if (highByte >= m_subHeaderKeys.size()) {
            return 0u;  // Java would throw an ArrayIndexOutOfBoundsException here
        }
        index = m_subHeaderKeys[highByte] / 8u;
    }
    if (index >= m_subHeaders.size()) {
        return 0u;
    }
    const SubHeader &sh = m_subHeaders[index];

    // Is the charCode out-of-range?
    const uint32_t lowByte = charCode & 0xffu;
    if (lowByte < sh.firstCode() || lowByte >= sh.firstCode() + sh.entryCount()) {  // NOLINT(modernize-use-integer-sign-comparison)
        return 0u;
    }

    // Now calculate the glyph index
    const size_t glyphIndexIdx = sh.arrayIndex() + (lowByte - sh.firstCode());
    if (glyphIndexIdx >= m_glyphIndexArray.size()) {
        return 0u;  // Java would throw an ArrayIndexOutOfBoundsException here
    }
    uint32_t glyphIndex = m_glyphIndexArray[glyphIndexIdx];
    if (0u != glyphIndex) {
        // The idDelta arithmetic is modulo 65536
        glyphIndex += uint32_t(sh.idDelta());
        glyphIndex %= 65536u;
    }
    return uint16_t(glyphIndex);
}

std::string CmapFormat2::toString() const noexcept {
    std::string sb = CmapFormat::toString();
    jau_append_string(sb, "\n    subHeaderKeys:");
    for (size_t i = 0; i < m_subHeaderKeys.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_subHeaderKeys[i]));
    }
    jau_append_string(sb, "\n    glyphIndexArray:");
    for (size_t i = 0; i < m_glyphIndexArray.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_glyphIndexArray[i]));
    }
    jau_append_string(sb, "\n");
    return sb;
}

//
// CmapFormat4
//

CmapFormat4::CmapFormat4(jau::io::ByteStream &in) noexcept {
    if (!in.readU16(m_length) ||
        !in.readU16(m_language) ||
        !in.readU16(m_segCountX2)) {
        invalidate();
        return;
    }
    const size_t segCount = m_segCountX2 / 2u;
    if (!resize_noexcept(segCount, m_endCode, m_startCode, m_idDelta, m_idRangeOffset)) {
        invalidate();
        return;
    }
    if (!in.readU16(m_searchRange) ||
        !in.readU16(m_entrySelector) ||
        !in.readU16(m_rangeShift)) {
        invalidate();
        return;
    }
    for (size_t i = 0; i < segCount; ++i) {
        if (!in.readU16(m_endCode[i])) {
            invalidate();
            return;
        }
    }
    uint16_t reservedPad = 0;
    if (!in.readU16(reservedPad)) {
        invalidate();
        return;
    }
    for (size_t i = 0; i < segCount; ++i) {
        if (!in.readU16(m_startCode[i])) {
            invalidate();
            return;
        }
    }
    for (size_t i = 0; i < segCount; ++i) {
        if (!in.readU16(m_idDelta[i])) {
            invalidate();
            return;
        }
    }
    for (size_t i = 0; i < segCount; ++i) {
        if (!in.readU16(m_idRangeOffset[i])) {
            invalidate();
            return;
        }
    }
    // Whatever remains of this header belongs in glyphIdArray
    const size_t headerSize = 8 * segCount + 16;
    size_t count = 0;
    if (m_length < headerSize) {
        // malformed subtable
        invalidate();
        return;
    } else {
        count = (m_length - headerSize) / 2u;
        if (!resize_noexcept(count, m_glyphIdArray)) {
            invalidate();
            return;
        }
        for (size_t i = 0; i < count; ++i) {
            if (!in.readU16(m_glyphIdArray[i])) {
                invalidate();
                return;
            }
        }
    }
    // Are there any padding bytes we need to consume?
    // int leftover = length - (8*segCount + 2*count + 18);
    // if (leftover > 0) {
    //     in.discard(leftover);
    // }
    setValid();
}

std::string CmapFormat4::toString() const noexcept {
    std::string sb = CmapFormat::toString();
    jau_append_string(sb, "\n    segCountX2:     %u", m_segCountX2);
    jau_append_string(sb, "\n    searchRange:    %u", m_searchRange);
    jau_append_string(sb, "\n    entrySelector:  %u", m_entrySelector);
    jau_append_string(sb, "\n    rangeShift:     %u", m_rangeShift);
    jau_append_string(sb, "\n    endCode:");
    for (size_t i = 0; i < m_endCode.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_endCode[i]));
    }
    jau_append_string(sb, "\n    startCode:");
    for (size_t i = 0; i < m_startCode.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_startCode[i]));
    }
    jau_append_string(sb, "\n    idDelta:");
    for (size_t i = 0; i < m_idDelta.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_idDelta[i]));
    }
    jau_append_string(sb, "\n    idRangeOffset:");
    for (size_t i = 0; i < m_idRangeOffset.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_idRangeOffset[i]));
    }
    jau_append_string(sb, "\n");
    return sb;
}

//
// CmapFormat6
//

CmapFormat6::CmapFormat6(jau::io::ByteStream &in) noexcept {
    if (!in.readU16(m_length) ||
        !in.readU16(m_language) ||
        !in.readU16(m_firstCode) ||
        !in.readU16(m_entryCount)) {
        invalidate();
        return;
    }
    if (m_entryCount > 0u) {
        const size_t count = m_entryCount;
        if (!reserve_noexcept(count, m_glyphIdArray)) {
            invalidate();
            return;
        } else {
            for (size_t i = 0; i < count; ++i) {
                if (!in.readU16(m_glyphIdArray[i])) {
                    invalidate();
                    return;
                }
            }
        }
    }
    setValid();
}

std::string CmapFormat6::toString() const noexcept {
    std::string sb = CmapFormat::toString();
    jau_append_string(sb, "\n    firstCode:      %u", m_firstCode);
    jau_append_string(sb, "\n    entryCount:     %u", m_entryCount);
    jau_append_string(sb, "\n    glyphIdArray:");
    for (size_t i = 0; i < m_glyphIdArray.size(); ++i) {
        if (0u == i % 16u) {
            jau_append_string(sb, "\n      ");
        }
        jau_append_string(sb, "%4u ", uint32_t(m_glyphIdArray[i]));
    }
    jau_append_string(sb, "\n");
    return sb;
}

//
// CmapFormat12
//

CmapFormat12::CmapFormat12(jau::io::ByteStream &in) noexcept {
    if (!in.readU16(m_reserved) ||
        !in.readU32(m_length) ||
        !in.readU32(m_language) ||
        !in.readU32(m_nGroups)) {
        invalidate();
        return;
    }
    if (m_nGroups > 0u) {
        const size_t nGroups = m_nGroups;
        if (!reserve_noexcept(m_nGroups, m_startCharCode, m_endCharCode, m_startGlyphId)) {
            invalidate();
            return;
        } else {
            for (size_t i = 0; i < nGroups; ++i) {
                uint32_t startCharCode = 0;
                uint32_t endCharCode = 0;
                uint32_t startGlyphId = 0;
                if (in.readU32(startCharCode) &&
                    in.readU32(endCharCode) &&
                    in.readU32(startGlyphId)) {
                    m_startCharCode.push_back(startCharCode);
                    m_endCharCode.push_back(endCharCode);
                    m_startGlyphId.push_back(startGlyphId);
                } else {
                    invalidate();
                    return;
                }
            }
        }
    }
    setValid();
}

std::string CmapFormat12::toString() const noexcept {
    std::string sb = CmapFormat::toString();
    jau_append_string(sb, "\n    nGroups:        %u", m_nGroups);
    jau_append_string(sb, "\n    mapping:        ");
    for (size_t n = 0; n < m_nGroups; ++n) {
        if (n > 0u) {
            jau_append_string(sb, ", ");
        }
        jau_append_string(sb, "[%u, %u]: %u",
                          m_startCharCode[n], m_endCharCode[n], m_startGlyphId[n]);
    }
    jau_append_string(sb, "\n");
    return sb;
}

//
// CmapFormatUnknown
//

CmapFormatUnknown::CmapFormatUnknown(const uint16_t format, jau::io::ByteStream &in) noexcept
: m_format(format)
{
    if (m_format < 8u) {
        uint16_t length = 0;
        uint16_t language = 0;
        if (!in.readU16(length) ||
            !in.readU16(language)) {
            invalidate();
            return;
        }
        m_length = length;
        m_language = language;
        // We don't know how to handle this data, so we'll just skip over it
        if (length > 6u) {
            if (in.discard(length - 6u) != length - 6u) {
                invalidate();
                return;
            }
        }
    } else {
        if (!in.readU32(m_length) ||
            !in.readU32(m_language)) {
            invalidate();
            return;
        }
        // We don't know how to handle this data, so we'll just skip over it
        if (m_length > 10u) {
            if (in.discard(m_length - 10u) != m_length - 10u) {
                invalidate();
                return;
            }
        }
    }
    setValid();
}

//
// Cmap
//

bool CmapTable::read(jau::io::ByteStream &in) noexcept {
    if (in.byteOrder() != jau::lb_endian_t::big) {
        invalidate();
        return false;
    }
    size_t bytesRead = 0;
    if (!in.readU16(m_version) ||
        !in.readU16(m_numTables)) {
        invalidate();
        return false;
    }
    if (m_numTables > 0u) {
        bytesRead += 4;
        const size_t numTables = m_numTables;
        if (!reserve_noexcept(numTables, m_entries)) {
            invalidate();
            return false;
        }
        for (size_t i = 0; i < numTables; ++i) {
            CmapIndexEntry entry(in);
            if (!entry.isValid()) {
                invalidate();
                return false;
            }
            bytesRead += 8;
            m_entries.push_back(std::move(entry));
        }
    }
    // Sort into their order of offset
    std::sort(m_entries.begin(), m_entries.end(),  // NOLINT(modernize-use-ranges)
              [](const CmapIndexEntry &a, const CmapIndexEntry &b) noexcept {
                  return a.offset() < b.offset();
              });

    // Get each of the tables
    size_t lastOffset = 0;
    bool haveLast = false;
    std::shared_ptr<CmapFormat> lastFormat = nullptr;
    for (auto &m_entry : m_entries) {
        const size_t offset = m_entry.offset();
        if (haveLast && offset == lastOffset) {
            // This is a multiple entry
            m_entry.setFormat(lastFormat);
            continue;
        }
        if (offset > bytesRead) {
            const size_t skip = offset - bytesRead;
            if (in.discard(skip) != skip) {
                invalidate();
                return false;
            }
        } else if (offset != bytesRead) {
            // Something is amiss
            invalidate();
            return false;
        }
        uint16_t formatType = 0;
        if (!in.readU16(formatType)) {
            invalidate();
            return false;
        }
        const std::shared_ptr<CmapFormat> format = CmapFormat::create(formatType, in);
        if (!format) {
            invalidate();
            return false;
        }
        lastFormat = format;
        lastOffset = offset;
        haveLast = true;
        m_entry.setFormat(lastFormat);
        bytesRead += format->length();
    }
    return setValid();
}

std::string CmapTable::toString() const noexcept {
    std::string sb;
    jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
    jau_append_string(sb, "'cmap' Table - Character To Glyph Index Mapping\n"
                          "-----------------------------------------------");
    jau_append_string(sb, "\n  numTables:  %u", m_numTables);
    for (const auto &m_entrie : m_entries) {
        jau_append_string(sb, "\n\n%s", m_entrie.toString());
    }
    return sb;
}

}  // namespace jau::font::typecast2::ot::table
