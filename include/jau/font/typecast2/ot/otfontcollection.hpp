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

#ifndef JAU_FONT_TYPECAST_OT_OTFONTCOLLECTION_HPP_
#define JAU_FONT_TYPECAST_OT_OTFONTCOLLECTION_HPP_

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "jau/cpp_lang_util.hpp"

#include <jau/string_cfmt.hpp>
#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/table/ttcheader.hpp>
#include <jau/font/typecast2/ot/ttfont.hpp>

namespace jau::font::typecast2::ot {

    /**
     * A font collection, i.e. a TrueType Collection (TTC) file or a Mac font suitcase.
     *
     * Converted from Java `OTFontCollection`.
     *
     * Note that the Java `DataInputStream` marked at start with read-ahead set to the known
     * stream length maps to a `jau::io::ByteStream` w/ `setMark()` set accordingly.
     * The Java `File` based constructor maps to the static openFile() factory.
     * @see TTFont
     * @see table::TTCHeader
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class OTFontCollection final : public Validity<OTFontCollection> {
      private:
        table::TTCHeader m_ttcHeader;
        std::vector<TTFontSRef> m_fonts;
        std::string m_pathName;
        std::string m_fileName;
        bool m_resourceFork = false;

      public:
        constexpr OTFontCollection() noexcept = default;

        OTFontCollection(const OTFontCollection &) = delete;
        OTFontCollection &operator=(const OTFontCollection &) = delete;

        OTFontCollection(OTFontCollection &&) noexcept = default;
        OTFontCollection &operator=(OTFontCollection &&) noexcept = default;

        /**
         * Reads the OpenType font collection from the input stream.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            invalidate("read start");
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate("fonts: stream not in big-endian mode");
                return false;
            }
            if (!in.setMark(in.contentSize())) {
                invalidate(jau::cfmt::format("fonts: set-mark failed w/ stream-len %u", in.contentSize()));
            }

            if (m_resourceFork || std::string_view(m_pathName).ends_with(".dfont")) {
                // TODO:  This is a Macintosh font suitcase resource, reading the ResourceHeader,
                //        the ResourceMap and the 'sfnt' ResourceReferences is not yet converted,
                //        see mac::ResourceHeader, mac::ResourceMap, mac::ResourceType, mac::ResourceReference.
                invalidate("OTFontCollection: Mac fonts not ported yet");
                return false;
            }

            if (table::TTCHeader::isTTC(in)) {
                // This is a TrueType font collection
                if (!in.seekMark()) {
                    invalidate("seek-mark failed");
                    return false;
                }
                m_ttcHeader = table::TTCHeader(in);
                if (!m_ttcHeader) {
                    invalidate("ttc-header invalid");
                    return false;
                }
                const uint32_t dirCount = m_ttcHeader.fontCount();
                if (!resize_noexcept(dirCount, m_fonts)) {
                    invalidate(jau::cfmt::format("fonts: failed to reserve memory for %u fonts", dirCount));
                    return false;
                }
                for (uint32_t i = 0; i < dirCount; ++i) {
                    if (!do_noexcept([&]() { m_fonts[i] = std::make_shared<TTFont>(); }) ||
                        !m_fonts[i]->read(in, m_ttcHeader.tableDirectory(i), 0))
                    {
                        invalidate(jau::cfmt::format("fonts: font %u invalid", i));
                        invalidate();
                        return false;
                    }
                }
            } else {
                // This is a standalone font file
                if (!resize_noexcept(1, m_fonts) || !do_noexcept([&]() { m_fonts[0] = std::make_shared<TTFont>(); })) {
                    invalidate();
                    invalidate("fonts: failed to reserve memory for single fonts");
                    return false;
                }
                if (!m_fonts[0]->read(in, 0, 0)) {
                    invalidate("fonts: single font invalid");
                    return false;
                }

                // TODO T2Fonts
            }
            return setValid();
        }

        /**
         * Creates an OT font collection.
         *
         * @param in input stream marked at start with read-ahead set to known stream length,
         *           must be in big-endian mode
         */
        OTFontCollection(jau::io::ByteStream &in) noexcept {
            read(in);
        }

        /**
         * Opens a font collection file.
         *
         * @param path the path of the font file
         * @return the OTFontCollection instance, or empty if the file doesn't exist or cannot be read
         * @see OTFontCollection(jau::io::ByteStream&)
         */
        bool read(const std::string &path) noexcept {
            io::ByteStream_File in(path, io::iomode_t::read, io::fs::fmode_t::def_file_prot, lb_endian_t::big);
            if (!in.isOpen() || !in.hasContentSize() || !in.setMark(in.contentSize())) {
                invalidate("file -> input failure");
                return false;
            }
            m_pathName = path;
            const size_t pos = path.find_last_of('/');
            m_fileName = std::string::npos != pos ? path.substr(pos + 1) : path;
            return read(in);
        }

        OTFontCollection(const std::string &path) noexcept {
            read(path);
        }

      protected:
        void invalidate_impl() noexcept final {
            m_ttcHeader = table::TTCHeader();
            m_fonts.clear();
            m_pathName.clear();
            m_fileName.clear();
            m_resourceFork = false;
        }
      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<OTFontCollection>(); }

        /// The path name of the font file, empty if created from a stream.
        constexpr const std::string &pathName() const noexcept { return m_pathName; }

        /// The file name of the font file, empty if created from a stream.
        constexpr const std::string &fileName() const noexcept { return m_fileName; }

        /**
         * The TTC header, invalid if this is not a TrueType Collection but a standalone font file.
         */
        constexpr const table::TTCHeader &ttcHeader() const noexcept { return m_ttcHeader; }

        /** Return number of fonts available, i.e. retrievable via font(size_t) [0..count). */
        constexpr size_t fontCount() const noexcept { return m_fonts.size(); }

        /**
         * Return the font using given index, see fontCount().
         *
         * @return the font, or nullptr if index out of range
         */
        constexpr const TTFontSRef& font(const size_t i) const noexcept {
            static TTFontSRef none;
            return i < m_fonts.size() ? m_fonts[i] : none;
        }
    };

}  // namespace jau::font::typecast2::ot

#endif  // JAU_FONT_TYPECAST_OT_OTFONTCOLLECTION_HPP_
