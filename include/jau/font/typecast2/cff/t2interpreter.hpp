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

#ifndef JAU_FONT_TYPECAST_CFF_T2INTERPRETER_HPP_
#define JAU_FONT_TYPECAST_CFF_T2INTERPRETER_HPP_

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <variant>
#include <vector>

#include <jau/font/typecast2/cff/charstring.hpp>
#include <jau/font/typecast2/cff/index.hpp>
#include <jau/font/typecast2/cff/t2mnemonic.hpp>
#include <jau/font/typecast2/misc/typetools.hpp>
#include <jau/font/typecast2/ot/point.hpp>

namespace jau::font::typecast2::cff {

    /**
     * Type 2 Charstring Interpreter.
     *
     * Operator descriptions are quoted from Adobe's Type 2 Charstring Format
     * document -- 5117.Type2.pdf.
     *
     * Note: The Java original obtains the local and global subrs INDEX from
     * `cs.getFont().getLocalSubrIndex()` and `cs.getFont().getTable().getGlobalSubrIndex()`.
     * Since CffFont and the CFF table are not converted yet, both INDEX are
     * passed as arguments to execute().
     * @see https://adobe-type-tools.github.io/font-tech-notes/pdfs/5177.Type2.pdf
     * @see CharstringType2
     * @see T2Mnemonic
     */
    class T2Interpreter final {
      private:
        static constexpr bool DEBUG_PRINT = false;

        /**
         * Subroutine call pair, storing the charstring and instruction pointer
         * to resume after the corresponding `return`.
         */
        struct SubrPair final {
            CharstringType2 *cs = nullptr;
            int32_t ip = 0;
        };

        static constexpr int32_t ARGUMENT_STACK_LIMIT = 48;
        static constexpr int32_t SUBR_STACK_LIMIT = 10;
        static constexpr int32_t TRANSIENT_ARRAY_ELEMENT_COUNT = 32;

        /// Type 2 argument stack element, c.f. CharstringType2::operandAtIndex()
        using Operand = std::variant<int32_t, float>;

        std::array<Operand, ARGUMENT_STACK_LIMIT> m_argStack;
        int32_t m_argStackIndex = 0;
        std::array<SubrPair, SUBR_STACK_LIMIT> m_subrStack;
        int32_t m_subrStackIndex = 0;
        std::array<Operand, TRANSIENT_ARRAY_ELEMENT_COUNT> m_transientArray;

        int32_t m_stemCount = 0;
        std::vector<int32_t> m_hstems;
        std::vector<int32_t> m_vstems;

        std::vector<ot::Point> m_points;
        const Index *m_localSubrIndex = nullptr;
        const Index *m_globalSubrIndex = nullptr;
        CharstringType2 m_localSubrs;
        CharstringType2 m_globalSubrs;
        CharstringType2 *m_cs = nullptr;
        int32_t m_ip = 0;

      public:
        T2Interpreter() noexcept = default;
        T2Interpreter(const T2Interpreter &) = default;
        T2Interpreter &operator=(const T2Interpreter &) = default;
        T2Interpreter(T2Interpreter &&) noexcept = default;
        T2Interpreter &operator=(T2Interpreter &&) noexcept = default;

        /// Returns the horizontal stem hints
        const std::vector<int32_t> &hstems() const noexcept { return m_hstems; }

        /// Returns the vertical stem hints
        const std::vector<int32_t> &vstems() const noexcept { return m_vstems; }

        /**
         * Interprets the given Type 2 charstring and returns its decoded points.
         *
         * The local and global subrs INDEX must belong to the font of the charstring.
         *
         * @param cs the Type 2 charstring to interpret
         * @param localSubrIndex the local subrs INDEX, not owned, must outlive this instance
         * @param globalSubrIndex the global subrs INDEX, not owned, must outlive this instance
         * @return pointer to decoded points (internal field), or nullptr on an invalid or unsupported operator
         */
        const std::vector<ot::Point>* execute(CharstringType2 &cs,
                                              const Index &localSubrIndex,
                                              const Index &globalSubrIndex) noexcept;

      private:
        /**
         * Moves the current point to a position at the relative coordinates
         * (dx1, dy1).
         */
        void rmoveto() noexcept {
            const int32_t dy1 = intValue(popArg());
            const int32_t dx1 = intValue(popArg());
            clearArg();
            const ot::Point last = lastPoint();
            moveTo(last.x() + dx1, last.y() + dy1);
        }

