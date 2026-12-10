// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - The best of unit 0x09 - the things to remember.
 */

#include <iostream>
#include <vector>
#include <algorithm>
#include <functional>
#include <cstdlib>
#include <cbl/printing.hpp>

using std::cout, std::vector, std::function;


/* ---- Content ---- */

namespace {

    /* --- .`twice` --- A plain function. */
    int twice(const int x) {
        return 2 * x;
    }

    /* --- `functions_have_size_and_address` ---
     * A function is code, at an address among the program's code; a function pointer holds that address, 8 bytes.
     * A call through it is an indirect call.
     * `std::function` holds anything - 32 bytes with libstdc++, a small callable inside, a large one on the heap
     * and every call goes through a stored pointer.
     */
    void functions_have_size_and_address() {
        print_function_header();

        int (*const f)(int){twice};
        cout << " 1| f=" << f << ", f(21)=" << f(21) << ", sizeof(f)=" << sizeof(f) << '\n';

        const function<int(int)> w{twice};  // wrapped
        cout << " 2|      w(21)=" << w(21) << ", sizeof(w)=" << sizeof(w) << '\n';
    }

    /* --- `lambdas_are_objects` ---
     * A lambda is an object of a class the compiler writes. Its captures are its data members - `sizeof` is what it
     * captured: a copy for `[limit]`, an address for `[&count]`. The body is a `const` `operator()`. Only a lambda
     * without captures converts to a function pointer.
     */
    void lambdas_are_objects() {
        print_function_header();

        int limit{10};
        int count{0};
        const auto above = [limit](const int n) { return n > limit; };
        const auto counting = [&count](const int n) { count += n; };
        counting(5);
        cout << " 1| sizeof: [limit] " << sizeof(above) << ", [&count] " << sizeof(counting)
             << ", above(12)=" << above(12) << ", count=" << count << '\n';
    }

    /* --- .`make_counter` --- A lambda that owns its state: an init-capture, and `mutable`. */
    auto make_counter() {
        return [count = 0]() mutable { return ++count; };
    }

    /* --- `captured_lifetimes` ---
     * A lambda can outlive the function that made it. A captured copy travels along - safe. A captured reference is an
     * address, and if the variable is gone, the lambda dangles. `[this]` is the address of an object, and if the object
     * moves, the lambda points to the old place.
     */
    void captured_lifetimes() {
        print_function_header();

        auto next = make_counter();
        cout << " 1| next: " << next();
        cout << ' ' << next() << '\n';
    }

}

/* --- .Teaser ---
 * Two threads - two things a program does at the same time, on two cores. Any problems here?
 */

/* --- `main` --- */
int main() {
    functions_have_size_and_address();
    lambdas_are_objects();
    captured_lifetimes();

    return EXIT_SUCCESS;
}
