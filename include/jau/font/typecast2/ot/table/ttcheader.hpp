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
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_TTCHEADER_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_TTCHEADER_HPP_

#include <cstdint>
#include <vector>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/fixed.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * TrueType Collection header
     *
     * The TTC header is a table directory common to all fonts in the collection,
     * followed by a directory of font tables for each font in the collection.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    class TTCHeader final : public Validity<TTCHeader> {
      private:
        uint32_t m_ttcTag;
        uint32_t m_version;
        uint32_t m_numFonts;
        std::vector<uint32_t> m_tableDirectoryOffsets;
        uint32_t m_dsigTag;
        uint32_t m_dsigLength;
        uint32_t m_dsigOffset;

      public:
        /**
         * TTC tag 'ttcf'
         * @see isTTC()
         */
        static constexpr uint32_t TTC_TAG = 0x74746366u;

        TTCHeader() noexcept = default;

        TTCHeader(const TTCHeader &) = default;
        TTCHeader &operator=(const TTCHeader &) = default;
        TTCHeader(TTCHeader &&) noexcept = default;
        TTCHeader &operator=(TTCHeader &&) noexcept = default;

        /**
         * Creates a TTCHeader from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        TTCHeader(jau::io::ByteStream &in) noexcept {
            if (!in.readU32Raw(m_ttcTag) ||
                !in.readU32(m_version) ||
                !in.readU32(m_numFonts))
            {
                invalidate();
                return;
            }
            if (!reserve_noexcept(m_numFonts, m_tableDirectoryOffsets)) {
                invalidate();
                return;
            }
            for (size_t i = 0; i < m_numFonts; ++i) {
                uint32_t dir;
                if (!in.readU32(dir)) {
                    invalidate();
                    return;
                }
                m_tableDirectoryOffsets.push_back(dir);
            }
            if (m_version == 0x00010000u) {
                if (!in.readU32(m_dsigTag)) {
                    invalidate();
                    return;
                }
            }
            if (in.readU32(m_dsigLength) &&
                in.readU32(m_dsigOffset)) {
                setValid();
            }
        }

      protected:
        void invalidate_impl() noexcept override {
            m_numFonts = 0;
            m_tableDirectoryOffsets.clear();
            m_dsigTag = 0;
            m_dsigLength = 0;
            m_dsigOffset = 0;
        }

      public:
        /// Fixed 16.16 version number, e.g. 1.0 or 2.0.
        float version() const noexcept { return fixed::floatValue(m_version); }

        /// Number of fonts in the collection.
        constexpr uint32_t fontCount() const noexcept { return m_numFonts; }

        /// Offset of the table directory of the i-th font in the collection, from start of the TTC file.
        constexpr uint32_t tableDirectory(const size_t i) const noexcept {
            return i < m_tableDirectoryOffsets.size() ? m_tableDirectoryOffsets[i] : 0u;
        }

        /// Tests if the stream starts with a TTC tag 'ttcf', consuming the 4-byte tag.
        static bool isTTC(jau::io::ByteStream &in) noexcept {
            uint32_t tag;
            return in.readU32Raw(tag) && tag == TTC_TAG;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_TTCHEADER_HPP_
