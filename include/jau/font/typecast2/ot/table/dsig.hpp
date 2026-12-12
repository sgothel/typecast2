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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_DSIG_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_DSIG_HPP_

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <jau/font/typecast2/ot/table/table.hpp>
#include <jau/font/typecast2/ot/table/signature.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Digital signature entry of the 'DSIG' table
     *
     * @see Dsig
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/dsig
     */
    class DsigEntry final {
      private:
        bool m_valid = false;
        uint32_t m_format;
        uint32_t m_length;
        uint32_t m_offset;

      public:
        DsigEntry() noexcept = default;

        DsigEntry(const DsigEntry &) noexcept = default;
        DsigEntry &operator=(const DsigEntry &) noexcept = default;
        DsigEntry(DsigEntry &&) noexcept = default;
        DsigEntry &operator=(DsigEntry &&) noexcept = default;

        /**
         * Creates a digital signature entry from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        DsigEntry(jau::io::ByteStream &in) noexcept {
            m_valid = in.readU32(m_format) &&
                      in.readU32(m_length) &&
                      in.readU32(m_offset);
        }

        bool isValid() const noexcept { return m_valid; }

        constexpr uint32_t format() const noexcept { return m_format; }
        constexpr uint32_t length() const noexcept { return m_length; }
        constexpr uint32_t offset() const noexcept { return m_offset; }
    };

    /**
     * Digital Signature table - 'DSIG'
     *
     * The DSIG table contains the digital signature(s) of the font,
     * each referenced by a signature entry and stored as a signature block.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/dsig
     * @see DsigEntry
     * @see SignatureBlock
     */
    class DsigTable final : public Table<DsigTable> {
      private:
        uint32_t m_version;
        uint16_t m_numSigs;
        uint16_t m_flag;
        std::vector<DsigEntry> m_dsigEntries;
        std::vector<SignatureBlock> m_sigBlocks;

      public:
        constexpr DsigTable() noexcept = default;

        DsigTable(DsigTable &&) noexcept = default;
        DsigTable &operator=(DsigTable &&) noexcept = default;

        /**
         * Creates a 'DSIG' table from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        bool read(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return false;
            }
            if (!in.readU32(m_version) ||
                !in.readU16(m_numSigs) ||
                !in.readU16(m_flag)) {
                invalidate();
                return false;
            }
            if (m_numSigs > 0u) {
                const size_t numSigs = m_numSigs;
                if (!reserve_noexcept(numSigs, m_dsigEntries) ||
                    !reserve_noexcept(numSigs, m_sigBlocks)) {
                    invalidate();
                    return false;
                }
                for (size_t i = 0; i < numSigs; ++i) {
                    DsigEntry entry(in);
                    if (!entry.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_dsigEntries.push_back(entry);
                }
                for (size_t i = 0; i < numSigs; ++i) {
                    SignatureBlock block(in);
                    if (!block.isValid()) {
                        invalidate();
                        return false;
                    }
                    m_sigBlocks.push_back(std::move(block));
                }
            }
            return setValid();
        }

      protected:
        void invalidate_impl() noexcept final {
            m_numSigs = 0;
            m_flag = 0;
            m_dsigEntries.clear();
            m_sigBlocks.clear();
        }

      public:
        constexpr uint32_t type() const noexcept final { return DSIG; }

        /// Number of signatures.
        constexpr uint16_t numberOfSignatures() const noexcept { return m_numSigs; }

        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "DSIG\n");
            for (const SignatureBlock &block : m_sigBlocks) {
                jau_append_string(sb, "%s", block.toString());
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_DSIG_HPP_
