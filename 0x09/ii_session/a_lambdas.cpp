// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - A function can be passed to another function, by its name, e.g. `sort` takes the comparison as an argument.
 * - A lambda is a function without a name, written where it is used: `[](const int a, const int b) { return a > b; }`.
 * - A lambda can be stored in an `auto` variable and called like a function.
 * - The `[]` says what the lambda takes from its surroundings: `[limit]` a copy, `[&count]` the variable itself.
 * - `std::function<double(double)>` is a type for "anything that can be called with a `double` and returns a
 *   `double`" - a function, a lambda, with or without captures.
 */

#include <iostream>
#include <vector>
#include <algorithm>                        // for sort, count_if, find_if, for_each
#include <functional>                       // for function
#include <cstdlib>
#include <iterator>
#include <ranges>
#include <string>
#include <cbl/printing.hpp>

using std::cout, std::vector, std::function, std::string;


/* ---- Content ---- */

namespace {

    /* --- .`descending` --- A comparison: `true` if `a` belongs in front of `b`. */
    bool descending(const int a, const int b) {
        return a > b;
    }

    /* --- `pass_a_function_by_name` ---
     * `std::sort` or `std::ranges::sort` sorts ascending, with `<`. To sort another way, pass a third argument:
     * a function that takes two elements and says whether the first belongs in front of the second.
     * `descending` is passed by its name, without `()` - it is not called here, `sort` calls it, as often as it
     * needs to compare.
     * `std::ranges::sort(numbers, descending)` is the same with the container instead of the two iterators.
     */
    void pass_a_function_by_name() {
        print_function_header();

        vector<int> numbers{5, 2, 8, 1, 9, 3};
        cout << " 1| original:   " << cbl::to_string{numbers} << '\n';

        std::ranges::sort(numbers);         // in-place
        cout << " 2| ascending:  " << cbl::to_string{numbers} << '\n';

        std::ranges::sort(numbers, descending);
        cout << " 3| descending: " << cbl::to_string{numbers} << '\n';

        // So, what might be unnerving here?
    }

    /* --- `pass_a_lambda` ---
     * A function that is needed in exactly one place does not need a name: write it right there, as a lambda. It has
     * three parts
     * - `[]` (the capture, see below),
     * - the parameters in `()`, and
     * - the body in `{}`. The return type here is taken from the `return` statement; `-> bool` after the parameters
     * says it explicitly.
     * - !![#lambda]
     */
    void pass_a_lambda() {
        print_function_header();

        vector<int> numbers{5, 2, 8, 1, 9, 3};
        cout << " 1| original:   " << cbl::to_string{numbers} << '\n';

        std::ranges::sort(numbers, [](const int a, const int b) { return a > b; });
        cout << " 2| descending: " << cbl::to_string{numbers} << '\n';

        vector<int> prices{25, 12, 38, 41, 9, 53};
        cout << " 3| prices:        " << cbl::to_string{prices} << '\n';
        // note the slightly different syntax with the trailing return type explicitly given
        std::ranges::sort(prices, [](const int a, const int b) -> bool { return a % 10 < b % 10; });
        cout << " 4| by last digit: " << cbl::to_string{prices} << '\n';
    }

    /* --- IIFE, an immediately invoked function expression ---
     * []{...}() => initialization with non-trivial body, evaluated at compile time
     *
     * A value that takes a few lines to work out - with `if`s, early returns - and should be `const` afterward: write
     * the lines into a lambda and call it right away, `[&] { ... }()`. It runs once, and the result initializes the
     * `const`.
     */
    constexpr auto squares{[] {         // [](){}()
        std::array<int, 10> result{};
        int i{0};
        for (int& r : result) {
            r = i * i;
            ++i;
        }
        return result;
    }()};
    static_assert(squares[7] == 49);

