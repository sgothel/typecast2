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

#ifndef JAU_FONT_TYPECAST_OT_TTFONT_HPP_
#define JAU_FONT_TYPECAST_OT_TTFONT_HPP_

#include <cstdint>
#include <cstdio>
#include <string>
#include "jau/cpp_lang_util.hpp"

#include <jau/font/typecast2/ot/glyph.hpp>
#include <jau/font/typecast2/ot/otfont.hpp>
#include <jau/font/typecast2/ot/table/gasp.hpp>
#include <jau/font/typecast2/ot/table/glyf.hpp>
#include <jau/font/typecast2/ot/table/hdmx.hpp>
#include <jau/font/typecast2/ot/table/hmtx.hpp>
#include <jau/font/typecast2/ot/table/kern.hpp>
#include <jau/font/typecast2/ot/table/loca.hpp>
#include <jau/font/typecast2/ot/table/svg.hpp>
#include <jau/font/typecast2/ot/table/vdmx.hpp>
#include <jau/font/typecast2/ot/ttglyph.hpp>
#include <jau/io/byte_stream.hpp>

namespace jau::font::typecast2::ot {

    /**
     * TrueType font
     *
     * The TrueType font, using the 'glyf' table for the glyph outlines.
     * Converted from Java `TTFont`.
     *
     * The Java constructors taking a `File` or an `InputStream` map to the static
     * openFile() factory and to a caller-provided `jau::io::ByteStream`, respectively.
     * @see OTFont
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/glyf
     */
    class TTFont final : public OTFont {
      private:
        table::GlyfTable m_glyfTable;
        table::GaspTable m_gaspTable;
        table::KernTable m_kernTable;
        table::HdmxTable m_hdmxTable;
        table::VdmxTable m_vdmxTable;
        table::SvgTable  m_svgTable;

        /**
         * Reads the table directory.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         * @param directoryOffset the offset of the table directory within the stream
         * @return the table directory, invalid if the stream seek or reading failed
         */
        static table::TableDirectory readTableDir(jau::io::ByteStream &in, const uint32_t directoryOffset) noexcept {
            table::TableDirectory directory;
            if (in.byteOrder() != jau::lb_endian_t::big) {
                return directory;
            }
            if (in.seekMark() &&
                directoryOffset == in.discard(directoryOffset)) {
                directory = table::TableDirectory(in);
            }
            return directory;
        }

      public:
        TTFont() noexcept = default;

        TTFont(const TTFont &) noexcept = delete;
        TTFont &operator=(const TTFont &) noexcept = delete;

        TTFont(TTFont &&) noexcept = default;
        TTFont &operator=(TTFont &&) noexcept = default;

      protected:
        void invalidate_impl() noexcept override {
            m_glyfTable.invalidate("TTFont invalidated");
            m_gaspTable.invalidate("TTFont invalidated");
            m_kernTable.invalidate("TTFont invalidated");
            m_hdmxTable.invalidate("TTFont invalidated");
            m_vdmxTable.invalidate("TTFont invalidated");
            m_svgTable.invalidate("TTFont invalidated");
            OTFont::invalidate_impl();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<TTFont>(); }

        /**
         * Read a TrueType font.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         * @param directoryOffset The Table Directory offset within the file. For a
         *                        regular TTF/OTF file this will be zero, but for a TTC (Font Collection)
         *                        the offset is retrieved from the TTC header.  For a Mac font resource,
         *                        offset is retrieved from the resource headers.
         * @param tablesOrigin The point the table offsets are calculated from.
         *                     Once again, in a regular TTF file, this will be zero.  In a TTC is is
         *                     also zero, but within a Mac resource, it is the beginning of the
         *                     individual font resource data.
         */
        bool read(jau::io::ByteStream &in, const uint32_t directoryOffset, const uint32_t tablesOrigin) noexcept
        {
            invalidate("read start");
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate("input stream not big-endian");
                return false;
            }
            if (!OTFont::read(in, readTableDir(in, directoryOffset), tablesOrigin)) {
                return false;
            }
            // 'loca' is required by 'glyf'
            const uint32_t locaLength = seekTable(tableDirectory(), in, tablesOrigin, table::TableID::LOCA);
            if (locaLength > 0) {
                table::LocaTable loca;
                if (!loca.read(in, locaLength, headTable(), maxpTable())) {
                    invalidate("loca invalid");
                    return false;
                }

                // If this is a TrueType outline, then we'll have at least the
                // 'glyf' table (along with the 'loca' table)
                const uint32_t glyfLength = seekTable(tableDirectory(), in, tablesOrigin, table::TableID::GLYF);
                if (glyfLength > 0) {
                    if (!m_glyfTable.read(in, glyfLength, maxpTable(), loca)) {
                        invalidate("glyf invalid");
                        return false;
                    }
                } else {
                    invalidate("glyf zero length");
                    return false;
                }
            }

