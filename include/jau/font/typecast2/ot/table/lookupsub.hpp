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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_LOOKUPSUB_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_LOOKUPSUB_HPP_

#include <string>
#include <jau/font/typecast2/ot/table/table.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Lookup subtable base class of the 'GSUB'/'GPOS' Lookup table
     *
     * Abstract base class for all GSUB and GPOS subtable formats,
     * see LookupSubtableFactory for the creation dispatch.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gsub
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/gpos
     */
    class LookupSubtable : public Validity<LookupSubtable> {
      public:
        LookupSubtable() noexcept = default;

        LookupSubtable(const LookupSubtable &) = default;
        LookupSubtable &operator=(const LookupSubtable &) = default;
        LookupSubtable(LookupSubtable &&) noexcept = default;
        LookupSubtable &operator=(LookupSubtable &&) noexcept = default;

        /**
         * Returns a string representation of the subtable type.
         *
         * @return string representation of the subtable type
         */
        virtual std::string getTypeAsString() const noexcept = 0;
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_LOOKUPSUB_HPP_
