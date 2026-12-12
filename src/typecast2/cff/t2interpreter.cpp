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

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include "jau/font/typecast2/cff/charstring.hpp"

#include <jau/font/typecast2/cff/t2interpreter.hpp>

namespace jau::font::typecast2::cff {

    const std::vector<ot::Point>* T2Interpreter::execute(CharstringType2 &cs,
                                                         const Index &localSubrIndex,
                                                         const Index &globalSubrIndex) noexcept {
        if (!localSubrIndex.isValid() || !globalSubrIndex.isValid()) {
            return nullptr;
        }
        m_localSubrIndex = &localSubrIndex;
        m_globalSubrIndex = &globalSubrIndex;
        m_localSubrs = CharstringType2(nullptr,
                             int32_t{ 0 },
                             "Local subrs",
                             localSubrIndex.data(),
                             int32_t(localSubrIndex.offset(0)) - 1,
                             int32_t(localSubrIndex.dataLength()));
        m_globalSubrs = CharstringType2(nullptr,
                              int32_t{ 0 },
                              "Global subrs",
                              globalSubrIndex.data(),
                              int32_t(globalSubrIndex.offset(0)) - 1,
                              int32_t(globalSubrIndex.dataLength()));
        m_cs = &cs;

        m_hstems.clear();
        m_vstems.clear();

        m_points.clear();
        m_ip = m_cs->firstIndex();
        while (m_cs->moreBytes(m_ip)) {
            while (m_cs->isOperandAtIndex(m_ip)) {
                pushArg(m_cs->operandAtIndex(m_ip));
                m_ip = m_cs->nextOperandIndex(m_ip);
            }
            int32_t operatorValue = m_cs->byteAtIndex(m_ip++);
            if (12 == operatorValue) {
                operatorValue = m_cs->byteAtIndex(m_ip++);

                // Two-byte operators
                switch (operatorValue) {
                    case T2Mnemonic::AND:
                        and_();
                        break;
                    case T2Mnemonic::OR:
                        or_();
                        break;
                    case T2Mnemonic::NOT:
                        not_();
                        break;
                    case T2Mnemonic::ABS:
                        abs();
                        break;
                    case T2Mnemonic::ADD:
                        add();
                        break;
                    case T2Mnemonic::SUB:
                        sub();
                        break;
                    case T2Mnemonic::DIV:
                        div();
                        break;
                    case T2Mnemonic::NEG:
                        neg();
                        break;
                    case T2Mnemonic::EQ:
                        eq();
                        break;
                    case T2Mnemonic::DROP:
                        drop();
                        break;
                    case T2Mnemonic::PUT:
                        put();
                        break;
                    case T2Mnemonic::GET:
                        get();
                        break;
                    case T2Mnemonic::IFELSE:
                        ifelse();
                        break;
                    case T2Mnemonic::RANDOM:
                        random();
                        break;
                    case T2Mnemonic::MUL:
                        mul();
                        break;
                    case T2Mnemonic::SQRT:
                        sqrt();
                        break;
                    case T2Mnemonic::DUP:
                        dup();
                        break;
                    case T2Mnemonic::EXCH:
                        exch();
                        break;
                    case T2Mnemonic::INDEX:
                        index();
                        break;
                    case T2Mnemonic::ROLL:
                        roll();
                        break;
                    case T2Mnemonic::HFLEX:
                        hflex();
                        break;
                    case T2Mnemonic::FLEX:
                        flex();
                        break;
                    case T2Mnemonic::HFLEX1:
                        hflex1();
                        break;
                    case T2Mnemonic::FLEX1:
                        flex1();
                        break;
                    default:
                        // throw new Exception();
                        return nullptr;
                }
            } else {
                // One-byte operators
                switch (operatorValue) {
                    case T2Mnemonic::HSTEM:
                        hstem();
                        break;
                    case T2Mnemonic::VSTEM:
                        vstem();
                        break;
                    case T2Mnemonic::VMOVETO:
                        vmoveto();
                        break;
                    case T2Mnemonic::RLINETO:
                        rlineto();
                        break;
                    case T2Mnemonic::HLINETO:
                        hlineto();
                        break;
                    case T2Mnemonic::VLINETO:
                        vlineto();
                        break;
                    case T2Mnemonic::RRCURVETO:
                        rrcurveto();
                        break;
                    case T2Mnemonic::CALLSUBR:
                        callsubr();
                        break;
                    case T2Mnemonic::RETURN:
                        return_();
                        break;
                    case T2Mnemonic::ENDCHAR:
                        endchar();
                        break;
                    case T2Mnemonic::HSTEMHM:
                        hstemhm();
                        break;
                    case T2Mnemonic::HINTMASK:
                        hintmask();
                        break;
                    case T2Mnemonic::CNTRMASK:
                        cntrmask();
                        break;
                    case T2Mnemonic::RMOVETO:
                        rmoveto();
                        break;
                    case T2Mnemonic::HMOVETO:
                        hmoveto();
                        break;
                    case T2Mnemonic::VSTEMHM:
                        vstemhm();
                        break;
                    case T2Mnemonic::RCURVELINE:
                        rcurveline();
                        break;
                    case T2Mnemonic::RLINECURVE:
                        rlinecurve();
                        break;
                    case T2Mnemonic::VVCURVETO:
                        vvcurveto();
                        break;
                    case T2Mnemonic::HHCURVETO:
                        hhcurveto();
                        break;
                    case T2Mnemonic::CALLGSUBR:
                        callgsubr();
                        break;
                    case T2Mnemonic::VHCURVETO:
                        vhcurveto();
                        break;
                    case T2Mnemonic::HVCURVETO:
                        hvcurveto();
                        break;
                    default:
                        // throw new Exception();
                        return nullptr;
                }
            }
        }
        return &m_points;
    }

