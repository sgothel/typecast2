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

#ifndef JAU_FONT_TYPECAST_CFF_CHARSET_HPP_
#define JAU_FONT_TYPECAST_CFF_CHARSET_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::cff {

    /**
     * CFF charset
     *
     * Abstract base class of the CFF charset formats 0, 1 and 2,
     * mapping glyph IDs to CFF String IDs (SID).
     *
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class Charset : public Validity<Charset> {
      public:
        constexpr Charset() noexcept = default;

        Charset(const Charset &) noexcept = default;
        Charset &operator=(const Charset &) noexcept = default;
        Charset(Charset &&) noexcept = default;
        Charset &operator=(Charset &&) noexcept = default;

        virtual std::shared_ptr<Charset> clone() = 0;

        /// Returns the charset format, 0, 1 or 2.
        virtual uint8_t format() const noexcept = 0;

        /**
         * Returns the CFF String ID (SID) of the glyph with the given glyph ID.
         *
         * @param gid the glyph ID, `0` for `.notdef`
         * @return the SID, `0` if `gid` is `0` (`.notdef`) or not covered by this charset
         */
        virtual uint16_t sid(const uint16_t gid) const noexcept = 0;

        /**
         * Reads a Charset of the given format from binary encoding.
         *
         * The byte-stream must be positioned right after the format selector.
         *
         * @param format the charset format, 0, 1 or 2
         * @param glyphCount the total number of glyphs of the font
         * @param in byte-stream, must be in big-endian mode
         * @return the Charset instance, or nullptr on unsupported format or read failure
         */
        virtual bool read(jau::io::ByteStream &in, const size_t glyphCount) noexcept = 0;

        static std::shared_ptr<Charset> create(const uint8_t format) noexcept;
    };

    /**
     * Charset range of the CFF charset format 1 and 2
     *
     * Abstract base class of a single charset range, mapping a contiguous
     * range of glyph IDs to a contiguous range of CFF String IDs (SID).
     *
     * @see CharsetFormat1
     * @see CharsetFormat2
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetRange : public Validity<CharsetRange> {
      public:
        CharsetRange() noexcept = default;

        CharsetRange(const CharsetRange &) noexcept = default;
        CharsetRange &operator=(const CharsetRange &) noexcept = default;
        CharsetRange(CharsetRange &&) noexcept = default;
        CharsetRange &operator=(CharsetRange &&) noexcept = default;

        /// The CFF String ID (SID) of the first glyph of this range.
        virtual uint16_t first() const noexcept = 0;

        /// Number of glyphs of this range minus one.
        virtual uint16_t left() const noexcept = 0;
    };

    /**
     * Charset range of the CFF charset format 1
     *
     * The first SID is stored as 2-byte value,
     * the number of remaining glyphs minus one as 1-byte value.
     *
     * @see CharsetRange
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetRange1 final : public CharsetRange {
      private:
        uint16_t m_first;
        uint8_t m_left;

      public:
        CharsetRange1() noexcept = default;

        CharsetRange1(const CharsetRange1 &) noexcept = default;
        CharsetRange1 &operator=(const CharsetRange1 &) noexcept = default;
        CharsetRange1(CharsetRange1 &&) noexcept = default;
        CharsetRange1 &operator=(CharsetRange1 &&) noexcept = default;

        /**
         * Creates a CharsetRange1 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CharsetRange1(jau::io::ByteStream &in) noexcept {
            if (in.readU16(m_first) && in.readU8(m_left)) {
                setValid();
            }
        }

      protected:
        void invalidate_impl() noexcept final {
            m_first = 0;
            m_left = 0;
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<CharsetRange1>(); }

        constexpr uint16_t first() const noexcept override { return m_first; }

        /// Number of glyphs of this range minus one; widened to `uint16_t` for the polymorphic interface.
        constexpr uint16_t left() const noexcept override { return m_left; }
    };

    /**
     * Charset range of the CFF charset format 2
     *
     * The first SID and the number of remaining glyphs minus one
     * are both stored as 2-byte values.
     *
     * @see CharsetRange
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetRange2 final : public CharsetRange {
      private:
        uint16_t m_first;
        uint16_t m_left;

      public:
        CharsetRange2() noexcept = default;

        CharsetRange2(const CharsetRange2 &) noexcept = default;
        CharsetRange2 &operator=(const CharsetRange2 &) noexcept = default;
        CharsetRange2(CharsetRange2 &&) noexcept = default;
        CharsetRange2 &operator=(CharsetRange2 &&) noexcept = default;

        /**
         * Creates a CharsetRange2 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        CharsetRange2(jau::io::ByteStream &in) noexcept {
            if (in.readU16(m_first) && in.readU16(m_left)) {
                setValid();
            }
        }

      protected:
        void invalidate_impl() noexcept override {
            m_first = 0;
            m_left = 0;
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<CharsetRange2>(); }

        constexpr uint16_t first() const noexcept override { return m_first; }

        constexpr uint16_t left() const noexcept override { return m_left; }
    };

    /**
     * CFF charset format 0
     *
     * The SIDs are explicitly encoded, one 2-byte SID per glyph,
     * starting at glyph ID 1; glyph ID 0 (`.notdef`) is implicit and maps to SID 0.
     *
     * @see Charset
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetFormat0 final : public Charset {
      private:
        std::vector<uint16_t> m_glyph;  ///< Array of SIDs, glyph ID `i + 1` maps to `m_glyph[i]`

      public:
        constexpr CharsetFormat0() noexcept = default;
        CharsetFormat0(const CharsetFormat0 &) = default;
        CharsetFormat0 &operator=(const CharsetFormat0 &) = default;
        CharsetFormat0(CharsetFormat0 &&) noexcept = default;
        CharsetFormat0 &operator=(CharsetFormat0 &&) noexcept = default;

        std::shared_ptr<Charset> clone() final { return std::make_shared<CharsetFormat0>(*this); }

        /**
         * Creates a CharsetFormat0 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param glyphCount the total number of glyphs of the font
         */
        bool read(jau::io::ByteStream &in, const size_t glyphCount) noexcept final {
            if (glyphCount < 1) {
                invalidate();
                return false;
            }
            const size_t count = glyphCount - 1;  // minus 1 because .notdef is omitted
            if (!resize_noexcept(count, m_glyph)) {
                invalidate();
                return false;
            }
            for (size_t i = 0; i < count; ++i) {
                if (!in.readU16(m_glyph[i])) {
                    invalidate();
                    return false;
                }
            }
            setValid();
            return true;
        }

      protected:
        void invalidate_impl() noexcept override {
            m_glyph.clear();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<CharsetFormat0>(); }

        constexpr uint8_t format() const noexcept override { return 0; }

        uint16_t sid(const uint16_t gid) const noexcept override {
            if (gid == 0) {
                return 0;
            }
            return size_t(gid - 1) < m_glyph.size() ? m_glyph[gid - 1] : 0;
        }
    };

    /**
     * CFF charset format 1
     *
     * The glyph IDs are encoded as a series of ranges, each range mapping
     * a contiguous range of glyph IDs to a contiguous range of CFF String IDs (SID).
     *
     * @see Charset
     * @see CharsetRange1
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetFormat1 final : public Charset {
      private:
        std::vector<CharsetRange1> m_charsetRanges;

      public:
        constexpr CharsetFormat1() noexcept = default;
        CharsetFormat1(const CharsetFormat1 &) = default;
        CharsetFormat1 &operator=(const CharsetFormat1 &) = default;
        CharsetFormat1(CharsetFormat1 &&) noexcept = default;
        CharsetFormat1 &operator=(CharsetFormat1 &&) noexcept = default;

        std::shared_ptr<Charset> clone() final { return std::make_shared<CharsetFormat1>(*this); }

        /**
         * Creates a CharsetFormat1 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param glyphCount the total number of glyphs of the font
         */
        bool read(jau::io::ByteStream &in, const size_t glyphCount) noexcept final {
            if (glyphCount > 0) {
                // Each range covers at least one glyph, hence at most glyphCount ranges
                if (!reserve_noexcept(glyphCount, m_charsetRanges)) {
                    invalidate();
                    return false;
                }
            }
            int32_t glyphsCovered = int32_t(glyphCount) - 1;  // minus 1 because .notdef is omitted
            while (glyphsCovered > 0) {
                CharsetRange1 range(in);
                if (!range.isValid()) {
                    invalidate();
                    return false;
                }
                m_charsetRanges.push_back(range);
                glyphsCovered -= range.left() + 1;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_charsetRanges.clear();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<CharsetFormat1>(); }

        constexpr uint8_t format() const noexcept override { return 1; }

        uint16_t sid(const uint16_t gid) const noexcept override {
            if (gid == 0) {
                return 0;
            }

            // Count through the ranges to find the one of interest
            int32_t count = 1;
            for (const auto &range : m_charsetRanges) {
                if (gid <= range.left() + count) {
                    return uint16_t(gid - count + range.first());
                }
                count += range.left() + 1;
            }
            return 0;
        }
    };

    /**
     * CFF charset format 2
     *
     * The glyph IDs are encoded as a series of ranges, each range mapping
     * a contiguous range of glyph IDs to a contiguous range of CFF String IDs (SID).
     *
     * @see Charset
     * @see CharsetRange2
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5176.CFF.pdf
     */
    class CharsetFormat2 final : public Charset {
      private:
        std::vector<CharsetRange2> m_charsetRanges;

      public:
        constexpr CharsetFormat2() noexcept = default;
        CharsetFormat2(const CharsetFormat2 &) = default;
        CharsetFormat2 &operator=(const CharsetFormat2 &) = default;
        CharsetFormat2(CharsetFormat2 &&) noexcept = default;
        CharsetFormat2 &operator=(CharsetFormat2 &&) noexcept = default;

        std::shared_ptr<Charset> clone() final { return std::make_shared<CharsetFormat2>(*this); }

        /**
         * Creates a CharsetFormat2 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @param glyphCount the total number of glyphs of the font
         */
        bool read(jau::io::ByteStream &in, const size_t glyphCount) noexcept final {
            if (glyphCount > 0) {
                // Each range covers at least one glyph, hence at most glyphCount ranges
                if (!reserve_noexcept(glyphCount, m_charsetRanges)) {
                    invalidate();
                    return false;
                }
            }
            int32_t glyphsCovered = int32_t(glyphCount) - 1;  // minus 1 because .notdef is omitted
            while (glyphsCovered > 0) {
                CharsetRange2 range(in);
                if (!range.isValid()) {
                    invalidate();
                    return false;
                }
                m_charsetRanges.push_back(range);
                glyphsCovered -= range.left() + 1;
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_charsetRanges.clear();
        }

      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<CharsetFormat2>(); }

        constexpr uint8_t format() const noexcept override { return 2; }

        uint16_t sid(const uint16_t gid) const noexcept override {
            if (gid == 0) {
                return 0;
            }

            // Count through the ranges to find the one of interest
            int32_t count = 1;
            for (const auto &range : m_charsetRanges) {
                if (gid <= range.left() + count) {
                    return uint16_t(gid - count + range.first());
                }
                count += range.left() + 1;
            }
            return 0;
        }
    };

    inline std::shared_ptr<Charset> Charset::create(const uint8_t format) noexcept {
        std::shared_ptr<Charset> c = nullptr;
        if (0u == format) {
            do_noexcept([&]() { c = std::make_shared<CharsetFormat0>(); });
        } else if (1u == format) {
            do_noexcept([&]() { c = std::make_shared<CharsetFormat1>(); });
        } else if (2u == format) {
            do_noexcept([&]() { c = std::make_shared<CharsetFormat2>(); });
        }
        return c;
    }

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_CHARSET_HPP_
