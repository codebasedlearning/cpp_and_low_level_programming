// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - The return type is deduced from the `return` statements - or given with `->`.
 * - `auto` parameters make a generic lambda, `<typename T>` a lambda template when the type needs a name.
 * - Init-captures create members with any name and any value: `[total = 0]`, `[v = std::move(v)]`.
 * - `[=]` and `[&]` capture whatever the body uses - convenient, and it hides what is captured. In a member function,
 *   `[=]` captures `this`, not the members.
 * - `[this]` and `[*this]`: the object by address, or a copy of it.
 * - A lambda called where it is written initializes a `const` with a few lines of logic.
 * - A lambda cannot call itself by name - three ways around it.
 */

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <cstdlib>
#include <cbl/printing.hpp>

using std::cout, std::string, std::vector, std::function;


/* ---- Content ---- */

namespace {

    /* --- `capture_and_mutable` ---
     * `[=]` captures by copy, `[&]` by reference - every variable the body uses, and only those
     * - !![#capture]
     *
     * `[count = 0]` creates a member `count` with the value 0 - an init-capture, for a member that is not a copy of a
     * variable. `mutable` allows `operator()` to change it: every call counts up, and the value stays in the object
     * from one call to the next - a function with a memory, and it is 4 bytes.
     * `copy` is a copy of the object - and of its `count`. From then on, there are two counters.
     *
     * Also possible, refs as init, and move: &hits = counter, text = std::move(text)
     */
    void capture_and_mutable() {
        print_function_header();

        const int factor{3};
        int count{0};
        const auto by_ref = [&](const int x) { count += x; };
        const auto mixed = [=, &count](const int x) { count += x * factor; };
        by_ref(2);                          // -> count=2
        mixed(5);                           // -> count=2+3*5
        cout << " 1| count=" << count << '\n';

        const auto by_copy = [=](const int x) { return x * factor; };
        cout << " 2| by_copy(2)=" << by_copy(2) << '\n';

        // auto mut1 = [=, n=1](const int x) { n=11; };         // does not compile as n is const
        auto mut2 = [=, n=2](const int x) mutable { n=12; };    // compiles because of `mutable`
        mut2(2);
        const auto mut3 = [=, n=3](const int x) mutable { n=13; };  // compiles, but this not: a mutable operator()
        // mut3(3);                                                 // cannot be called on a const closure

        // why `mutable`?
        auto next = [count = 0]() mutable { return ++count; };
        next();
        next();
        auto copy = next;
        copy();
        cout << " 3| next:" << next() << ", copy:" << copy() << '\n';
    }

    /* --- `make_multiplier` ---
     * Returns a lambda - by value, as any other object. `auto` is the only way to write the return type. The lambda
     * holds a copy of `factor`: when the function is gone, the copy is still there, inside the returned object.
     */
    auto make_multiplier(const int factor) {
        return [factor](const int x) { return x * factor; };
    }

    /* --- `return_a_lambda` ---
     * `times3` is an object of the lambda's class, 4 bytes: its copy of `factor`. `times5` is a second object of the
     * same class - both lambdas come from the same lambda expression - with another copy.
     *
     * The same with `[&factor]`: the lambda holds the address of the parameter `factor` - a place in the frame of
     * `make_dangling_multiplier`. The frame is gone when the function returns, and the address in the lambda points to
     * whatever the next call puts there. The pointer version of this bug was in unit 0x05 - the same bug, but hidden
     * in a `&` between two brackets.
     * clang warns: "address of stack memory associated with parameter 'factor' returned". gcc says nothing here -
     * with `-O2` and `-Wall`, it warns where the lambda is called: "'factor' is used uninitialized".
     * - !![#dangling-pointer]
     */
    void return_a_lambda() {
        print_function_header();

        const auto times3 = make_multiplier(3);
        const auto times5 = make_multiplier(5);
        cout << " 1| times3(7)=" << times3(7) << ", times5(7)=" << times5(7) << ", sizeof(times3)=" << sizeof(times3)
             << '\n';

        // auto make_dangling_multiplier(const int factor) {
        //     return [&factor](const int x) { return x * factor; };
        //
        // const auto times3 = make_dangling_multiplier(3);
        // undefined behavior for `times3(7)` as `factor` is gone, so a lambda that captured a reference
        // must not outlive what it refers to
    }