    /* --- `some_lambda_examples` --- */
    void some_lambda_examples() {
        print_function_header();

        vector<int> numbers{2, 1, 4, 3, 6, 5};
        cout << " 1| numbers:     " << cbl::to_string{numbers} << '\n';

        cout << " 2| count even:  " << std::ranges::count_if(numbers, [](const int n) { return n % 2 == 0; }) << '\n';

        // piping
        cout << " 3| filter even: " << cbl::to_string{numbers | std::views::filter([](const int x) { return x % 2 == 0; })} <<  '\n';
        cout << " 4| squared:     " << cbl::to_string{numbers | std::views::transform([](const int x) { return x * x; })} <<  '\n';

        cout << " 5| 7^2=" << squares[7] <<  '\n';
    }

    /* --- `storing_a_lambda` ---
     * A lambda is a value: it can be stored in a variable - its type has no name you could write, so the variable is
     * `auto`. Then it is called like a function, and it can be passed on, as often as you like.
     */
    void storing_a_lambda() {
        print_function_header();

        vector<int> numbers{2, 1, 4, 3, 6, 5};
        cout << " 1| numbers:   " << cbl::to_string{numbers} << '\n';

        // Any pros or cons here storing a lamda?
        const auto is_even = [](const int n) { return n % 2 == 0; };

        // call it like a function
        cout << " 2| is_even(4)=" << is_even(4) << ", is_even(7)=" << is_even(7) << '\n';

        // use it as the lambda before
        cout << " 3| count even:  " << std::ranges::count_if(numbers, is_even) << '\n';
        cout << " 4| filter even: " << cbl::to_string{numbers | std::views::filter(is_even)} <<  '\n';

        using predicate = bool(*)(int);
        const predicate P{is_even};                             // converts to a function ptr
        cout << " 5| even with P: " << std::ranges::count_if(numbers, P) << '\n';

        const function<bool(double)> F{is_even};                // converts to a function object, see below
        cout << " 6| even with F: " << std::ranges::count_if(numbers, F) << '\n';
    }

    /* --- `understand_capture` ---
     * A lambda sees its parameters - and nothing else of the surrounding function, unless it says so. `[limit]` takes a
     * copy of `limit`, when the lambda is created. Changing `limit` afterward does not change the copy.
     * - !![#capture]
     *
     * `[&count]` takes the variable itself, not a copy: the lambda can change it, and it sees every change. Here, the
     * lambda counts, and `for_each` calls it for every element.
     *
     * wording for: `const auto above_ref = [&limit](const int n) { return n > limit; };`
     * - `n` is a bound variable. The lambda's own parameter list introduces it, so the lambda binds it: its value
     *   comes from each call. Rename it everywhere (x > limit) and nothing changes.
     * - `limit` is a free variable. The body uses it, but neither the body nor the parameter list defines it.
     *   On its own, `n > limit` has no meaning until someone says which limit is meant.
     *   The capture `[&limit]` answers that: it ties the free name to the limit in the enclosing scope.
     * - The closure is the result: the function together with the values for its free variables, its "environment".
     *   The name comes from closing the open term: after the capture, nothing in the body is free any more.
     *   C++ makes the terms concrete, and the standard uses them:
     *   - the lambda expression is the source text [&limit](const int n) { ... };
     *   - the closure type is the unnamed class the compiler generates, with an operator() and a member for each capture;
     *   - the closure object is the instance, here above_ref.
     *
     * Note: only a lambda without captures, one with no environment, converts to a function pointer.
     * A function pointer has no place to store an environment. => use std::function
     */
    void understand_capture() {
        print_function_header();

        const vector<int> numbers{5, 12, 8, 21, 9, 30};
        cout << " 1| numbers:  " << cbl::to_string{numbers} << '\n';

        int limit{10};
        // first number above the limit
        const auto above = [limit](const int n) { return n > limit; };
        cout << " 2| above 10: " << *std::ranges::find_if(numbers, above) << '\n';

        limit = 20;
        cout << " 2| above 20: " << *std::ranges::find_if(numbers, above) << " ???\n";

        /* -- .Q&A -- !![Why 12, and not 21?](#a-901) */

        limit = 10;
        const auto above_ref = [&limit](const int n) { return n > limit; };
        cout << " 3| above 10: " << *std::ranges::find_if(numbers, above_ref) << '\n';

        limit = 20;
        cout << " 4| above 20: " << *std::ranges::find_if(numbers, above_ref) << " !\n";

        int count_1_9{0};
        std::ranges::for_each(numbers, [&count_1_9](const int n) {
            if (1<=n && n<=9) {
                ++count_1_9;
            }
        });
        cout << " 5| in [1,9]: " << count_1_9 << '\n';

        // using predicate = bool(*)(int);
        // const predicate P{above};                            // does not convert to a function ptr
        const function<bool(double)> F{above};                  // converts to a function object
    }

