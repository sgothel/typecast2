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

// #include <cstddef>
#include <cstdint>
#include <memory>

#include <jau/cpp_lang_util.hpp>
#include <jau/string_util.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/ot/table/cff.hpp>
#include <jau/font/typecast2/cff/charstring.hpp>

namespace jau::font::typecast2::ot::table {

bool CffTable::read(jau::io::ByteStream &in, const uint32_t length) noexcept {
    if (in.byteOrder() != jau::lb_endian_t::big) {
        invalidate();
        return false;
    }

    // Load entire table into a buffer, and create another input stream
    io::secure_vector<uint8_t> buffer;
    if (!resize_noexcept(length, buffer) || length != in.read(buffer.data(), length)) {
        invalidate();
        return false;
    }
    m_buf = std::move(buffer);
    jau::io::ByteStream_SecMemory di(m_buf.data(), m_buf.size(), jau::io::iomode_t::read, jau::lb_endian_t::big);

    // Header
    if (!di.readU8(m_major) ||
        !di.readU8(m_minor) ||
        !di.readU8(m_hdrSize) ||
        !di.readU8(m_offSize)) {
        invalidate();
        return false;
    }

    // Name INDEX
    std::unique_ptr<jau::io::ByteStream> di2 = dataInputForOffset(m_hdrSize);
    if (nullptr == di2) {
        invalidate();
        return false;
    }
    m_nameIndex = cff::NameIndex(*di2);
    if (!m_nameIndex) {
        invalidate();
        return false;
    }

    // Top DICT INDEX
    m_topDictIndex = cff::TopDictIndex(*di2);
    if (!m_topDictIndex) {
        invalidate();
        return false;
    }

    // String INDEX
    m_stringIndex = cff::StringIndex(*di2);
    if (!m_stringIndex) {
        invalidate();
        return false;
    }

    // Global Subr INDEX
    m_globalSubrIndex = cff::Index(*di2);
    if (!m_globalSubrIndex) {
        invalidate();
        return false;
    }

    // TESTING
    //        Charstring gscs = new CharstringType2(
    //                null,
    //                0,
    //                "Global subrs",
    //                _globalSubrIndex.getData(),
    //                _globalSubrIndex.getOffset(0) - 1,
    //                _globalSubrIndex.getDataLength());
    //        System.out.println(gscs.toString());

    // Encodings go here -- but since this is an OpenType font will this
    // not always be a CIDFont?  In which case there are no encodings
    // within the CFF data.

    // Load each of the fonts
    const uint16_t numFonts = m_topDictIndex.count();
    if (!resize_noexcept(numFonts, m_fonts)) {
        invalidate();
        return false;
    }
    for (size_t i = 0; i < numFonts; ++i) {
        do_noexcept([&]() { m_fonts[i] = std::make_shared<cff::CffFont>(); });
        if (!m_fonts[i] || !m_fonts[i]->read(*this, int32_t(i), m_topDictIndex.topDict(uint16_t(i)))) {
            invalidate();
            return false;
        }
    }
    return setValid();
}

}  // namespace jau::font::typecast2::ot::table

namespace jau::font::typecast2::cff {

void CharstringType2::rebind(const CffFont *newFont) noexcept {
    m_font = newFont;
    m_data = &newFont->charStringsIndex().data();
}

bool CffFont::read(const ot::table::CffTable &table, const int32_t index, const cff::Dict &topDict) noexcept {
    m_table = &table;
    m_topDict = topDict;

    // Charstrings INDEX
    // We load this before Charsets because we may need to know the number
    // of glyphs
    const cff::DictValue &charStringsVal = m_topDict.value(17);
    if (!charStringsVal.isInteger()) {
        invalidate();
        return false;
    }
    std::unique_ptr<jau::io::ByteStream> di = table.dataInputForOffset(uint32_t(charStringsVal.integer()));
    if (nullptr == di) {
        invalidate();
        return false;
    }
    m_charStringsIndex = Index(*di);
    if (!m_charStringsIndex) {
        invalidate();
        return false;
    }
    const uint16_t glyphCount = m_charStringsIndex.count();

    // Private DICT
    const cff::DictValue &privateVal = m_topDict.value(18);
    if (!privateVal.isArray() || privateVal.array().size() < 2 ||
        !privateVal.array()[0].isInteger() || !privateVal.array()[1].isInteger()) {
        invalidate();
        return false;
    }
    const int32_t privateSize = privateVal.array()[0].integer();
    const int32_t privateOffset = privateVal.array()[1].integer();
    di = table.dataInputForOffset(uint32_t(privateOffset));
    if (nullptr == di) {
        invalidate();
        return false;
    }
    m_privateDict = cff::Dict(*di, size_t(privateSize));
    if (!m_privateDict.isValid()) {
        invalidate();
        return false;
    }

    // Local Subrs INDEX
    const cff::DictValue &localSubrsVal = m_privateDict.value(19);
    if (localSubrsVal.isInteger()) {
        const int32_t localSubrsOffset = localSubrsVal.integer();
        di = table.dataInputForOffset(uint32_t(privateOffset + localSubrsOffset));
        if (nullptr == di) {
            invalidate();
            return false;
        }
        m_localSubrIndex = Index(*di);
        if (!m_localSubrIndex) {
            invalidate();
            return false;
        }
    } else {
        // No local subrs present
        invalidate();
        return false;
    }

    // Charsets
    const cff::DictValue &charsetVal = m_topDict.value(15);
    if (!charsetVal.isInteger()) {
        invalidate();
        return false;
    }
    di = table.dataInputForOffset(uint32_t(charsetVal.integer()));
    if (nullptr == di) {
        invalidate();
        return false;
    }
    uint8_t format;
    if (!di->readU8(format)) {
        invalidate();
        return false;
    }
    m_charset = cff::Charset::create(format);
    if (nullptr == m_charset || !m_charset->read(*di, glyphCount)) {
        // Unsupported or malformed charset format,
        invalidate();
        return false;
    }

    // Create the charstrings
    const cff::StringIndex &stringIndex = table.stringIndex();
    if (!stringIndex) {
        invalidate();
        return false;
    }
    if (!reserve_noexcept(glyphCount, m_charstrings)) {
        invalidate();
        return false;
    }
    for (size_t i = 0; i < glyphCount; ++i) {
        const uint32_t off0 = m_charStringsIndex.offset(uint16_t(i));
        const uint32_t off1 = m_charStringsIndex.offset(uint16_t(i + 1));
        if (misc::npos == off0 || misc::npos == off1) {
            invalidate();
            return false;
        }
        const int32_t offset = int32_t(off0) - 1;
        const int32_t len = int32_t(off1) - offset - 1;
        m_charstrings.emplace_back(this, index,
                                   stringIndex.string(m_charset->sid(uint16_t(i))),
                                   m_charStringsIndex.data(), offset, len);
    }
    return setValid();
}

}  // namespace jau::font::typecast2::cff