    /* --- `choose_the_return_type` ---
     * Without `->`, all `return` statements must agree on the type: `return 0;` and `return n / 2.0;` would be `int`
     * and `double` - a compiler error. `-> double` decides, and the `0` is converted.
     * A lambda is `constexpr` by itself if its body allows it: `square` is evaluated at compile time in the
     * `static_assert`.
     */
    void choose_the_return_type() {
        print_function_header();

        const auto half = [](const int n) -> double {
            if (n < 0)
                return 0;
            return n / 2.0;
        };
        cout << " 1| half(-4)=" << half(-4) << ", half(5)=" << half(5) << '\n';

        constexpr auto square = [](const int x) { return x * x; };
        static_assert(square(4) == 16);
        cout << " 2| square(4)=" << square(4) << " - checked at compile time\n";
    }

    /* --- `write_a_generic_lambda` ---
     * `auto` as a parameter type makes `operator()` a template: `less` compares two `int`s, two `string`s,
     * whatever has a `<`. When the body needs the type - for the element type of a vector, say - C++20 allows
     * a template parameter list after the `[]`.
     */
    void write_a_generic_lambda() {
        print_function_header();

        const auto less = [](const auto& a, const auto& b) { return a < b; };
        cout << " 1| less(1, 2)=" << less(1, 2) << ", less for two strings: " << less(string{"b"}, string{"a"}) << '\n';

        const auto first_or = []<typename T>(const vector<T>& values, const T& fallback) {
            return values.empty() ? fallback : values.front();
        };
        cout << " 2| first_or: " << first_or(vector<int>{7, 8}, 0) << ", " << first_or(vector<string>{}, string{"none"})
             << '\n';
    }

    /* --- `number` and `this` ---
     * From the old course: a class that reports its copies, and three member functions with a lambda each.
     * - `set_by_reference`: `[&]` - in a member function, that includes `this`; `n_` is `this->n_`.
     * - `set_in_a_copy`: `[*this]` - a copy of the whole object inside the lambda (C++17). The copy is `const`, as
     *   every captured copy, so the lambda must be `mutable` to change it - and the object itself stays as it was.
     * - `set_through_this`: `[this]` - the address of the object, 8 bytes; changes reach the object.
     * `[=]` in a member function captures `this`, too - the pointer, not a copy of the members. That surprises people,
     * so C++20 deprecated it: write `[=, this]` or `[*this]`, whichever you mean.
     */
    class number {
    public:
        void set_by_reference() { [&] { n_ = 11; }(); }
        void set_in_a_copy() { [*this]() mutable { n_ = 22; }(); }
        void set_through_this() { [this] { n_ = 33; }(); }

        int n() const { return n_; }

    private:
        int n_{-1};
    };

    /* --- `capture_this_or_a_copy` --- The three of them, called on one object. */
    void capture_this_or_a_copy() {
        print_function_header();

        number num;
        num.set_by_reference();
        cout << " 1| after [&]:     n=" << num.n() << '\n';
        num.set_in_a_copy();
        cout << " 2| after [*this]: n=" << num.n() << " - the copy was changed\n";
        num.set_through_this();
        cout << " 3| after [this]:  n=" << num.n() << '\n';
    }

    /* --- `call_recursively` ---
     * A lambda has no name of its own, and `fib` is not declared yet inside its own initializer - so it cannot call
     * itself by that name. Three ways:
     * - A `std::function` captured by reference: works, and costs what `std::function` costs (see the session).
     * - Pass the lambda to itself as an argument: `fib(fib, 10)`. A little odd, and free.
     * - C++23: an explicit object parameter, `this auto self` - the lambda object itself, as the first parameter. gcc
     *   from version 14, clang from 18, MSVC from 17.2; the snippet asks the compiler first.
     */
    void call_recursively() {
        print_function_header();

        const function<int(int)> slow_fib = [&slow_fib](const int n) {
            return n < 2 ? n : slow_fib(n - 1) + slow_fib(n - 2);
        };
        cout << " 1| std::function: " << slow_fib(10) << '\n';

        const auto fib = [](const auto& self, const int n) -> int {
            return n < 2 ? n : self(self, n - 1) + self(self, n - 2);
        };
        cout << " 2| passed to itself: " << fib(fib, 10) << '\n';

#if defined(__cpp_explicit_this_parameter)
        const auto modern_fib = [](this const auto& self, const int n) -> int {
            return n < 2 ? n : self(n - 1) + self(n - 2);
        };
        cout << " 3| this auto: " << modern_fib(10) << '\n';
#else
        cout << " 3| no explicit object parameter in this compiler\n";
#endif
    }

}

/* --- `main` --- */
int main() {
    capture_and_mutable();
    return_a_lambda();
    choose_the_return_type();
    write_a_generic_lambda();
    capture_this_or_a_copy();
    call_recursively();

    return EXIT_SUCCESS;
}
