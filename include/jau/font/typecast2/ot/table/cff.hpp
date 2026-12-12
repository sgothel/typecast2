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

#ifndef JAU_FONT_TYPECAST2_OT_TABLE_CFF_HPP_
#define JAU_FONT_TYPECAST2_OT_TABLE_CFF_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/string_util.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/cff/cfffont.hpp>
#include <jau/font/typecast2/cff/dict.hpp>
#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/cff/nameidx.hpp>
#include <jau/font/typecast2/cff/stringidx.hpp>
#include <jau/font/typecast2/cff/topdictidx.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * CFF Table - Compact Font Format
     *
     * This table contains a Compact Font Format font representation (also known as
     * a PostScript Type 1, or CIDFont) and is structured according to Adobe
     * Technical Note #5176: "The Compact Font Format Specification," and Adobe
     * Technical Note #5177: "Type 2 Charstring Format."
     *
     * OpenType fonts with TrueType outlines use a glyph index to specify and access
     * glyphs within a font; e.g., to index within the 'loca' table and thereby
     * access glyph data in the 'glyf' table. This concept is retained in OpenType
     * CFF fonts, except that glyph data is accessed through the CharStrings INDEX
     * of the 'CFF ' table.
     *
     * The Name INDEX in the CFF data must contain only one entry; that is, there
     * must be only one font in the CFF FontSet. It is not a requirement that this
     * name be the same as name ID 6 entries in the 'name' table. Note that, in an
     * OpenType font collection file, a single 'CFF ' table can be shared across
     * multiple fonts; names used by applications must be those provided in the
     * 'name' table, not the Name INDEX entry. The CFF Top DICT must specify a
     * CharstringType value of 2. The numGlyphs field in the 'maxp' table must be
     * the same as the number of entries in the CFF's CharStrings INDEX. The
     * OpenType font glyph index is the same as the CFF glyph index for all glyphs
     * in the font.
     *
     * Note: In contrast to the Java original, which retains a single shared table
     * buffer and creates views onto it, the C++ conversion copies the table into
     * a secure buffer and creates secure copies of the remaining buffer per offset,
     * see dataInputForOffset().
     *
     * @see CffFont
     * @see https://docs.microsoft.com/en-us/typography/opentype/spec/cff
     * @see https://wwwimages2.adobe.com/content/dam/acom/en/devnet/font/pdfs/5176.CFF.pdf
     * @see https://wwwimages2.adobe.com/content/dam/acom/en/devnet/font/pdfs/5177.Type2.pdf
     */
    class CffTable final : public Table<CffTable> {
      private:
        uint8_t m_major;
        uint8_t m_minor;
        uint8_t m_hdrSize;
        uint8_t m_offSize;
        cff::NameIndex m_nameIndex;
        cff::TopDictIndex m_topDictIndex;
        cff::StringIndex m_stringIndex;
        cff::Index m_globalSubrIndex;
        std::vector<std::shared_ptr<cff::CffFont>> m_fonts;
        io::secure_vector<uint8_t> m_buf;  ///< Buffer holding the complete table data

        // FIXME CLONE
#if 0
      protected:
        CffTable(const CffTable &o) noexcept = default;

        CffTable clone_table() final {
            CffTable t(*this); // partial
            if (!isValid()) {
                return t;
            }
            const size_t count = m_fonts.size();
            t.m_fonts.clear();
            t.m_fonts.reserve(count);
            for (std::shared_ptr<cff::CffFont> & f : m_fonts) {
                t.m_fonts.push_back(f->clone(this));
                if (!t.m_fonts.back()->isValid()) {
                    t.invalidate();
                    return t;
                }
            }
            setValid();
            return t;
        }
#endif

      public:
        constexpr CffTable() noexcept = default;

        CffTable(CffTable &&o) noexcept
        : BaseType(std::move(o)),
          m_major(o.m_major), m_minor(o.m_minor), m_hdrSize(o.m_hdrSize), m_offSize(o.m_offSize),
          m_nameIndex(std::move(o.m_nameIndex)), m_topDictIndex(std::move(o.m_topDictIndex)),
          m_stringIndex(std::move(o.m_stringIndex)), m_globalSubrIndex(std::move(o.m_globalSubrIndex)),
          m_fonts(std::move(o.m_fonts)), m_buf(std::move(o.m_buf))
        {
            if (isValid()) {
                for (std::shared_ptr<cff::CffFont> & f : m_fonts) {
                    f->rebind(this);
                }
            } else {
                invalidate();
            }
        }
        CffTable &operator=(CffTable &&o) noexcept {
            if (this == &o) {
                return *this;
            }
            BaseType::operator=(std::move(o));
            m_major = o.m_major;
            m_minor = o.m_minor;
            m_hdrSize = o.m_hdrSize;
            m_offSize = o.m_offSize;
            m_nameIndex = std::move(o.m_nameIndex);
            m_topDictIndex = std::move(o.m_topDictIndex);
            m_stringIndex = std::move(o.m_stringIndex);
            m_globalSubrIndex = std::move(o.m_globalSubrIndex);
            m_fonts = std::move(o.m_fonts);
            m_buf = std::move(o.m_buf);
            if (isValid()) {
                for (std::shared_ptr<cff::CffFont> & f : m_fonts) {
                    f->rebind(this);
                }
            } else {
                invalidate();
            }
            return *this;
        }

        /**
         * Creates a new instance of Cff
         *
         * @param in byte-stream, must be in big-endian mode
         * @param length the size of the table in bytes
         */
        bool read(jau::io::ByteStream &in, const uint32_t length) noexcept;

      protected:
        void invalidate_impl() noexcept final {
            m_major = 0;
            m_minor = 0;
            m_hdrSize = 0;
            m_offSize = 0;
            m_nameIndex.invalidate();
            m_topDictIndex.invalidate();
            m_stringIndex.invalidate();
            m_globalSubrIndex.invalidate();
            m_fonts.clear();
            m_buf.clear();
        }

      public:
        constexpr uint32_t type() const noexcept override { return CFF; }

        /// Major header field
        constexpr uint8_t major() const noexcept { return m_major; }
        /// Minor header field
        constexpr uint8_t minor() const noexcept { return m_minor; }
        /// Header size field
        constexpr uint8_t headerSize() const noexcept { return m_hdrSize; }
        /// Offset size field
        constexpr uint8_t offsetSize() const noexcept { return m_offSize; }

        /**
         * Returns a byte-stream over the table buffer starting at the given offset.
         *
         * In contrast to the Java original, which returns a view onto the shared
         * table buffer, the returned stream copies the remaining table data into
         * its own secure buffer.
         *
         * @param offset offset into the table buffer
         * @return the byte-stream in big-endian read-mode,
         *         nullptr if the offset is out of range or allocation failed
         */
        std::unique_ptr<jau::io::ByteStream> dataInputForOffset(const size_t offset) const noexcept {
            if (offset > m_buf.size()) {
                return nullptr;
            }
            std::unique_ptr<jau::io::ByteStream> di = nullptr;
            if (!do_noexcept([&]() {
                    di = std::make_unique<jau::io::ByteStream_SecMemory>(m_buf.data() + offset, m_buf.size() - offset,
                                                                         jau::io::iomode_t::read, jau::lb_endian_t::big);
                })) {
                return nullptr;
            }
            return di;
        }

        /// Returns the Name INDEX, !isValid() if this instance is invalid
        const cff::NameIndex &nameIndex() const noexcept { return m_nameIndex; }

        /// Returns the String INDEX, !isValid() if this instance is invalid
        const cff::StringIndex &stringIndex() const noexcept { return m_stringIndex; }

        /// Returns the global Subrs INDEX, !isValid() if this instance is invalid
        const cff::Index &globalSubrIndex() const noexcept { return m_globalSubrIndex; }

        /**
         * Returns the font at the given font index,
         * nullptr if the font index is out of range.
         */
        const cff::CffFont *font(const size_t fontIndex) const noexcept {
            return fontIndex < m_fonts.size() ? m_fonts[fontIndex].get() : nullptr;
        }

        std::string toString() const noexcept override {
            std::string sb;
            jau::reserve_string(sb, 2 * jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "'CFF' Table - Compact Font Format\n---------------------------------\n");
            jau_append_string(sb, "\nName INDEX\n%s", m_nameIndex ? m_nameIndex.toString() : "n/a");
            jau_append_string(sb, "\nTop DICT INDEX\n%s", m_topDictIndex ? m_topDictIndex.toString() : "n/a");
            jau_append_string(sb, "\nString INDEX\n%s", m_stringIndex ? m_stringIndex.toString() : "n/a");
            jau_append_string(sb, "\nGlobal Subr INDEX\n%s", m_globalSubrIndex ? m_globalSubrIndex.toString() : "n/a");
            for (size_t i = 0; i < m_fonts.size(); ++i) {
                jau_append_string(sb, "\nCharStrings INDEX %u\n", uint32_t(i));
                if (const cff::Index &csi = m_fonts[i]->charStringsIndex()) {
                    jau_append_string(sb, "%s", csi);
                }
            }
            return sb;
        }
    };
}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST2_OT_TABLE_CFF_HPP_
