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

#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

#include <jau/font/typecast2/ot/table/glyf.hpp>
#include <jau/font/typecast2/ot/table/glyfcompdesc.hpp>

namespace jau::font::typecast2::ot::table {
    GlyfCompositeDescript::GlyfCompositeDescript(GlyfTable *const parentTable, const uint16_t glyphIndex, jau::io::ByteStream &di) noexcept
    : GlyfDescript(parentTable, glyphIndex, di)
    {
        if (!isValid()) {
            return;
        }

        // Get all of the composite components
        uint16_t firstIndex = 0;
        uint16_t firstContour = 0;
        for (;;) {
            GlyfCompositeComp comp(firstIndex, firstContour, di);
            if (!comp.isValid()) {
                invalidate();
                return;
            }
            if (m_components.size() == m_components.capacity()) {
                if (!reserve_noexcept(m_components.size() + 8, m_components)) {
                    invalidate();
                    return;
                }
            }
            m_components.push_back(std::move(comp));
            const GlyfCompositeComp &lastComp = m_components.back();
            const GlyfDescript *const desc = parentTable->description(lastComp.glyphIndex());
            if (nullptr != desc) {
                firstIndex += desc->pointCount();
                firstContour += desc->contourCount();
            }
            if ((lastComp.flags() & GlyfCompositeComp::MORE_COMPONENTS) == 0) {
                break;
            }
        }

        // Are there hinting instructions to read?
        if ((m_components.back().flags() & GlyfCompositeComp::WE_HAVE_INSTRUCTIONS) != 0) {
            uint16_t instructionLength;
            if (!di.readU16(instructionLength) ||
                !readInstructions(di, instructionLength)) {
                invalidate();
                return;
            }
        }
    }

    const GlyfDescript *GlyfCompositeDescript::referencedGlyph(const GlyfCompositeComp &c) const noexcept {
        return parentTable()->description(c.glyphIndex());
    }

}  // namespace jau::font::typecast2::ot::table
