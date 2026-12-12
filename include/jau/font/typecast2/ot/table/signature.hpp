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

#ifndef JAU_FONT_TYPECAST_OT_TABLE_SIGNATURE_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_SIGNATURE_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include <jau/validity.hpp>
#include <jau/io/byte_stream.hpp>

#include <jau/font/typecast2/misc/typetools.hpp>

namespace jau::font::typecast2::ot::table {

    /**
     * Digital Signature Block
     *
     * A single signature block of the 'DSIG' table, containing the length and
     * the content of a PKCS#7 / CMS detached signature blob.
     * @see https://learn.microsoft.com/en-us/typography/opentype/spec/dsig
     */
    class SignatureBlock final : public Validity<SignatureBlock> {
      private:
        uint16_t m_reserved1;  ///< Reserved, set to 0
        uint16_t m_reserved2;  ///< Reserved, set to 0
        uint32_t m_signatureLen;
        std::vector<uint8_t> m_signature;

      public:
        SignatureBlock() noexcept = default;

        SignatureBlock(const SignatureBlock &) = default;
        SignatureBlock &operator=(const SignatureBlock &) = default;
        SignatureBlock(SignatureBlock &&) noexcept = default;
        SignatureBlock &operator=(SignatureBlock &&) noexcept = default;

        /**
         * Creates a signature block from binary encoding.
         *
         * @param in byte-stream, must be in big-endian mode
         */
        SignatureBlock(jau::io::ByteStream &in) noexcept {
            if (in.byteOrder() != jau::lb_endian_t::big) {
                invalidate();
                return;
            }
            if (!in.readU16(m_reserved1) ||
                !in.readU16(m_reserved2) ||
                !in.readU32(m_signatureLen)) {
                invalidate();
                return;
            }
            if (m_signatureLen > 0u) {
                if (!resize_noexcept(m_signatureLen, m_signature)) {
                    invalidate();
                    return;
                }
                if (m_signatureLen != in.read(&m_signature[0], m_signatureLen)) {
                    invalidate();
                    return;
                }
            }
            setValid();
        }

      protected:
        void invalidate_impl() noexcept override {
            m_reserved1 = 0;
            m_reserved2 = 0;
            m_signatureLen = 0;
            m_signature.clear();
        }

      public:
        std::string toString() const noexcept final {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            const size_t len = m_signature.size();
            for (size_t i = 0; i < len; i += 16) {
                const size_t n = len - i >= 16 ? 16 : len - i;
                sb.append(reinterpret_cast<const char *>(m_signature.data() + i), n);
                sb.push_back('\n');
            }
            return sb;
        }
    };

}  // namespace jau::font::typecast2::ot::table

#endif  // JAU_FONT_TYPECAST_OT_TABLE_SIGNATURE_HPP_