            if (seekTable(tableDirectory(), in, tablesOrigin, table::TableID::SVG) > 0) {
                if (!m_svgTable.read(in)) {
                    invalidate("svg invalid");
                    return false;
                }
            }
            if (seekTable(tableDirectory(), in, tablesOrigin, table::TableID::GASP) > 0) {
                if (!m_gaspTable.read(in)) {
                    invalidate("gasp invalid");
                    return false;
                }
            }
            if (seekTable(tableDirectory(), in, tablesOrigin, table::TableID::KERN) > 0) {
                if (!m_kernTable.read(in)) {
                    invalidate("kern invalid");
                    return false;
                }
            }
            const uint32_t hdmxLength = seekTable(tableDirectory(), in, tablesOrigin, table::TableID::HDMX);
            if (hdmxLength > 0) {
                if (!m_hdmxTable.read(in, hdmxLength, maxpTable())) {
                    invalidate("hdmx invalid");
                    return false;
                }
            }
            if (seekTable(tableDirectory(), in, tablesOrigin, table::TableID::VDMX) > 0) {
                if (!m_vdmxTable.read(in)) {
                    invalidate("vdmx invalid");
                    return false;
                }
            }
            return true;
        }

        /**
         * Read from a standalone font file.
         *
         * @param path the path of the font file
         * @return true if read successfully, otherwise false (empty if the file doesn't exist or cannot be read)
         * @see read(jau::io::ByteStream&, int32_t, int32_t)
         * @see isValid()
         */
        bool read(const std::string &path) noexcept {
            io::ByteStream_File in(path, io::iomode_t::read, io::fs::fmode_t::def_file_prot, lb_endian_t::big);
            if (!in.isOpen() || !in.hasContentSize() || !in.setMark(in.contentSize())) {
                invalidate("file -> input failure");
                return false;
            }
            return read(in, 0, 0);
        }

        /**
         * Read from a standalone font file.
         *
         * @param path the path of the font file
         * @return the TTFont instance, or empty if the file doesn't exist or cannot be read
         * @see read(std::string&)
         * @see isValid()
         */
        TTFont(const std::string &path) noexcept {
            read(path);
        }

        constexpr const table::GlyfTable &glyfTable() const noexcept { return m_glyfTable; }

        /// Optional SVG table.
        constexpr const table::SvgTable  &svgTable() const noexcept { return m_svgTable; }

        constexpr const table::GaspTable &gaspTable() const noexcept { return m_gaspTable; }

        constexpr const table::KernTable &kernTable() const noexcept { return m_kernTable; }

        constexpr const table::HdmxTable &hdmxTable() const noexcept { return m_hdmxTable; }

        constexpr const table::VdmxTable &vdmxTable() const noexcept { return m_vdmxTable; }

        /**
         * Return number of {@link Glyph} IDs available, i.e. retrievable via glyph(uint16_t) [0..count).
         */
        uint16_t glyphCount() const noexcept override { return m_glyfTable ? m_glyfTable.size() : 0; }

        /**
         * Return the {@link Glyph} using given ID, see glyphCount().
         */
        GlyphSRef glyph(const uint16_t i) const noexcept override{
            const table::GlyfTable &glyf = glyfTable();
            if (!glyf) {
                return nullptr;
            }
            if (i >= glyf.size()) {
                return nullptr;
            }
            const table::HmtxTable &hmtx = hmtxTable();
            if (!hmtx) {
                return nullptr;
            }
            const table::GlyfDescript *glyfDescr = glyf.description(i);
            if (!glyfDescr) {
                return nullptr;
            }
            GlyphSRef r;
            do_noexcept([&](){ r = std::make_shared<TTGlyph>(*glyfDescr, hmtx.leftSideBearing(i), hmtx.advanceWidth(i)); });
            return r->isValid() ? r : nullptr;
        }

        /**
         * Dumps information of all tables to the given stream.
         */
        void dump(FILE *stream) const noexcept override {
            OTFont::dump(stream);
            if (nullptr != stream) {
                glyfTable().dump(stream);
                svgTable().dump(stream);
                gaspTable().dump(stream);
                kernTable().dump(stream);
                hdmxTable().dump(stream);
                vdmxTable().dump(stream);
            }
        }
    };
    typedef std::shared_ptr<TTFont> TTFontSRef;

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_TTFONT_HPP_
