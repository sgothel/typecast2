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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_CLASSDEF_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_CLASSDEF_HPP_

#include <memory>
#include <vector>

#include <jau/cpp_lang_util.hpp>
#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/ot/table/range.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Class definition sub-table
     *
     * The class definition table defines the class determination for each
     * glyph used within a GSUB/GPOS subtable. Format 1 uses an array of
     * class values, format 2 uses range records.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#class-definition-table
     */
    class ClassDef : public Validity<ClassDef> {
      public:
        ClassDef() noexcept = default;

        ClassDef(const ClassDef &) = default;
        ClassDef &operator=(const ClassDef &) = default;
        ClassDef(ClassDef &&) noexcept = default;
        ClassDef &operator=(ClassDef &&) noexcept = default;

        /// Returns the class definition table format, 1 or 2.
        virtual uint16_t format() const noexcept = 0;

        /**
         * Reads a ClassDef table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         * @return the ClassDef instance, or nullptr on unsupported format or read failure
         */
        static std::shared_ptr<ClassDef> read(jau::io::ByteStream &in) noexcept;
    };

    /**
     * Class definition sub-table, Format 1
     *
     * Glyph class values are stored in a simple array, one class value per
     * glyph, starting at StartGlyphID.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#class-definition-format-1
     * @see ClassDef
     */
    class ClassDefFormat1 final : public ClassDef {
      private:
        uint16_t m_startGlyph;
        uint16_t m_glyphCount;
        std::vector<uint16_t> m_classValues;

      public:
        ClassDefFormat1(const ClassDefFormat1 &) = default;
        ClassDefFormat1 &operator=(const ClassDefFormat1 &) = default;
        ClassDefFormat1(ClassDefFormat1 &&) noexcept = default;
        ClassDefFormat1 &operator=(ClassDefFormat1 &&) noexcept = default;

        /**
         * Creates a ClassDefFormat1 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        ClassDefFormat1(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_startGlyph) || !in.readU16(m_glyphCount)) {
                invalidate();
                return;
            }
            if (m_glyphCount > 0u) {
                const size_t count = m_glyphCount;
                if(!reserve_noexcept(count, m_classValues)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    uint16_t classValue;
                    if (!in.readU16(classValue)) {
                        invalidate();
                        return;
                    }
                    m_classValues.push_back(classValue);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_startGlyph = 0;
            m_glyphCount = 0;
            m_classValues.clear();
        }
      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<ClassDefFormat1>(); }

        constexpr uint16_t format() const noexcept override { return 1; }

        /// StartGlyphID, first glyph ID of the class value array.
        constexpr uint16_t startGlyph() const noexcept { return m_startGlyph; }

        /// GlyphCount, number of glyphs in the class value array.
        constexpr uint16_t glyphCount() const noexcept { return m_glyphCount; }

        /// Array of class values, one per glyph starting at startGlyph().
        constexpr const std::vector<uint16_t> &classValues() const noexcept { return m_classValues; }

        /// Returns the i-th class value, 0 if out of range.
        constexpr uint16_t classValue(const size_t i) const noexcept {
            return i < m_classValues.size() ? m_classValues[i] : 0u;
        }
    };

    /**
     * Class definition sub-table, Format 2
     *
     * Glyph class values are stored as ranges of contiguous glyph IDs, each
     * range mapped to a range of contiguous class values.
     * ClassValue(GlyphID) = StartClassIndex + GlyphID - StartGlyphID
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/chapter2#class-definition-format-2
     * @see ClassDef
     * @see RangeRecord
     */
    class ClassDefFormat2 final : public ClassDef {
      private:
        uint16_t m_classRangeCount;
        std::vector<RangeRecord> m_ranges;  ///< ClassRangeRecords, see RangeRecord

      public:
        ClassDefFormat2(const ClassDefFormat2 &) = default;
        ClassDefFormat2 &operator=(const ClassDefFormat2 &) = default;
        ClassDefFormat2(ClassDefFormat2 &&) noexcept = default;
        ClassDefFormat2 &operator=(ClassDefFormat2 &&) noexcept = default;

        /**
         * Creates a ClassDefFormat2 from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        ClassDefFormat2(jau::io::ByteStream &in) noexcept {
            if (!in.readU16(m_classRangeCount)) {
                invalidate();
                return;
            }
            if (m_classRangeCount > 0u) {
                const size_t count = m_classRangeCount;
                if(!reserve_noexcept(count, m_ranges)) {
                    invalidate();
                    return;
                }
                for (size_t i = 0; i < count; ++i) {
                    RangeRecord record(in);
                    if (!record.isValid()) {
                        invalidate();
                        return;
                    }
                    m_ranges.push_back(record);
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_classRangeCount = 0;
            m_ranges.clear();
        }
      public:
        jau::type_info classType() const noexcept override { return jau::make_ctti<ClassDefFormat2>(); }

        constexpr uint16_t format() const noexcept override { return 2; }

        /// ClassRangeCount, number of class range records in this table.
        constexpr uint16_t classRangeCount() const noexcept { return m_classRangeCount; }

        /// Array of class range records.
        constexpr const std::vector<RangeRecord> &ranges() const noexcept { return m_ranges; }
    };

    inline std::shared_ptr<ClassDef> ClassDef::read(jau::io::ByteStream &in) noexcept {
        if (in.byteOrder() != jau::lb_endian_t::big) {
            return nullptr;
        }
        uint16_t format;
        if (!in.readU16(format)) {
            return nullptr;
        }
        std::shared_ptr<ClassDef> classDef = nullptr;
        if (1u == format) {
            std::shared_ptr<ClassDefFormat1> c1 = nullptr;
            if (do_noexcept([&]() { c1 = std::make_shared<ClassDefFormat1>(in); }) && c1->isValid()) {
                classDef = c1;
            }
        } else if (2u == format) {
            std::shared_ptr<ClassDefFormat2> c2 = nullptr;
            if (do_noexcept([&]() { c2 = std::make_shared<ClassDefFormat2>(in); }) && c2->isValid()) {
                classDef = c2;
            }
        }
        return classDef;
    }

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_CLASSDEF_HPP_
