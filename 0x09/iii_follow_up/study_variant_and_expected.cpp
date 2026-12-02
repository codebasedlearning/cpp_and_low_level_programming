// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - `std::variant<circle, square, label>` holds one of the three - one at a time, in its own bytes: a union and a
 *   number that says which. No heap, no pointer, no `virtual`.
 * - The number makes the union safe: access is checked, and the variant constructs and destroys its members itself -
 *   a `string` in it, too.
 * - `std::visit` calls the function that fits the type it holds - a dispatch by that number, chosen at run time.
 * - Virtual functions or a variant: an open set of types, or a closed one. A new shape is easy with `virtual`, a new
 *   operation is easy with a variant - and the compiler finds every `visit` that misses a type.
 * - `std::expected<int, parse_error>` (C++23) holds a result or the reason why there is none - an error as part of the
 *   return type, next to exceptions and `std::optional`. It is a variant of two, with fixed roles.
 */

#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <variant>                          // for variant, visit, get, get_if, holds_alternative
#include <expected>                         // for expected, unexpected
#include <charconv>                         // for from_chars
#include <numbers>
#include <cstdlib>
#include <cbl/printing.hpp>

using std::cout, std::string, std::string_view, std::vector, std::variant, std::expected, std::unexpected;


/* ---- Content ---- */

namespace {

    /* --- .`circle` and `square` --- Two plain structs: no base class, no `virtual`, no vptr. */
    struct circle {
        double radius;
    };

    struct square {
        double side;
    };

    /* --- .`label` --- A text on the screen - and a member that owns memory: a `string`. */
    struct label {
        string text;
    };

    /* --- .`shape` --- A circle, a square or a label. */
    using shape = variant<circle, square, label>;

    /* --- `hold_one_of_two` ---
     * A `shape` starts as the circle it is initialized with: `index()` is 0, the position of `circle` in the list. An
     * assignment of a square destroys the circle and builds a square in the same bytes - `index()` becomes 1.
     * `get<circle>` returns the circle, or throws `bad_variant_access` if there is none; `get_if` returns a pointer, or
     * `nullptr`.
     * Then a label: the square is destroyed, and a `string` is built in the same bytes. At the end of the function, the
     * variant knows that a label is in it, and destroys the `string` - which frees its memory: the text is too long
     * for the small buffer of a `string` (see previous units), it is on the heap.
     * In memory, a `shape` is as large as its largest alternative, plus the index: the label, 32 bytes with libstdc++
     * (24 with libc++), and 8 for the index - 40. A union and a number - as the slots of the pool, with the number
     * added (see previous units). And the number is what a plain `union` lacks:
     * - Reading another member than the one last written is undefined behavior, and nothing checks it.
     * - A `union` does not know whether a `string` lives in it, so it cannot construct or destroy one. With a `string`
     *   member, its constructor and destructor are deleted - you write them yourself, with placement `new` and
     *   `~string()`, as in the pool.
     * - !![#optional]
     */
    void hold_one_of_two() {
        print_function_header();

        shape s{circle{1.0}};
        cout << " 1| index=" << s.index() << ", holds a circle: " << std::holds_alternative<circle>(s)
             << ", radius=" << std::get<circle>(s).radius << '\n';

        s = square{2.0};
        const circle* c{std::get_if<circle>(&s)};
        cout << " 2| index=" << s.index() << ", get_if<circle>: " << (c == nullptr ? "nullptr" : "a circle") << '\n';
        try {
            cout << std::get<circle>(s).radius;
        } catch (const std::bad_variant_access& e) {
            cout << " 3| get<circle> on a square: " << e.what() << '\n';
        }

        s = label{"a text on the screen, too long for the small buffer"};
        cout << " 4| index=" << s.index() << ", text='" << std::get<label>(s).text << "'\n";

        cout << " 5| sizeof(circle)=" << sizeof(circle) << ", sizeof(label)=" << sizeof(label)
             << ", sizeof(shape)=" << sizeof(shape) << '\n';

        // union raw { circle c; label l; };
        // raw r;                           // compiler error: the default constructor of `raw` is deleted
    }

    /* --- .`area_of` ---
     * A function object with one `operator()` per type - the call operator of unit 0x07. `visit` picks the one that
     * fits.
     */
    struct area_of {
        double operator()(const circle& c) const { return std::numbers::pi * c.radius * c.radius; }
        double operator()(const square& q) const { return q.side * q.side; }
        double operator()(const label&) const { return 0.0; }
    };

    /* --- .`name_of` --- Two overloads - for the generic lambda below. */
    string_view name_of(const circle&) { return "circle"; }
    string_view name_of(const square&) { return "square"; }
    string_view name_of(const label&) { return "label"; }

    /* --- `visit_the_alternative` ---
     * `std::visit(area_of{}, s)` looks at the index and calls `area_of::operator()` with the circle or the square in
     * `s`. In the machine, `visit` reads the index and picks the code by it - as a `switch` does (see previous units).
     * A generic lambda works, too: `[](const auto& x) { return name_of(x); }` is instantiated once per alternative,
     * and in each instance, overload resolution picks the `name_of` for that type.
     * The shapes are in the `vector` itself, one after the other, 40 bytes each - no `new` per shape, as for the
     * `unique_ptr<shape>`s of unit 0x08. The price: every element is as large as the largest alternative, a circle,
     * too. And a `vector<shape>` can be copied: the shapes are values.
     */
    void visit_the_alternative() {
        print_function_header();

        const vector<shape> shapes{circle{1.0}, square{2.0}, label{"a note"}, circle{0.5}};
        double total{0.0};
        for (const shape& s : shapes) {
            const string_view name{std::visit([](const auto& x) { return name_of(x); }, s)};
            const double area{std::visit(area_of{}, s)};
            cout << ' ' << &s - shapes.data() + 1 << "| " << name << ", area=" << area << '\n';
            total += area;
        }
        cout << " 5| total=" << total << '\n';
    }

