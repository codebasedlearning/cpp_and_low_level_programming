// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - A `float` is three fields in 32 bits: a sign, an exponent and the digits of a binary number of the form 1.xxx.
 *   A `double` is the same in 64 bits. The rules are the standard IEEE 754 - the same on every common processor.
 * - Most decimal fractions have no exact binary form: 0.1 is rounded, and so `0.1 + 0.2` is not `0.3`.
 * - The digits run out: a `float` keeps 24 of them, a `double` 53. Beyond that, whole numbers are rounded, too.
 * - Rounding makes the order matter: `(a + b) + c` is not always `a + (b + c)` - and the compiler knows it.
 * - Special values: two zeros, two infinities, and NaN, which is not equal to anything - itself included.
 */

#include <iostream>
#include <iomanip>
#include <bitset>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <compare>
#include <cstdlib>
#include <cbl/printing.hpp>

using std::cout, std::bitset, std::bit_cast, std::uint32_t, std::uint64_t, std::numeric_limits, std::setprecision;


/* ---- Content ---- */

namespace {

    /* --- .`print_fields` ---
     * The three fields of a `float`, taken apart with shifts and masks (see previous snippets): bit 31 is the sign,
     * bits 30 to 23 the exponent, bits 22 to 0 the digits after the leading 1 - the mantissa. The exponent is stored
     * with a bias of 127, so that it needs no sign of its own: 127 means 2^0.
     */
    void print_fields(const char* label, const float f) {
        const uint32_t bits{bit_cast<uint32_t>(f)};
        const uint32_t sign{bits >> 31};
        const uint32_t exponent{(bits >> 23) & 0xffu};
        const uint32_t mantissa{bits & 0x7f'ffffu};
        cout << label << bitset<1>{sign} << ' ' << bitset<8>{exponent} << ' ' << bitset<23>{mantissa}
             << "  2^" << static_cast<int>(exponent) - 127 << " * " << setprecision(9)
             << 1.0 + mantissa / 8'388'608.0 << '\n';         // 2^23 = 8'388'608
    }

    /* --- `take_a_float_apart` ---
     * 1.0 is 1.0 * 2^0: exponent 127, mantissa 0 - the leading 1 is not stored, it is always there. -2.5 is
     * -1.25 * 2^1: the sign bit set, and .25 is binary .01. 0.1 is 1.6 * 2^-4 - but 1.6 in binary is
     * 1.100110011001100..., without end, as 1/3 is 0.333... in decimal. The 23 bits end somewhere, and the last one is
     * rounded up: the `float` 0.1 is 1.60000002 * 2^-4, a little more than 0.1.
     * - !![#floating-point]
     */
    void take_a_float_apart() {
        print_function_header();

        print_fields(" 1|  1.0f = ", 1.0f);
        print_fields(" 2| -2.5f = ", -2.5f);
        print_fields(" 3|  0.1f = ", 0.1f);
    }

    /* --- `add_tenths` ---
     * The `double`s 0.1 and 0.2 are both a little off, and so is their sum - but not by the same little as the `double`
     * 0.3. With 17 digits, `cout` shows it. `19.99 * 100` is the case from `money` (see previous snippets): 1998.99...,
     * and cutting off the fraction loses a cent. Hence `llround` there, and a tolerance here: two results of a
     * computation are compared as "close enough" - relative to their size - not with `==`.
     */
    void add_tenths() {
        print_function_header();

        const double sum{0.1 + 0.2};
        cout << setprecision(17) << " 1| 0.1 + 0.2 = " << sum << ", 0.3 = " << 0.3 << ", equal: " << (sum == 0.3)
             << '\n';
        cout << " 2| 19.99 * 100 = " << 19.99 * 100 << '\n';

        const bool close{std::abs(sum - 0.3) <= 1e-12 * std::abs(0.3)};
        cout << " 3| close enough: " << close << '\n';
    }

    /* --- `run_out_of_digits` ---
     * `numeric_limits<T>::digits` counts the digits of the mantissa, the leading 1 included: 24 and 53. 16'777'217 is
     * 2^24 + 1 and needs 25 - as a `float`, it becomes 16'777'216. Every `int` fits into a `double`; every `long long`
     * does not: 2^53 + 1 is rounded, too.
     * The gap between neighbors grows with the numbers: next to 1.0 it is `epsilon`, about 2.2e-16 - and at 1e16 it is
     * 2. Adding 1 to 1e16 changes nothing.
     */
    void run_out_of_digits() {
        print_function_header();

        cout << " 1| digits: float " << numeric_limits<float>::digits << ", double " << numeric_limits<double>::digits
             << '\n';
        const float f{static_cast<float>(16'777'217)};
        const double d{static_cast<double>(9'007'199'254'740'993LL)};       // 2^53 + 1
        cout << setprecision(17) << " 2| 16'777'217 as float: " << static_cast<long long>(f)
             << ", 2^53 + 1 as double: " << static_cast<long long>(d) << '\n';
        cout << " 3| next after 1.0: " << std::nextafter(1.0, 2.0) << ", epsilon: " << numeric_limits<double>::epsilon()
             << '\n';
        cout << " 4| 1e16 + 1 == 1e16: " << (1e16 + 1.0 == 1e16) << ", next after 1e16: " << std::nextafter(1e16, 2e16)
             << '\n';
    }

    /* --- `change_the_order` ---
     * `big + 1.0` rounds the 1 away, so `(big + 1.0) - big` is 0. The other order subtracts first, and the 1 survives.
     * For real numbers, both are 1; for `double`s, the order of the operations is part of the result. That is why the
     * compiler must not reorder a sum of `double`s - not even to use SIMD instructions, which add four at once in a
     * different order (see previous snippets). `-ffast-math` allows it, and accepts other results.
     */
    void change_the_order() {
        print_function_header();

        const double big{1e16};
        cout << " 1| (big + 1) - big = " << (big + 1.0) - big << ", (big - big) + 1 = " << (big - big) + 1.0 << '\n';
    }

    /* --- `meet_the_special_values` ---
     * - Two zeros: -0.0 has the sign bit set and nothing else. `==` says they are equal - but `1 / -0.0` is minus
     *   infinity.
     * - Infinity: the exponent bits all set, the mantissa 0. A result too large for a `double` becomes infinity, and
     *   stays it.
     * - NaN, "not a number": all exponent bits set and a mantissa that is not 0 - for 0/0, `sqrt(-1)`, or infinity
     *   minus infinity. Every comparison with a NaN is `false`, even `nan == nan`. So `<=>` cannot answer with less,
     *   equal or greater: for `double`s it returns a `std::partial_ordering`, and for a NaN, `unordered` (see previous
     *   snippets). `std::isnan` is the reliable test.
     * Division by zero is defined for floating-point numbers - it gives infinity or NaN. For integers, it is undefined
     * behavior.
     */
    void meet_the_special_values() {
        print_function_header();

        const double zero{0.0};
        const double minus_zero{-0.0};
        cout << std::hex << " 1| bits: 0.0=" << bit_cast<uint64_t>(zero) << ", -0.0=" << bit_cast<uint64_t>(minus_zero)
             << std::dec << ", equal: " << (zero == minus_zero) << '\n';
        cout << " 2| 1 / 0.0 = " << 1.0 / zero << ", 1 / -0.0 = " << 1.0 / minus_zero << ", 1e308 * 10 = " << 1e308 * 10
             << '\n';

        const double nan{numeric_limits<double>::quiet_NaN()};
        cout << std::hex << " 3| nan=" << nan << ", bits: " << bit_cast<uint64_t>(nan) << std::dec
             << ", nan == nan: " << (nan == nan) << ", isnan: " << std::isnan(nan) << '\n';
        const std::partial_ordering order{nan <=> 1.0};
        cout << " 4| nan < 1: " << (nan < 1.0) << ", nan > 1: " << (nan > 1.0) << ", unordered: "
             << (order == std::partial_ordering::unordered) << '\n';
    }

}

/* --- In the machine ---
 * Floating-point numbers have registers and instructions of their own: `xmm0` and `addsd` on x86-64, `d0` and
 * `fadd` on ARM64 (see previous snippets). The rounding is done by the processor, after every single operation, as
 * IEEE 754 prescribes - so the same program gives the same bits on both.
 */

/* --- `main` --- */
int main() {
    take_a_float_apart();
    add_tenths();
    run_out_of_digits();
    change_the_order();
    meet_the_special_values();

    return EXIT_SUCCESS;
}