    /* --- `more_lambda_examples` ---
     * The standard leaves open how a reference capture is stored; gcc and clang store one address per variable.
     * - !![#capture]
     */
    void more_lambdas_with_sizes() {
        print_function_header();

        int n{1};
        double d{2.0};
        int k{3};
        const string s{"a string"};
        const auto nothing = [] { return 0; };                  // empty capture
        const auto one_int = [n] { return n; };                 // one `int`
        const auto int_and_double = [n, d] { return n + d; };   // an `int` and a `double`
        const auto one_reference = [&n] { return n; };
        const auto three_references = [&n, &d, &k] { return n + d + k; };
        const auto a_string = [s] { return s.size(); };

        cout << " 1| []: " << sizeof(nothing)
             << ", [n]: " << sizeof(one_int)
             << ", [n, d]: " << sizeof(int_and_double) << '\n';
        cout << " 2| [&n]: " << sizeof(one_reference)
             << ", [&n, &d, &k]: " << sizeof(three_references)
             << ", [s]: " << sizeof(a_string) << '\n';
        // cout << " 3| called: " << nothing() << ' ' << one_int() << ' ' << int_and_double() << ' ' << one_reference()
        //      << ' ' << three_references() << ' ' << a_string() << '\n';
    }

    /* --- `in_range` ---
     * The class a lambda `[low, high](const int v) { ... }` stands for, written by hand: two data members, and a `const`
     * member function called `operator()` - the function call operator (see previous snippets). An object of it can be
     * called like a function: `r(5)` is `r.operator()(5)`. A class like this is called a function object, or functor.
     * - !![#lambda]
     */
    struct in_range {
        int low;
        int high;
        // in_range(int low, int high) {...}

        bool operator()(const int v) const { return low <= v && v <= high; }
    };

    /* --- `write_the_class_by_hand` ---
     * The functor and the lambda: both 8 bytes - two `int`s -, both count the same. For the compiler, they are the
     * same thing: the lambda is only shorter to write, and the compiler invents the class name.
     *
     * Note:
     * - types in [low = 4, high = 10] are deduced
     * - without mutable values are const
     * - you can introduce types via initialization, like `auto`
     * - these are no local vars as they are once stored in the lambda instance
     * - a capture by reference behaves like a reference member, `int& a`, and the compiler implements
     *   a reference member as a pointer
     */
    void write_the_class_by_hand() {
        print_function_header();

        const vector<int> numbers{5, 12, 8, 21, 9, 3};
        const in_range by_hand{4, 10};
        const auto by_lambda = [low = 4, high = 10](const int v) { return low <= v && v <= high; };

        cout << " 1| by_hand(5)=" << by_hand(5) << ", by_lambda(5)=" << by_lambda(5) << '\n';
        cout << " 2| sizeof: by_hand " << sizeof(by_hand) << ", by_lambda " << sizeof(by_lambda) << '\n';
    }

}

/* --- `main` --- */
int main() {
    pass_a_function_by_name();
    pass_a_lambda();
    some_lambda_examples();
    storing_a_lambda();
    understand_capture();
    more_lambdas_with_sizes();
    write_the_class_by_hand();

    return EXIT_SUCCESS;
}