    /* --- .`triangle` --- A third shape - not in `shape`, see below. */
    struct triangle {
        double base;
        double height;
    };

    /* --- `compare_with_virtual` ---
     * `virtual` keeps the set of types open: a new class derives from `shape` and overrides `area` - no other code
     * changes. But a new operation, a `perimeter`, means a new virtual function in every class.
     * A variant keeps the set of types closed: a new operation is a new function object, in one place, and no class is
     * touched. But a new type changes `shape`, and every `visit` must handle it. The compiler helps: with
     * `variant<circle, square, triangle>`, `visit(area_of{}, ...)` does not compile until `area_of` knows triangles.
     * Which one fits depends on what changes more often: the kinds of things, or the things done with them.
     */
    void compare_with_virtual() {
        print_function_header();

        using shape3 = variant<circle, square, triangle>;
        const shape3 t{triangle{3.0, 2.0}};
        cout << " 1| index=" << t.index() << ", sizeof(shape3)=" << sizeof(shape3) << '\n';
        // const double area{std::visit(area_of{}, t)};    // compiler error: no `area_of::operator()` for a triangle
    }

    /* --- .`parse_error` --- The reasons why a text is no `int`. */
    enum class parse_error { empty, not_a_number, too_large, trailing_characters };

    string_view name_of(const parse_error e) {
        switch (e) {
            case parse_error::empty:               return "empty";
            case parse_error::not_a_number:        return "not a number";
            case parse_error::too_large:           return "too large";
            case parse_error::trailing_characters: return "trailing characters";
        }
        return "?";
    }

    /* --- .`parse_int` ---
     * `from_chars` converts the digits at the start of a text into an `int`: no exception, no allocation, no locale -
     * it returns where it stopped, and an error code. `parse_int` turns that into an `expected`: the number, or
     * `unexpected{reason}`.
     * An `expected<int, parse_error>` is a variant of two, `variant<int, parse_error>` - with fixed roles: a `bool`
     * instead of the index, and an interface that assumes the value. An error must be wrapped in `unexpected{...}`:
     * for an `expected<int, int>`, a plain `return 3;` could be a result or an error code - `unexpected` says which.
     * `return parse_error::empty;` does not compile.
     */
    expected<int, parse_error> parse_int(const string_view text) {
        if (text.empty()) {
            return unexpected{parse_error::empty};
        }
        int value{0};
        const auto [end, error]{std::from_chars(text.data(), text.data() + text.size(), value)};
        if (error == std::errc::invalid_argument) {
            return unexpected{parse_error::not_a_number};
        }
        if (error == std::errc::result_out_of_range) {
            return unexpected{parse_error::too_large};
        }
        if (end != text.data() + text.size()) {
            return unexpected{parse_error::trailing_characters};
        }
        return value;
    }

    /* --- `return_a_value_or_an_error` ---
     * The caller sees in the return type that the call can fail - and why. `if (r)` tests for a value, `*r` is the
     * value, `r.error()` the reason, `value_or` a default. `transform` (C++23) applies a function to the value and
     * passes an error through.
     * Three ways to report an error, compared:
     * - An exception - `stoi` throws: the normal path costs nothing, a `throw` costs a lot, and nothing in the
     *   signature says that it may happen.
     * - `optional<int>`: a value or nothing - but not why.
     * - `expected<int, parse_error>`: a value or a reason. The caller pays a branch on every call, and cannot overlook
     *   the error as easily as an exception that nobody catches.
     * In memory, the value and the error share their bytes, plus a `bool`: 8 bytes for an `int` and an enum.
     * - !![#exception]
     */
    void return_a_value_or_an_error() {
        print_function_header();

        const string_view texts[]{"42", "4x2", "", "x", "99999999999"};
        for (int i{0}; i < 5; ++i) {
            const expected<int, parse_error> r{parse_int(texts[i])};
            cout << ' ' << i + 1 << "| '" << texts[i] << "': ";
            if (r) {
                cout << "value " << *r << '\n';
            } else {
                cout << "error, " << name_of(r.error()) << " - value_or(-1)=" << r.value_or(-1) << '\n';
            }
        }

        // const expected<int, parse_error> e{parse_error::empty};  // compiler error: an error needs `unexpected`
        const expected<int, parse_error> doubled{parse_int("21").transform([](const int n) { return 2 * n; })};
        cout << " 6| parse_int(\"21\").transform(twice)=" << *doubled << ", sizeof(expected<int, parse_error>)="
             << sizeof(expected<int, parse_error>) << '\n';
    }

}

/* --- `main` --- */
int main() {
    hold_one_of_two();
    visit_the_alternative();
    compare_with_virtual();
    return_a_value_or_an_error();

    return EXIT_SUCCESS;
}
