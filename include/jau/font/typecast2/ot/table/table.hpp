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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_TABLE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_TABLE_HPP_

#include <cstdint>
#include <cstdio>
#include <string>

#include <jau/byte_util.hpp>
#include <jau/string_util.hpp>
#include <jau//validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/misc/fixed.hpp>

namespace jau::font::typecast2::ot::table {

    class TableID {
      public:
        // Table constants (table tags as four-character codes)
        static constexpr uint32_t BASE = cpu_to_be<uint32_t>(0x42415345u);  ///< Baseline data [OpenType]
        static constexpr uint32_t CFF  = cpu_to_be<uint32_t>(0x43464620u);  ///< PostScript font program (compact font format) [PostScript]
        static constexpr uint32_t COLR = cpu_to_be<uint32_t>(0x434f4c52u);  ///< Color Table
        static constexpr uint32_t CPAL = cpu_to_be<uint32_t>(0x4350414cu);  ///< Color Palette Table
        static constexpr uint32_t DSIG = cpu_to_be<uint32_t>(0x44534947u);  ///< Digital signature
        static constexpr uint32_t EBDT = cpu_to_be<uint32_t>(0x45424454u);  ///< Embedded bitmap data
        static constexpr uint32_t EBLC = cpu_to_be<uint32_t>(0x45424c43u);  ///< Embedded bitmap location data
        static constexpr uint32_t EBSC = cpu_to_be<uint32_t>(0x45425343u);  ///< Embedded bitmap scaling data
        static constexpr uint32_t GDEF = cpu_to_be<uint32_t>(0x47444546u);  ///< Glyph definition data [OpenType]
        static constexpr uint32_t GPOS = cpu_to_be<uint32_t>(0x47504f53u);  ///< Glyph positioning data [OpenType]
        static constexpr uint32_t GSUB = cpu_to_be<uint32_t>(0x47535542u);  ///< Glyph substitution data [OpenType]
        static constexpr uint32_t JSTF = cpu_to_be<uint32_t>(0x4a535446u);  ///< Justification data [OpenType]
        static constexpr uint32_t LTSH = cpu_to_be<uint32_t>(0x4c545348u);  ///< Linear threshold table
        static constexpr uint32_t MMFX = cpu_to_be<uint32_t>(0x4d4d4658u);  ///< Multiple master font metrics [PostScript]
        static constexpr uint32_t MMSD = cpu_to_be<uint32_t>(0x4d4d5344u);  ///< Multiple master supplementary data [PostScript]
        static constexpr uint32_t OS_2 = cpu_to_be<uint32_t>(0x4f532f32u);  ///< OS/2 and Windows specific metrics [r]
        static constexpr uint32_t PCLT = cpu_to_be<uint32_t>(0x50434c54u);  ///< PCL5
        static constexpr uint32_t VDMX = cpu_to_be<uint32_t>(0x56444d58u);  ///< Vertical Device Metrics table
        static constexpr uint32_t CMAP = cpu_to_be<uint32_t>(0x636d6170u);  ///< character to glyph mapping [r]
        static constexpr uint32_t CVT  = cpu_to_be<uint32_t>(0x63767420u);  ///< Control Value Table
        static constexpr uint32_t FPGM = cpu_to_be<uint32_t>(0x6670676du);  ///< font program
        static constexpr uint32_t FVAR = cpu_to_be<uint32_t>(0x66766172u);  ///< Apple's font variations table [PostScript]
        static constexpr uint32_t GASP = cpu_to_be<uint32_t>(0x67617370u);  ///< grid-fitting and scan conversion procedure (grayscale)
        static constexpr uint32_t GLYF = cpu_to_be<uint32_t>(0x676c7966u);  ///< glyph data [r]
        static constexpr uint32_t HDMX = cpu_to_be<uint32_t>(0x68646d78u);  ///< horizontal device metrics
        static constexpr uint32_t HEAD = cpu_to_be<uint32_t>(0x68656164u);  ///< font header [r]
        static constexpr uint32_t HHEA = cpu_to_be<uint32_t>(0x68686561u);  ///< horizontal header [r]
        static constexpr uint32_t HMTX = cpu_to_be<uint32_t>(0x686d7478u);  ///< horizontal metrics [r]
        static constexpr uint32_t KERN = cpu_to_be<uint32_t>(0x6b65726eu);  ///< kerning
        static constexpr uint32_t LOCA = cpu_to_be<uint32_t>(0x6c6f6361u);  ///< index to location [r]
        static constexpr uint32_t MAXP = cpu_to_be<uint32_t>(0x6d617870u);  ///< maximum profile [r]
        static constexpr uint32_t NAME = cpu_to_be<uint32_t>(0x6e616d65u);  ///< naming table [r]
        static constexpr uint32_t PREP = cpu_to_be<uint32_t>(0x70726570u);  ///< CVT Program
        static constexpr uint32_t POST = cpu_to_be<uint32_t>(0x706f7374u);  ///< PostScript information [r]
        static constexpr uint32_t SBIX = cpu_to_be<uint32_t>(0x73626978u);  ///< Extended Bitmaps
        static constexpr uint32_t VHEA = cpu_to_be<uint32_t>(0x76686561u);  ///< Vertical Metrics header
        static constexpr uint32_t VMTX = cpu_to_be<uint32_t>(0x766d7478u);  ///< Vertical Metrics
        static constexpr uint32_t SVG  = misc::fromStringTag("SVG ");  ///< SVG outlines
    };