        /**
         * Moves the current point dx1 units in the horizontal direction.
         */
        void hmoveto() noexcept {
            const int32_t dx1 = intValue(popArg());
            clearArg();
            const ot::Point last = lastPoint();
            moveTo(last.x() + dx1, last.y());
        }

        /**
         * Moves the current point dy1 units in the vertical direction.
         */
        void vmoveto() noexcept {
            const int32_t dy1 = intValue(popArg());
            clearArg();
            const ot::Point last = lastPoint();
            moveTo(last.x(), last.y() + dy1);
        }

        /**
         * Appends a line from the current point to a position at the
         * relative coordinates dxa, dya. Additional rlineto operations are
         * performed for all subsequent argument pairs. The number of
         * lines is determined from the number of arguments on the stack.
         */
        void rlineto() noexcept;

        /**
         * Appends a horizontal line of length dx1 to the current point.
         * With an odd number of arguments, subsequent argument pairs
         * are interpreted as alternating values of dy and dx, for which
         * additional lineto operators draw alternating vertical and
         * horizontal lines. With an even number of arguments, the
         * arguments are interpreted as alternating horizontal and
         * vertical lines. The number of lines is determined from the
         * number of arguments on the stack.
         */
        void hlineto() noexcept;

        /**
         * Appends a vertical line of length dy1 to the current point. With
         * an odd number of arguments, subsequent argument pairs are
         * interpreted as alternating values of dx and dy, for which
         * additional lineto operators draw alternating horizontal and
         * vertical lines. With an even number of arguments, the
         * arguments are interpreted as alternating vertical and
         * horizontal lines. The number of lines is determined from the
         * number of arguments on the stack.
         */
        void vlineto() noexcept;

        /**
         * Appends a Bezier curve, defined by dxa...dyc, to the current
         * point. For each subsequent set of six arguments, an additional
         * curve is appended to the current point. The number of curve
         * segments is determined from the number of arguments on the
         * number stack and is limited only by the size of the number
         * stack.
         */
        void rrcurveto() noexcept;

        /**
         * Appends one or more Bezier curves, as described by the
         * dxa...dxc set of arguments, to the current point. For each curve,
         * if there are 4 arguments, the curve starts and ends horizontal.
         * The first curve need not start horizontal (the odd argument
         * case). Note the argument order for the odd argument case.
         */
        void hhcurveto() noexcept;

        /**
         * Appends one or more Bezier curves to the current point. The
         * tangent for the first Bezier must be horizontal, and the second
         * must be vertical (except as noted below).
         * If there is a multiple of four arguments, the curve starts
         * horizontal and ends vertical. Note that the curves alternate
         * between start horizontal, end vertical, and start vertical, and
         * end horizontal. The last curve (the odd argument case) need not
         * end horizontal/vertical.
         */
        void hvcurveto() noexcept;

        /**
         * Is equivalent to one rrcurveto for each set of six arguments
         * dxa...dyc, followed by exactly one rlineto using the dxd, dyd
         * arguments. The number of curves is determined from the count
         * on the argument stack.
         */
        void rcurveline() noexcept;

        /**
         * Is equivalent to one rlineto for each pair of arguments beyond
         * the six arguments dxb...dyd needed for the one rrcurveto
         * command. The number of lines is determined from the count of
         * items on the argument stack.
         */
        void rlinecurve() noexcept;

        /**
         * Appends one or more Bezier curves to the current point, where
         * the first tangent is vertical and the second tangent is horizontal.
         * This command is the complement of hvcurveto; see the
         * description of hvcurveto for more information.
         */
        void vhcurveto() noexcept;

        /**
         * Appends one or more curves to the current point. If the argument
         * count is a multiple of four, the curve starts and ends vertical. If
         * the argument count is odd, the first curve does not begin with a
         * vertical tangent.
         */
        void vvcurveto() noexcept;

        /**
         * Causes two Bézier curves, as described by the arguments (as
         * shown in Figure 2 below), to be rendered as a straight line when
         * the flex depth is less than fd /100 device pixels, and as curved lines
         * when the flex depth is greater than or equal to fd/100 device
         * pixels.
         */
        void flex() noexcept {
            clearArg();
        }

        /**
         * Causes the two curves described by the arguments dx1...dx6 to
         * be rendered as a straight line when the flex depth is less than
         * 0.5 (that is, fd is 50) device pixels, and as curved lines when the
         * flex depth is greater than or equal to 0.5 device pixels.
         */
        void hflex() noexcept {
            clearArg();
        }

