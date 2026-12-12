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

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

#include <jau/font/typecast2/ot/table/glyf.hpp>

#include <jau/font/typecast2/ot/table/glyfcompdesc.hpp>
#include <jau/font/typecast2/ot/table/glyfsimpledesc.hpp>

namespace jau::font::typecast2::ot::table {

    bool GlyfTable::read(jau::io::ByteStream &in, const uint32_t length, const MaxpTable &mpt, const LocaTable &i2lt) noexcept {
        invalidate("read start");
        if (in.byteOrder() != jau::lb_endian_t::big) {
            invalidate();
            return false;
        }
        const uint16_t numGlyphs = mpt.numGlyphs();
        if (!resize_noexcept(numGlyphs, m_descript)) {
            invalidate();
            return false;
        }

        // Buffer the whole table so we can randomly access it
        io::secure_vector<uint8_t> buffer;
        if (!resize_noexcept(length, buffer) || length != in.read(buffer.data(), length)) {
            invalidate();
            return false;
        }

        // Now let the glyph descriptions get their hands on the table data
        jau::io::ByteStream_SecMemory dis(std::move(buffer), jau::io::iomode_t::read, jau::lb_endian_t::big);

        // Process all the simple glyphs
        for (size_t i = 0; i < numGlyphs; ++i) {
            const uint32_t offset = i2lt.offset(i);
            if (i2lt.offset(i + 1) > offset) {
                if (jau::io::ByteStream::npos == dis.seek(offset)) {
                    invalidate();
                    return false;
                }
                int16_t numberOfContours;
                if (!dis.readS16(numberOfContours)) {
                    invalidate();
                    return false;
                }
                if (numberOfContours >= 0) {
                    auto descript = std::make_shared<GlyfSimpleDescript>(this, static_cast<uint16_t>(i), static_cast<uint16_t>(numberOfContours), dis);
                    if (!descript->isValid()) {
                        invalidate();
                        return false;
                    }
                    m_descript[i] = std::move(descript);
                }
            }
        }

        // Now do all the composite glyphs
        for (size_t i = 0; i < numGlyphs; ++i) {
            const uint32_t offset = i2lt.offset(i);
            if (i2lt.offset(i + 1) > offset) {
                if (jau::io::ByteStream::npos == dis.seek(offset)) {
                    invalidate();
                    return false;
                }
                int16_t numberOfContours;
                if (!dis.readS16(numberOfContours)) {
                    invalidate();
                    return false;
                }
                if (numberOfContours < 0) {
                    auto descript = std::make_shared<GlyfCompositeDescript>(this, static_cast<int32_t>(i), dis);
                    if (!descript->isValid()) {
                        invalidate();
                        return false;
                    }
                    m_descript[i] = std::move(descript);
                }
            }
        }
        return setValid();
    }

}  // namespace jau::font::typecast2::ot::table