    void T2Interpreter::rlineto() noexcept {
        const int32_t count = argCount() / 2;
        std::vector<int32_t> dx;
        std::vector<int32_t> dy;
        if (!jau::resize_noexcept(size_t(count), dx) || !jau::resize_noexcept(size_t(count), dy)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            dy[count - i - 1] = intValue(popArg());
            dx[count - i - 1] = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            lineTo(last.x() + dx[size_t(i)], last.y() + dy[size_t(i)]);
        }
        clearArg();
    }

    void T2Interpreter::hlineto() noexcept {
        const int32_t count = argCount();
        std::vector<int32_t> nums;
        if (!resize_noexcept(size_t(count), nums)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            nums[count - i - 1] = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            if (i % 2 == 0) {
                lineTo(last.x() + nums[size_t(i)], last.y());
            } else {
                lineTo(last.x(), last.y() + nums[size_t(i)]);
            }
        }
        clearArg();
    }

    void T2Interpreter::vlineto() noexcept {
        const int32_t count = argCount();
        std::vector<int32_t> nums;
        if (!resize_noexcept(size_t(count), nums)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            nums[count - i - 1] = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            if (i % 2 == 0) {
                lineTo(last.x(), last.y() + nums[size_t(i)]);
            } else {
                lineTo(last.x() + nums[size_t(i)], last.y());
            }
        }
        clearArg();
    }