        /**
         * Causes the two curves described by the arguments to be
         * rendered as a straight line when the flex depth is less than 0.5
         * device pixels, and as curved lines when the flex depth is greater
         * than or equal to 0.5 device pixels.
         */
        void hflex1() noexcept {
            clearArg();
        }

        /**
         * Causes the two curves described by the arguments to be
         * rendered as a straight line when the flex depth is less than 0.5
         * device pixels, and as curved lines when the flex depth is greater
         * than or equal to 0.5 device pixels.
         */
        void flex1() noexcept {
            clearArg();
        }

        /**
         * Finishes a charstring outline definition, and must be the
         * last operator in a character's outline.
         */
        void endchar() noexcept {
            endContour();
            clearArg();
            while (m_subrStackIndex > 0) {
                const SubrPair sp = popSubr();
                m_cs = sp.cs;
                m_ip = sp.ip;
            }
        }

        /**
         * Specifies one or more horizontal stem hints. This allows multiple pairs
         * of numbers, limited by the stack depth, to be used as arguments to a
         * single hstem operator.
         */
        void hstem() noexcept {
            const int32_t pairCount = argCount() / 2;
            for (int32_t i = 0; i < pairCount; ++i) {
                m_hstems.insert(m_hstems.begin(), intValue(popArg()));
                m_hstems.insert(m_hstems.begin(), intValue(popArg()));
            }
            if (argCount() > 0) {
                // This will be the width value
                popArg();
            }
        }

        /**
         * Specifies one or more vertical stem hints between the x coordinates x
         * and x+dx, where x is relative to the origin of the coordinate axes.
         */
        void vstem() noexcept {
            const int32_t pairCount = argCount() / 2;
            for (int32_t i = 0; i < pairCount; ++i) {
                m_vstems.insert(m_vstems.begin(), intValue(popArg()));
                m_vstems.insert(m_vstems.begin(), intValue(popArg()));
            }
            if (argCount() > 0) {
                // This will be the width value
                popArg();
            }
        }

        /**
         * Has the same meaning as hstem, except that it must be used in place
         * of hstem if the charstring contains one or more hintmask operators.
         */
        void hstemhm() noexcept {
            m_stemCount += argCount() / 2;
            const int32_t pairCount = argCount() / 2;
            for (int32_t i = 0; i < pairCount; ++i) {
                m_hstems.insert(m_hstems.begin(), intValue(popArg()));
                m_hstems.insert(m_hstems.begin(), intValue(popArg()));
            }
            if (argCount() > 0) {
                // This will be the width value
                popArg();
            }
        }

        /**
         * Has the same meaning as vstem, except that it must be used in place
         * of vstem if the charstring contains one or more hintmask operators.
         */
        void vstemhm() noexcept {
            m_stemCount += argCount() / 2;
            const int32_t pairCount = argCount() / 2;
            for (int32_t i = 0; i < pairCount; ++i) {
                m_vstems.insert(m_vstems.begin(), intValue(popArg()));
                m_vstems.insert(m_vstems.begin(), intValue(popArg()));
            }
            if (argCount() > 0) {
                // This will be the width value
                popArg();
            }
        }

        /**
         * Specifies which hints are active and which are not active.
         */
        void hintmask() noexcept {
            m_stemCount += argCount() / 2;
            m_ip += (m_stemCount - 1) / 8 + 1;
            clearArg();
        }

        /**
         * Specifies the counter spaces to be controlled, and their
         * relative priority.
         */
        void cntrmask() noexcept {
            m_stemCount += argCount() / 2;
            m_ip += (m_stemCount - 1) / 8 + 1;
            clearArg();
        }

        /**
         * Returns the absolute value of num.
         */
        void abs() noexcept {
            const double num = doubleValue(popArg());
            pushArg(float(std::fabs(num)));
        }

        /**
         * Returns the sum of the two numbers num1 and num2.
         */
        void add() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(float(num1 + num2));
        }