    /**
     * OT Common Table
     *
     * Efficiency / Instance Integrity
     * - All sub-class overrides may be `final`
     * - Copy constructor and copy-assignment are publicly denied to ensure memory efficiency.
     * - Move constructor and move-assignment are allowed
     * - Complicated back-referencing tables members
     *   - Back referencing table member have to implement a `rebind(const ParentTable&)
     *     - Known complicated table sub-classes are
     *       - KernTable
     *       - GlyfTable
     *       - CffTable/CffFont/CharstringType2
     *     - Check `void cff::CffFont::rebind(ot::table::CffTable *newTable) noexcept`
     *
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otvarcommonformats
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/otff
     */
    template <class _Self>
    class Table : public TableID, public Validity<_Self> {
      public:
        using typename Validity<_Self>::Type;
        using typename Validity<_Self>::ValidityType;
        typedef Table<Type> BaseType;

        using ValidityType::classType;

      protected:
#if 0
        // FIXME CLONE: Do a cloneFrom, avoid copy-ctor
        Table(const Table &) noexcept = default;

        Table(const Table &o, bool valid) noexcept
        : ValidCycle(o), m_valid(valid) {}

        // virtual Type clone_table() { return Type(*reinterpret_cast<Type*>(this)); }
#endif

      public:
        constexpr Table() noexcept = default;

        Table(const Table &) noexcept = delete;
        Table &operator=(const Table &) = delete;

#if 1
        Table(Table &&) noexcept = default;
        Table &operator=(Table &&) noexcept = default;
#else
        // tracking move

        Table(Table &&o) noexcept
        : ValidityType(o)
        {
            jau_fprintf(stderr, "Move-Constr Table[%s]\n", classType());
        }
        Table &operator=(Table &&o) noexcept {
            if (this == &o) {
                jau_fprintf(stderr, "Move-Assign Table[%s]: self\n", classType());
                return *this;
            }
            ValidityType::operator=(std::move(o));
            jau_fprintf(stderr, "Move-Assign Table[%s]: other\n", classType());
            return *this;
        }
#endif

        // FIXME CLONE
        #if 0
        /// Clone this object. In case an exception has been caught, a default instance w/ isValid() == false is returned.
        Type clone() noexcept {
            return do_noexcept<Type>([&]() {
                return clone_table();
            });
        }
        #endif

        /// Returns type code of this table.
        constexpr virtual uint32_t type() const noexcept = 0;

        /// Returns a string representation of this Table.
        virtual std::string toString() const noexcept = 0;

        /// Writes full debug information to the given stream.
        virtual void dump(FILE *stream) const noexcept {
            fputs(toString().c_str(), stream);
        }
    };

    template <class _Self>
    inline std::ostream & operator << (std::ostream &out, const Table<_Self> &v) {
        out << v.toString();
        return out;
    }

} // namespace jau::font::typecast2::ot::table

#endif // JAU_FONT_TYPECAST_OT_TABLE_TABLE_HPP_