    void T2Interpreter::rrcurveto() noexcept {
        const int32_t count = argCount() / 6;
        std::vector<int32_t> dxa;
        std::vector<int32_t> dya;
        std::vector<int32_t> dxb;
        std::vector<int32_t> dyb;
        std::vector<int32_t> dxc;
        std::vector<int32_t> dyc;
        if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dya) ||
            !resize_noexcept(size_t(count), dxb) || !resize_noexcept(size_t(count), dyb) ||
            !resize_noexcept(size_t(count), dxc) || !resize_noexcept(size_t(count), dyc)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            dyc[count - i - 1] = intValue(popArg());
            dxc[count - i - 1] = intValue(popArg());
            dyb[count - i - 1] = intValue(popArg());
            dxb[count - i - 1] = intValue(popArg());
            dya[count - i - 1] = intValue(popArg());
            dxa[count - i - 1] = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            const int32_t xa = last.x() + dxa[size_t(i)];
            const int32_t ya = last.y() + dya[size_t(i)];
            const int32_t xb = xa + dxb[size_t(i)];
            const int32_t yb = ya + dyb[size_t(i)];
            const int32_t xc = xb + dxc[size_t(i)];
            const int32_t yc = yb + dyc[size_t(i)];
            curveTo(xa, ya, xb, yb, xc, yc);
        }
        clearArg();
    }


    void T2Interpreter::hhcurveto() noexcept {
        const int32_t count = argCount() / 4;
        int32_t dy1 = 0;
        std::vector<int32_t> dxa;
        std::vector<int32_t> dxb;
        std::vector<int32_t> dyb;
        std::vector<int32_t> dxc;
        if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dxb) ||
            !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dxc)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            dxc[count - i - 1] = intValue(popArg());
            dyb[count - i - 1] = intValue(popArg());
            dxb[count - i - 1] = intValue(popArg());
            dxa[count - i - 1] = intValue(popArg());
        }
        if (argCount() == 1) {
            dy1 = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            const int32_t xa = last.x() + dxa[size_t(i)];
            const int32_t ya = last.y() + (i == 0 ? dy1 : 0);
            const int32_t xb = xa + dxb[size_t(i)];
            const int32_t yb = ya + dyb[size_t(i)];
            const int32_t xc = xb + dxc[size_t(i)];
            curveTo(xa, ya, xb, yb, xc, yb);
        }
        clearArg();
    }

    void T2Interpreter::hvcurveto() noexcept {
        if (argCount() % 8 <= 1) {
            const int32_t count = argCount() / 8;
            std::vector<int32_t> dxa;
            std::vector<int32_t> dxb;
            std::vector<int32_t> dyb;
            std::vector<int32_t> dyc;
            std::vector<int32_t> dyd;
            std::vector<int32_t> dxe;
            std::vector<int32_t> dye;
            std::vector<int32_t> dxf;
            int32_t dyf = 0;
            if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dxb) ||
                !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dyc) ||
                !resize_noexcept(size_t(count), dyd) || !resize_noexcept(size_t(count), dxe) ||
                !resize_noexcept(size_t(count), dye) || !resize_noexcept(size_t(count), dxf)) {
                clearArg();
                return;
            }
            if (argCount() % 8 == 1) {
                dyf = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                dxf[count - i - 1] = intValue(popArg());
                dye[count - i - 1] = intValue(popArg());
                dxe[count - i - 1] = intValue(popArg());
                dyd[count - i - 1] = intValue(popArg());
                dyc[count - i - 1] = intValue(popArg());
                dyb[count - i - 1] = intValue(popArg());
                dxb[count - i - 1] = intValue(popArg());
                dxa[count - i - 1] = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                const ot::Point last = lastPoint();
                const int32_t xa = last.x() + dxa[size_t(i)];
                const int32_t ya = last.y();
                const int32_t xb = xa + dxb[size_t(i)];
                const int32_t yb = ya + dyb[size_t(i)];
                const int32_t yc = yb + dyc[size_t(i)];
                const int32_t yd = yc + dyd[size_t(i)];
                const int32_t xe = xb + dxe[size_t(i)];
                const int32_t ye = yd + dye[size_t(i)];
                const int32_t xf = xe + dxf[size_t(i)];
                const int32_t yf = ye + (i == count - 1 ? dyf : 0);
                curveTo(xa, ya, xb, yb, xb, yc);
                curveTo(xb, yd, xe, ye, xf, yf);
            }
        } else {
            const int32_t count = argCount() / 8;
            std::vector<int32_t> dya;
            std::vector<int32_t> dxb;
            std::vector<int32_t> dyb;
            std::vector<int32_t> dxc;
            std::vector<int32_t> dxd;
            std::vector<int32_t> dxe;
            std::vector<int32_t> dye;
            std::vector<int32_t> dyf;
            int32_t dxf = 0;
            if (!resize_noexcept(size_t(count), dya) || !resize_noexcept(size_t(count), dxb) ||
                !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dxc) ||
                !resize_noexcept(size_t(count), dxd) || !resize_noexcept(size_t(count), dxe) ||
                !resize_noexcept(size_t(count), dye) || !resize_noexcept(size_t(count), dyf)) {
                clearArg();
                return;
            }
            if (argCount() % 4 == 1) {
                dxf = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                dyf[count - i - 1] = intValue(popArg());
                dye[count - i - 1] = intValue(popArg());
                dxe[count - i - 1] = intValue(popArg());
                dxd[count - i - 1] = intValue(popArg());
                dxc[count - i - 1] = intValue(popArg());
                dyb[count - i - 1] = intValue(popArg());
                dxb[count - i - 1] = intValue(popArg());
                dya[count - i - 1] = intValue(popArg());
            }
            const int32_t dy3 = intValue(popArg());
            const int32_t dy2 = intValue(popArg());
            const int32_t dx2 = intValue(popArg());
            const int32_t dx1 = intValue(popArg());

            const ot::Point last = lastPoint();
            const int32_t x1 = last.x() + dx1;
            const int32_t y1 = last.y();
            const int32_t x2 = x1 + dx2;
            const int32_t y2 = y1 + dy2;
            const int32_t x3 = x2 + (count == 0 ? dxf : 0);
            const int32_t y3 = y2 + dy3;
            curveTo(x1, y1, x2, y2, x3, y3);

            for (int32_t i = 0; i < count; ++i) {
                const ot::Point lp = lastPoint();
                const int32_t xa = lp.x();
                const int32_t ya = lp.y() + dya[size_t(i)];
                const int32_t xb = xa + dxb[size_t(i)];
                const int32_t yb = ya + dyb[size_t(i)];
                const int32_t xc = xb + dxc[size_t(i)];
                const int32_t xd = xc + dxd[size_t(i)];
                const int32_t xe = xd + dxe[size_t(i)];
                const int32_t ye = yb + dye[size_t(i)];
                const int32_t xf = xe + (i == count - 1 ? dxf : 0);
                const int32_t yf = ye + dyf[size_t(i)];
                curveTo(xa, ya, xb, yb, xc, yb);
                curveTo(xd, yb, xe, ye, xf, yf);
            }
        }
        clearArg();
    }

    void T2Interpreter::rcurveline() noexcept {
        int32_t count = (argCount() - 2) / 6;
        if (count < 0) {
            // FIXME: Java original throws NegativeArraySizeException
            count = 0;
        }
        std::vector<int32_t> dxa;
        std::vector<int32_t> dya;
        std::vector<int32_t> dxb;
        std::vector<int32_t> dyb;
        std::vector<int32_t> dxc;
        std::vector<int32_t> dyc;
        if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dya) ||
            !resize_noexcept(size_t(count), dxb) || !resize_noexcept(size_t(count), dyb) ||
            !resize_noexcept(size_t(count), dxc) || !resize_noexcept(size_t(count), dyc)) {
            clearArg();
            return;
        }
        const int32_t dyd = intValue(popArg());
        const int32_t dxd = intValue(popArg());
        for (int32_t i = 0; i < count; ++i) {
            dyc[count - i - 1] = intValue(popArg());
            dxc[count - i - 1] = intValue(popArg());
            dyb[count - i - 1] = intValue(popArg());
            dxb[count - i - 1] = intValue(popArg());
            dya[count - i - 1] = intValue(popArg());
            dxa[count - i - 1] = intValue(popArg());
        }
        int32_t xc = 0;
        int32_t yc = 0;
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            const int32_t xa = last.x() + dxa[size_t(i)];
            const int32_t ya = last.y() + dya[size_t(i)];
            const int32_t xb = xa + dxb[size_t(i)];
            const int32_t yb = ya + dyb[size_t(i)];
            xc = xb + dxc[size_t(i)];
            yc = yb + dyc[size_t(i)];
            curveTo(xa, ya, xb, yb, xc, yc);
        }
        lineTo(xc + dxd, yc + dyd);
        clearArg();
    }

    void T2Interpreter::rlinecurve() noexcept {
        int32_t count = (argCount() - 6) / 2;
        if (count < 0) {
            // FIXME: Java original throws NegativeArraySizeException
            count = 0;
        }
        std::vector<int32_t> dxa;
        std::vector<int32_t> dya;
        if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dya)) {
            clearArg();
            return;
        }
        const int32_t dyd = intValue(popArg());
        const int32_t dxd = intValue(popArg());
        const int32_t dyc = intValue(popArg());
        const int32_t dxc = intValue(popArg());
        const int32_t dyb = intValue(popArg());
        const int32_t dxb = intValue(popArg());
        for (int32_t i = 0; i < count; ++i) {
            dya[count - i - 1] = intValue(popArg());
            dxa[count - i - 1] = intValue(popArg());
        }
        int32_t xa = 0;
        int32_t ya = 0;
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            xa = last.x() + dxa[size_t(i)];
            ya = last.y() + dya[size_t(i)];
            lineTo(xa, ya);
        }
        const int32_t xb = xa + dxb;
        const int32_t yb = ya + dyb;
        const int32_t xc = xb + dxc;
        const int32_t yc = yb + dyc;
        const int32_t xd = xc + dxd;
        const int32_t yd = yc + dyd;
        curveTo(xb, yb, xc, yc, xd, yd);
        clearArg();
    }

    void T2Interpreter::vhcurveto() noexcept {
        if (argCount() % 8 <= 1) {
            const int32_t count = argCount() / 8;
            std::vector<int32_t> dya;
            std::vector<int32_t> dxb;
            std::vector<int32_t> dyb;
            std::vector<int32_t> dxc;
            std::vector<int32_t> dxd;
            std::vector<int32_t> dxe;
            std::vector<int32_t> dye;
            std::vector<int32_t> dyf;
            int32_t dxf = 0;
            if (!resize_noexcept(size_t(count), dya) || !resize_noexcept(size_t(count), dxb) ||
                !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dxc) ||
                !resize_noexcept(size_t(count), dxd) || !resize_noexcept(size_t(count), dxe) ||
                !resize_noexcept(size_t(count), dye) || !resize_noexcept(size_t(count), dyf)) {
                clearArg();
                return;
            }
            if (argCount() % 8 == 1) {
                dxf = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                dyf[count - i - 1] = intValue(popArg());
                dye[count - i - 1] = intValue(popArg());
                dxe[count - i - 1] = intValue(popArg());
                dxd[count - i - 1] = intValue(popArg());
                dxc[count - i - 1] = intValue(popArg());
                dyb[count - i - 1] = intValue(popArg());
                dxb[count - i - 1] = intValue(popArg());
                dya[count - i - 1] = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                const ot::Point last = lastPoint();
                const int32_t xa = last.x();
                const int32_t ya = last.y() + dya[size_t(i)];
                const int32_t xb = xa + dxb[size_t(i)];
                const int32_t yb = ya + dyb[size_t(i)];
                const int32_t xc = xb + dxc[size_t(i)];
                const int32_t xd = xc + dxd[size_t(i)];
                const int32_t xe = xd + dxe[size_t(i)];
                const int32_t ye = yb + dye[size_t(i)];
                const int32_t xf = xe + (i == count - 1 ? dxf : 0);
                const int32_t yf = ye + dyf[size_t(i)];
                curveTo(xa, ya, xb, yb, xc, yb);
                curveTo(xd, yb, xe, ye, xf, yf);
            }
        } else {
            const int32_t count = argCount() / 8;
            std::vector<int32_t> dxa;
            std::vector<int32_t> dxb;
            std::vector<int32_t> dyb;
            std::vector<int32_t> dyc;
            std::vector<int32_t> dyd;
            std::vector<int32_t> dxe;
            std::vector<int32_t> dye;
            std::vector<int32_t> dxf;
            int32_t dyf = 0;
            if (!resize_noexcept(size_t(count), dxa) || !resize_noexcept(size_t(count), dxb) ||
                !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dyc) ||
                !resize_noexcept(size_t(count), dyd) || !resize_noexcept(size_t(count), dxe) ||
                !resize_noexcept(size_t(count), dye) || !resize_noexcept(size_t(count), dxf)) {
                clearArg();
                return;
            }
            if (argCount() % 4 == 1) {
                dyf = intValue(popArg());
            }
            for (int32_t i = 0; i < count; ++i) {
                dxf[count - i - 1] = intValue(popArg());
                dye[count - i - 1] = intValue(popArg());
                dxe[count - i - 1] = intValue(popArg());
                dyd[count - i - 1] = intValue(popArg());
                dyc[count - i - 1] = intValue(popArg());
                dyb[count - i - 1] = intValue(popArg());
                dxb[count - i - 1] = intValue(popArg());
                dxa[count - i - 1] = intValue(popArg());
            }
            const int32_t dx3 = intValue(popArg());
            const int32_t dy2 = intValue(popArg());
            const int32_t dx2 = intValue(popArg());
            const int32_t dy1 = intValue(popArg());

            const ot::Point last = lastPoint();
            const int32_t x1 = last.x();
            const int32_t y1 = last.y() + dy1;
            const int32_t x2 = x1 + dx2;
            const int32_t y2 = y1 + dy2;
            const int32_t x3 = x2 + dx3;
            const int32_t y3 = y2 + (count == 0 ? dyf : 0);
            curveTo(x1, y1, x2, y2, x3, y3);

            for (int32_t i = 0; i < count; ++i) {
                const ot::Point lp = lastPoint();
                const int32_t xa = lp.x() + dxa[size_t(i)];
                const int32_t ya = lp.y();
                const int32_t xb = xa + dxb[size_t(i)];
                const int32_t yb = ya + dyb[size_t(i)];
                const int32_t yc = yb + dyc[size_t(i)];
                const int32_t yd = yc + dyd[size_t(i)];
                const int32_t xe = xb + dxe[size_t(i)];
                const int32_t ye = yd + dye[size_t(i)];
                const int32_t xf = xe + dxf[size_t(i)];
                const int32_t yf = ye + (i == count - 1 ? dyf : 0);
                curveTo(xa, ya, xb, yb, xb, yc);
                curveTo(xb, yd, xe, ye, xf, yf);
            }
        }
        clearArg();
    }

    void T2Interpreter::vvcurveto() noexcept {
        const int32_t count = argCount() / 4;
        int32_t dx1 = 0;
        std::vector<int32_t> dya;
        std::vector<int32_t> dxb;
        std::vector<int32_t> dyb;
        std::vector<int32_t> dyc;
        if (!resize_noexcept(size_t(count), dya) || !resize_noexcept(size_t(count), dxb) ||
            !resize_noexcept(size_t(count), dyb) || !resize_noexcept(size_t(count), dyc)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < count; ++i) {
            dyc[count - i - 1] = intValue(popArg());
            dyb[count - i - 1] = intValue(popArg());
            dxb[count - i - 1] = intValue(popArg());
            dya[count - i - 1] = intValue(popArg());
        }
        if (argCount() == 1) {
            dx1 = intValue(popArg());
        }
        for (int32_t i = 0; i < count; ++i) {
            const ot::Point last = lastPoint();
            const int32_t xa = last.x() + (i == 0 ? dx1 : 0);
            const int32_t ya = last.y() + dya[size_t(i)];
            const int32_t xb = xa + dxb[size_t(i)];
            const int32_t yb = ya + dyb[size_t(i)];
            const int32_t yc = yb + dyc[size_t(i)];
            curveTo(xa, ya, xb, yb, xb, yc);
        }

        clearArg();
    }

    void T2Interpreter::index() noexcept {
        const int32_t i = intValue(popArg());
        if (i < 0) {
            // FIXME: Java original throws NegativeArraySizeException
            return;
        }
        std::vector<Operand> nums;
        if (!resize_noexcept(size_t(i), nums)) {
            clearArg();
            return;
        }
        for (int32_t j = 0; j < i; ++j) {
            nums[size_t(j)] = popArg();
        }
        for (int32_t j = i - 1; j >= 0; --j) {
            pushArg(nums[size_t(j)]);
        }
        // FIXME: The Java original accesses `nums[i]` here, which is always
        // out of bounds and throws ArrayIndexOutOfBoundsException.
        // We skip the out-of-bounds access.
        if (size_t(i) < nums.size()) {
            pushArg(nums[size_t(i)]);
        } // else FIXME
    }

    void T2Interpreter::roll() noexcept {
        const int32_t j = intValue(popArg());
        const int32_t n = intValue(popArg());
        if (n <= 0) {
            // FIXME: Java original throws ArithmeticException for n == 0
            // and NegativeArraySizeException for n < 0
            return;
        }
        std::vector<Operand> nums;
        if (!resize_noexcept(size_t(n), nums)) {
            clearArg();
            return;
        }
        for (int32_t i = 0; i < n; ++i) {
            nums[size_t(i)] = popArg();
        }
        for (int32_t i = n - 1; i >= 0; --i) {
            const int32_t idx = (n + i + j) % n;
            if (idx >= 0 && idx < n) {
                pushArg(nums[size_t(idx)]);
            }
        }
    }

    void T2Interpreter::callsubr() noexcept {
        int32_t bias;
        const uint32_t subrsCount = m_localSubrIndex->count();
        if (subrsCount < 1240) {
            bias = 107;
        } else if (subrsCount < 33900) {
            bias = 1131;
        } else {
            bias = 32768;
        }
        const int32_t i = intValue(popArg());
        const int32_t subrIndex = i + bias;
        if (subrIndex < 0) {
            // FIXME: Java original throws IndexOutOfBoundsException
            return;
        }
        const uint32_t subrOffset = m_localSubrIndex->offset(uint16_t(subrIndex));
        if (misc::npos == subrOffset) {
            // FIXME: Java original throws IndexOutOfBoundsException
            return;
        }
        pushSubr(SubrPair{ .cs=m_cs, .ip=m_ip });
        if (m_localSubrs) {
            // FIXME: no value
            return;
        }
        m_cs = &m_localSubrs;
        m_ip = int32_t(subrOffset) - 1;
    }

    void T2Interpreter::callgsubr() noexcept {
        int32_t bias;
        const uint32_t subrsCount = m_globalSubrIndex->count();
        if (subrsCount < 1240) {
            bias = 107;
        } else if (subrsCount < 33900) {
            bias = 1131;
        } else {
            bias = 32768;
        }
        const int32_t i = intValue(popArg());
        const int32_t subrIndex = i + bias;
        if (subrIndex < 0) {
            // FIXME: Java original throws IndexOutOfBoundsException
            return;
        }
        const uint32_t subrOffset = m_globalSubrIndex->offset(uint16_t(subrIndex));
        if (misc::npos == subrOffset) {
            // FIXME: Java original throws IndexOutOfBoundsException
            return;
        }
        pushSubr(SubrPair{ .cs=m_cs, .ip=m_ip });
        if (m_globalSubrs) {
            // FIXME: no value
            return;
        }
        m_cs = &m_globalSubrs;
        m_ip = int32_t(subrOffset) - 1;
    }

}  // namespace jau::font::typecast2::cff