        /**
         * Returns the result of subtracting num2 from num1.
         */
        void sub() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(float(num1 - num2));
        }

        /**
         * Returns the quotient of num1 divided by num2. The result is
         * undefined if overflow occurs and is zero for underflow.
         */
        void div() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(float(num1 / num2));
        }

        /**
         * Returns the negative of num.
         */
        void neg() noexcept {
            const double num = doubleValue(popArg());
            pushArg(float(-num));
        }

        /**
         * Returns a pseudo random number num2 in the range (0,1], that
         * is, greater than zero and less than or equal to one.
         */
        void random() noexcept {
            static thread_local std::mt19937_64 rng{ std::random_device{}() };
            pushArg(float(1.0 - std::uniform_real_distribution<double>{ 0.0, 1.0 }(rng)));
        }

        /**
         * Returns the product of num1 and num2. If overflow occurs, the
         * result is undefined, and zero is returned for underflow.
         */
        void mul() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(float(num1 * num2));
        }

        /**
         * Returns the square root of num. If num is negative, the result is
         * undefined.
         */
        void sqrt() noexcept {
            const double num = doubleValue(popArg());
            pushArg(float(std::sqrt(num)));
        }

        /**
         * Removes the top element num from the Type 2 argument stack.
         */
        void drop() noexcept {
            popArg();
        }

        /**
         * Exchanges the top two elements on the argument stack.
         */
        void exch() noexcept {
            const Operand num2 = popArg();
            const Operand num1 = popArg();
            pushArg(num2);
            pushArg(num1);
        }

        /**
         * Retrieves the element i from the top of the argument stack and
         * pushes a copy of that element onto that stack. If i is negative,
         * the top element is copied. If i is greater than X, the operation is
         * undefined.
         */
        void index() noexcept;

        /**
         * Performs a circular shift of the elements num(N-1) ... num0 on
         * the argument stack by the amount J. Positive J indicates upward
         * motion of the stack; negative J indicates downward motion.
         * The value N must be a non-negative integer, otherwise the
         * operation is undefined.
         */
        void roll() noexcept;

        /**
         * Duplicates the top element on the argument stack.
         */
        void dup() noexcept {
            const Operand any = popArg();
            pushArg(any);
            pushArg(any);
        }

        /**
         * Stores val into the transient array at the location given by i.
         */
        void put() noexcept {
            const int32_t i = intValue(popArg());
            const Operand val = popArg();
            if (i >= 0 && size_t(i) < size_t(TRANSIENT_ARRAY_ELEMENT_COUNT)) {
                m_transientArray[size_t(i)] = val;
            }
            // Java original throws ArrayIndexOutOfBoundsException
        }

        /**
         * Retrieves the value stored in the transient array at the location
         * given by i and pushes the value onto the argument stack. If get
         * is executed prior to put for i during execution of the current
         * charstring, the value returned is undefined.
         */
        void get() noexcept {
            const int32_t i = intValue(popArg());
            if (i >= 0 && size_t(i) < size_t(TRANSIENT_ARRAY_ELEMENT_COUNT)) {
                pushArg(m_transientArray[size_t(i)]);
            }
            // Java original throws ArrayIndexOutOfBoundsException
        }

        /**
         * Puts a 1 on the stack if num1 and num2 are both non-zero, and
         * puts a 0 on the stack if either argument is zero.
         */
        void and_() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(int32_t((num1 != 0.0) && (num2 != 0.0) ? 1 : 0));
        }

        /**
         * Puts a 1 on the stack if either num1 or num2 are non-zero, and
         * puts a 0 on the stack if both arguments are zero.
         */
        void or_() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(int32_t((num1 != 0.0) || (num2 != 0.0) ? 1 : 0));
        }

        /**
         * Returns a 0 if num1 is non-zero; returns a 1 if num1 is zero.
         */
        void not_() noexcept {
            const double num1 = doubleValue(popArg());
            pushArg(int32_t(num1 != 0.0 ? 0 : 1));
        }

        /**
         * Puts a 1 on the stack if num1 equals num2, otherwise a 0 (zero)
         * is put on the stack.
         */
        void eq() noexcept {
            const double num2 = doubleValue(popArg());
            const double num1 = doubleValue(popArg());
            pushArg(int32_t(num1 == num2 ? 1 : 0));
        }

        /**
         * Leaves the value s1 on the stack if v1 <= v2, or leaves s2 on the
         * stack if v1 > v2. The value of s1 and s2 is usually the biased
         * number of a subroutine.
         */
        void ifelse() noexcept {
            const double v2 = doubleValue(popArg());
            const double v1 = doubleValue(popArg());
            const Operand s2 = popArg();
            const Operand s1 = popArg();
            pushArg(v1 <= v2 ? s1 : s2);
        }

        /**
         * Calls a charstring subroutine with index subr# (actually the subr
         * number plus the subroutine bias number, as described in section
         * 2.3) in the Subrs array. Each element of the Subrs array is a
         * charstring encoded like any other charstring. Arguments
         * pushed on the Type 2 argument stack prior to calling the
         * subroutine, and results pushed on this stack by the subroutine,
         * act according to the manner in which the subroutine is coded.
         * Calling an undefined subr (gsubr) has undefined results.
         */
        void callsubr() noexcept;

        /**
         * Operates in the same manner as callsubr except that it calls a
         * global subroutine.
         */
        void callgsubr() noexcept;

        /**
         * Returns from either a local or global charstring subroutine, and
         * continues execution after the corresponding call(g)subr.
         */
        void return_() noexcept {
            const SubrPair sp = popSubr();
            m_cs = sp.cs;
            m_ip = sp.ip;
        }

        /**
         * The number of arguments on the argument stack
         */
        constexpr int32_t argCount() const noexcept { return m_argStackIndex; }

        /**
         * Pop a value off the argument stack
         */
        Operand popArg() noexcept {
            if (m_argStackIndex <= 0) {
                // Java original throws ArrayIndexOutOfBoundsException on an empty stack
                return Operand{};
            }
            if constexpr (DEBUG_PRINT) {
                jau_fprintf(stderr, "T2I: popArg: %g (%d)\n",
                             doubleValue(m_argStack[m_argStackIndex - 1]), m_argStackIndex - 1);
            }
            return m_argStack[--m_argStackIndex];
        }

        /**
         * Push a value on to the argument stack
         */
        void pushArg(const Operand &n) noexcept {
            if (m_argStackIndex < ARGUMENT_STACK_LIMIT) {
                // Java original throws ArrayIndexOutOfBoundsException on a full stack
                m_argStack[m_argStackIndex++] = n;
            }
            if constexpr (DEBUG_PRINT) {
                jau_fprintf(stderr, "T2I: pushArg: %g (%d)\n", doubleValue(n), m_argStackIndex - 1);
            }
        }

        /**
         * Pop a value off the subroutine stack
         */
        SubrPair popSubr() noexcept {
            if (m_subrStackIndex <= 0) {
                // Java original throws ArrayIndexOutOfBoundsException on an empty stack
                return SubrPair{ .cs=m_cs, .ip=m_ip };
            }
            return m_subrStack[--m_subrStackIndex];
        }

        /**
         * Push a value on to the subroutine stack
         */
        void pushSubr(const SubrPair &sp) noexcept {
            if (m_subrStackIndex < SUBR_STACK_LIMIT) {
                // Java original throws ArrayIndexOutOfBoundsException on a full stack
                m_subrStack[m_subrStackIndex++] = sp;
            }
        }

        /**
         * Clear the argument stack
         */
        constexpr void clearArg() noexcept { m_argStackIndex = 0; }

        /**
         * Returns the argument as integer, c.f. Java `Number.intValue()`
         */
        static constexpr int32_t intValue(const Operand &v) noexcept {
            return std::holds_alternative<int32_t>(v) ? std::get<int32_t>(v) : int32_t(std::get<float>(v));
        }

        /**
         * Returns the argument as double, c.f. Java `Number.doubleValue()`
         */
        static constexpr double doubleValue(const Operand &v) noexcept {
            return std::holds_alternative<int32_t>(v) ? double(std::get<int32_t>(v)) : double(std::get<float>(v));
        }

        ot::Point lastPoint() const noexcept {
            const size_t size = m_points.size();
            return size > 0 ? m_points[size - 1] : ot::Point(0, 0, true, false);
        }

        void moveTo(const int32_t x, const int32_t y) noexcept {
            endContour();
            m_points.emplace_back(x, y, true, false);
        }

        void lineTo(const int32_t x, const int32_t y) noexcept {
            m_points.emplace_back(x, y, true, false);
        }

        void curveTo(const int32_t cx1, const int32_t cy1,
                     const int32_t cx2, const int32_t cy2,
                     const int32_t x, const int32_t y) noexcept {
            m_points.emplace_back(cx1, cy1, false, false);
            m_points.emplace_back(cx2, cy2, false, false);
            m_points.emplace_back(x, y, true, false);
        }

        void endContour() noexcept {
            if (!m_points.empty()) {
                m_points[m_points.size() - 1].setEndOfContour(true);
            }
        }
    };

}  // namespace jau::font::typecast2::cff

#endif  // JAU_FONT_TYPECAST_CFF_T2INTERPRETER_HPP_
