// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Tests for `aoc/input.hpp` (reading) and `aoc/pipes.hpp` (the pipe pieces), against the files in `tests/data`:
 * - `blocks.txt`: three blocks - words, a few numbers per line, one number per line.
 * - `blocks_messy.txt`: the same blocks with leading blank lines, `\r\n`, a whitespace-only separator, several blank
 *   lines in a row and no final newline. It must give exactly the same blocks.
 * - `empty.txt`: nothing at all.
 * And `example` below: the blocks of `blocks.txt` once more, as a raw string in the code - the way the example of a
 * puzzle comes in before the real input.
 * The exit code is the verdict: `EXIT_FAILURE` if a single check fails.
 */

#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <ranges>
#include <filesystem>
#include <stdexcept>
#include <limits>
#include <functional>                       // for ranges::greater
#include <cstdlib>                          // for abs
#include <source_location>
#include <cstdlib>
#include <cbl/printing.hpp>
#include <aoc/input.hpp>
#include <aoc/pipes.hpp>
#include <aoc/puzzle.hpp>

using std::cout, std::string, std::string_view, std::vector;
using std::operator""sv;                    // the literal "..."sv is a string_view
using aoc::number_t, aoc::lines, aoc::blocks;
using aoc::read_data, aoc::read_data_as_blocks, aoc::split, aoc::to_number, aoc::puzzle;
using aoc::block, aoc::line, aoc::as_numbers, aoc::to_numbers, aoc::to_strings, aoc::to_vector, aoc::sorted, aoc::sum;
using aoc::to_string;


/* ---- Content ---- */

namespace {

    const std::filesystem::path data_dir{AOC_DATA_DIR};     // set in CMakeLists.txt - independent of the working dir

    int failures{0};

    /* --- .`check` --- One check, one line; a failure also says where. */
    void check(const bool ok, const string_view what,
               const std::source_location where = std::source_location::current()) {
        cout << (ok ? " ok   | " : " FAIL | ") << what;
        if (!ok) {
            ++failures;
            cout << "   <- line " << where.line();
        }
        cout << '\n';
    }

    /* --- .`check_throws` --- `action` must throw an `E`; nothing at all, or something else, is a failure. */
    template <typename E, typename F>
    void check_throws(F&& action, const string_view what,
                      const std::source_location where = std::source_location::current()) {
        bool ok{false};
        try {
            action();
        } catch (const E&) {
            ok = true;
        } catch (...) {
        }
        check(ok, what, where);
    }

    /* --- .`message_of` --- The text of the exception `action` throws - empty if it throws none. */
    template <typename F>
    string message_of(F&& action) {
        try {
            action();
        } catch (const std::exception& e) {
            return e.what();
        }
        return {};
    }

    const blocks expected_blocks{
        {"alpha beta gamma", "delta epsilon", "zeta"},
        {"1 2 3", "40 50 60", "-7 800 9000"},
        {"1000", "2000", "3000"},
    };

    /* The text of `blocks.txt`, plus the newline right after `R"(`. Indentation would be part of the text, too. */
    constexpr string_view example{R"(
alpha beta gamma
delta epsilon
zeta

1 2 3
40 50 60
-7 800 9000

1000
2000
3000
)"};

    /* --- `test_read_lines` --- The step in front of `read_data`: a text into lines. */
    void test_read_lines() {
        print_function_header();
        using aoc::read_lines;

        const lines two{"a", "b"};
        check(read_lines("a\nb\n") == two, "a final newline ends a line, no empty one after it");
        check(read_lines("a\nb") == two, "no final newline, same lines");
        check(read_lines("a\r\nb\r\n") == two, "no '\\r' from CRLF");
        check(read_lines("a\n\nb") == lines{"a", "", "b"}, "an empty line in between is kept");
        check(read_lines("\n") == lines{""}, "a lone newline is one empty line");
        check(read_lines("").empty(), "no text, no lines");
        check(read_lines(example).size() == 12, "the example: the empty first line and 11 more");
    }

    /* --- `test_read_text` --- The step in front of `read_data` for a file: the whole file as it is. */
    void test_read_text() {
        print_function_header();
        using aoc::read_text;

        check(read_text(data_dir / "blocks.txt") == example.substr(1),
              "blocks.txt is the example, without its first newline");
        check(read_text(data_dir / "blocks_messy.txt").size() == 95, "blocks_messy.txt has 95 bytes, all kept");
        check(read_text(data_dir / "empty.txt").empty(), "an empty file is an empty text");
        check_throws<std::runtime_error>([] { read_text(data_dir / "missing.txt"); },
                                         "a missing file throws runtime_error");
    }

    /* --- `test_read_data_as_blocks_of_a_text` --- */
    void test_read_data_as_blocks_of_a_text() {
        print_function_header();

        check(read_data_as_blocks(example) == expected_blocks, "the example gives the expected blocks");
        check(read_data_as_blocks("42"sv) == blocks{{"42"}}, "one line, one block");
        check(read_data_as_blocks(" \n\t\n"sv).empty() && read_data_as_blocks(""sv).empty(),
              "only blank lines, no blocks");

        // read_data_as_blocks("day01.txt");            // compiler error: ambiguous - a file or a text?
        check(read_data_as_blocks("day01.txt"sv) == blocks{{"day01.txt"}}, "with sv: a text of one line");
    }

    /* --- `test_read_data_as_blocks_of_a_file` --- */
    void test_read_data_as_blocks_of_a_file() {
        print_function_header();

        const blocks all{read_data_as_blocks(data_dir / "blocks.txt")};
        check(all.size() == 3 && all == expected_blocks, "blocks.txt has the 3 expected blocks");
        check(read_data_as_blocks(data_dir / "blocks_messy.txt") == expected_blocks,
              "blocks_messy.txt gives the same blocks");
        check(read_data_as_blocks(data_dir / "empty.txt").empty(), "an empty file has no blocks");
        check(message_of([] { read_data_as_blocks(data_dir / "missing.txt"); }).starts_with("read_data: cannot open '"),
              "a missing file: 'read_data: cannot open ...'");
    }

    /* --- `test_read_data` --- Only the first (or only) block. */
    void test_read_data() {
        print_function_header();

        check(read_data(example) == expected_blocks[0], "the first block of the example");
        check(read_data(data_dir / "blocks_messy.txt") == expected_blocks[0], "the first block of a file");
        check(read_data("5\n6\n"sv) == lines{"5", "6"}, "the only block");
        check(message_of([] { read_data(data_dir / "empty.txt"); }) == "read_data: the input has 0 blocks",
              "an empty file: 'read_data: the input has 0 blocks'");
        check(message_of([] { read_data(data_dir / "missing.txt"); }).starts_with("read_data: cannot open '"),
              "a missing file: 'read_data: cannot open ...'");
        // read_data(example) | block(0);               // compiler error: no match for `|` - it is a block already
    }

    /* --- `test_read_a_puzzle` --- A puzzle holds a text or a path as its `source`, and reads like either. */
    void test_read_a_puzzle() {
        print_function_header();

        const puzzle text{.data = example, .part1 = 0, .part2 = 0};
        const puzzle file{.data = data_dir / "blocks.txt", .part1 = 0, .part2 = 0};
        check(text.data.index() == 0 && file.data.index() == 1, "a string_view is alternative 0, a path alternative 1");
        check(text.read_blocks() == expected_blocks, "all blocks of a text");
        check(file.read_blocks() == expected_blocks, "all blocks of a file");
        check(text.read() == expected_blocks[0] && file.read() == expected_blocks[0], "the first block of both");
        const auto read_missing{[] {
            static_cast<void>(puzzle{.data = data_dir / "missing.txt", .part1 = 0, .part2 = 0}.read());
        }};
        check(message_of(read_missing).starts_with("read_data: cannot open '"),
              "a missing file: 'read_data: cannot open ...'");

        const puzzle numbers{.data = "1\n2\n"sv, .part1 = 3, .part2 = 0};
        check((numbers.read() | to_numbers | sum) == numbers.part1, "data and expected answer");
        // const source bare{"day01.txt"};              // compiler error: a file or a text?
    }

    /* --- `test_solve` --- Both parts measured and reported; the verdict; a skipped part does not even run. */
    void test_solve() {
        print_function_header();

        const auto total{[](const lines& numbers) { return numbers | to_numbers | sum; }};
        bool ran{false};
        const auto never{[&ran](const lines&) {
            ran = true;
            return number_t{0};
        }};

        const puzzle skipped{.data = "1\n2\n"sv, .part1 = 3, .part2 = -1};
        check(skipped.solve(skipped.read(), total, never), "part 1 right, part 2 skipped (-1)");
        check(!ran, "a skipped part does not even run");

        const puzzle wrong{.data = "1\n2\n"sv, .part1 = 3, .part2 = 4};
        check(!wrong.solve(wrong.read(), total, total), "one part wrong - the whole verdict is wrong");
    }

    /* --- `test_block` --- */
    void test_block() {
        print_function_header();

        check((read_data_as_blocks(example) | block(0)) == expected_blocks[0], "block 0 of a temporary - moved out");
        check((read_data_as_blocks(data_dir / "blocks.txt") | block(2)) == expected_blocks[2], "block 2 of a file");

        const blocks all{read_data_as_blocks(example)};
        const lines& numbers{all | block(1)};
        check(&numbers == &all[1], "block 1 of a named variable - a reference, not a copy");

        check(message_of([&all] { all | block(3); }) == "block(3): the input has 3 blocks",
              "a missing block: 'block(3): the input has 3 blocks'");
        check(message_of([] { read_data_as_blocks(data_dir / "empty.txt") | block(0); })
                  == "block(0): the input has 0 blocks", "an empty file has no block 0");
        check_throws<std::out_of_range>([] { read_data_as_blocks("1\n2\n"sv) | block(1); }, "one block, no block 1");
    }

    /* --- `test_line` --- */
    void test_line() {
        print_function_header();

        check((read_data(example) | line(1)) == expected_blocks[0][1], "line 1 of a temporary - moved out");
        check((read_data_as_blocks(example) | block(2) | line(0)) == expected_blocks[2][0], "block 2, line 0");

        const lines first{read_data(example)};
        const string& second{first | line(1)};
        check(&second == &first[1], "line 1 of a named variable - a reference, not a copy");

        check(message_of([] { read_data("1\n2\n"sv) | line(2); }) == "line(2): the block has 2 lines",
              "a missing line: 'line(2): the block has 2 lines'");
    }

    /* --- `test_split` --- */
    void test_split() {
        print_function_header();

        check(split("  1  2\t3 ") == vector{"1"sv, "2"sv, "3"sv}, "whitespace, repeated and around");
        check(split("2-4,6-8", "-,") == vector{"2"sv, "4"sv, "6"sv, "8"sv}, "own separators");
        check(split("word") == vector{"word"sv}, "no separator, one part");
        check(split("").empty() && split(" \t ").empty(), "nothing, no parts");
    }

    /* --- `test_to_number` --- */
    void test_to_number() {
        print_function_header();

        check(to_number("42") == 42, "42");
        check(to_number(" -7\t") == -7, "negative, whitespace around");
        check(to_number("+5") == 5, "a leading +");
        check(to_number("9223372036854775807") == std::numeric_limits<number_t>::max(), "the largest number_t");

        check_throws<std::invalid_argument>([] { to_number("abc"); }, "'abc' throws invalid_argument");
        check_throws<std::invalid_argument>([] { to_number("12x"); }, "'12x' throws, not 12");
        check_throws<std::invalid_argument>([] { to_number(""); }, "'' throws");
        check_throws<std::invalid_argument>([] { to_number("+-3"); }, "'+-3' throws");
        check_throws<std::out_of_range>([] { to_number("9223372036854775808"); }, "one more throws out_of_range");
    }

    /* --- `test_to_numbers` --- */
    void test_to_numbers() {
        print_function_header();

        const blocks all{read_data_as_blocks(example)};
        check((read_data_as_blocks(example) | block(2) | to_numbers) == vector<number_t>{1000, 2000, 3000},
              "one number per line");
        check((read_data("7\n8\n"sv) | to_numbers) == vector<number_t>{7, 8}, "read_data, straight to numbers");
        check((split(all[1][2]) | to_numbers) == vector<number_t>{-7, 800, 9000}, "the numbers within one line");

        vector<vector<number_t>> rows{};
        for (const string& line : all | block(1)) {
            rows.push_back(split(line) | to_numbers);
        }
        check(rows == vector<vector<number_t>>{{1, 2, 3}, {40, 50, 60}, {-7, 800, 9000}},
              "a block as rows of numbers");

        check(to_numbers(lines{}).empty(), "called instead of piped: no texts, no numbers");
        check_throws<std::invalid_argument>([&all] { all | block(0) | to_numbers; }, "words throw");
    }

    /* --- `test_to_strings` --- */
    void test_to_strings() {
        print_function_header();

        check((split("a bb  ccc") | to_strings) == lines{"a", "bb", "ccc"}, "the parts of a line, owning");

        lines words{};
        {
            const string line{"x y"};
            words = split(line) | to_strings;
        }                                           // the line is gone - its views would dangle, the copies do not
        check(words == lines{"x", "y"}, "the strings outlive the line");

        const lines all{read_data_as_blocks(example) | std::views::join | to_strings};
        check(all.size() == 9 && all.front() == "alpha beta gamma" && all.back() == "3000", "the lines of all blocks");
        check(to_strings(vector<string_view>{}).empty(), "called instead of piped: nothing, no strings");
    }

    /* --- `test_pipes` --- `as_numbers`, `to_vector` and `sum`. */
    void test_pipes() {
        print_function_header();

        const blocks all{read_data_as_blocks(example)};
        check((all | block(2) | as_numbers | to_vector) == vector<number_t>{1000, 2000, 3000}, "a block as numbers");
        check((all | block(2) | as_numbers | sum) == 6000, "a block, summed");
        check((split(all[1][2]) | as_numbers | sum) == 9793, "a line, summed");
        check((read_data("1\n2\n3\n"sv) | as_numbers | sum) == 6, "from a temporary - nothing dangles");
        check((all[0] | to_vector) == all[0] && to_vector(all[2]) == all[2], "to_vector, piped and called");

        check((vector{2'000'000'000, 2'000'000'000} | sum) == 4'000'000'000, "ints, summed beyond int");
        check((split("3000000000 3000000000") | as_numbers | sum) == 6'000'000'000, "beyond int, too");
        check((lines{} | as_numbers | sum) == 0 && (lines{} | as_numbers | to_vector).empty(), "nothing sums to 0");
        // const auto total{vector{1.5, 2.5} | sum};    // compiler error: no match for `|` - only integers

        const auto lazy{all[0] | as_numbers};           // words - but nothing is converted yet
        check(true, "as_numbers on words: no exception, it is lazy");
        check_throws<std::invalid_argument>([&lazy] { lazy | sum; }, "... until the sum iterates");
    }

    /* --- `test_sorted` --- */
    void test_sorted() {
        print_function_header();

        check((split("3 1 2") | to_numbers | sorted) == vector<number_t>{1, 2, 3}, "ascending by default");
        check((split("3 1 2") | to_numbers | sorted(std::ranges::greater{})) == vector<number_t>{3, 2, 1},
              "sorted(greater) - descending");
        check((split("3 -4 2") | to_numbers | sorted([](const number_t a, const number_t b) {
                  return std::abs(a) < std::abs(b); })) == vector<number_t>{2, 3, -4}, "any comparison, here by size");
        check((split("b a c") | to_strings | sorted) == lines{"a", "b", "c"}, "strings, too");
        check((split("3 -1 2") | as_numbers | sorted) == vector<number_t>{-1, 2, 3}, "from a view");

        const vector<number_t> original{3, 1, 2};
        check(sorted(original) == vector<number_t>{1, 2, 3} && original == vector<number_t>{3, 1, 2},
              "called - a sorted copy, the original stays");
        check((split("2 1") | to_numbers | sorted | sum) == 3, "more may follow");
    }

    /* --- `test_to_string` --- */
    void test_to_string() {
        print_function_header();

        const vector<number_t> numbers{1, 2, 3};
        check(to_string(numbers) == "[1,2,3]", "[1,2,3]");
        check(to_string(numbers, "<", ">") == "<1,2,3>", "<1,2,3> - other brackets");
        check(to_string(numbers, "", "") == "1,2,3", "1,2,3 - none at all");
        check(to_string(vector<number_t>{}) == "[]", "empty: []");
        check(to_string(split("x y")) == "[x,y]" && to_string(lines{"ab", "c"}) == "[ab,c]", "strings stay strings");
        check(to_string(vector<vector<number_t>>{{1, 2}, {3}}) == "[[1,2],[3]]", "nested: [[1,2],[3]]");
        check(to_string(read_data_as_blocks("a\n\nb c"sv)) == "[[a],[b c]]", "blocks: [[a],[b c]]");
        check(to_string(numbers | std::views::filter([](const number_t x) { return x % 2 == 1; })) == "[1,3]",
              "a filter view - not iterable through const&");
        check(to_string(split("3 1 2") | to_numbers | sorted) == "[1,2,3]", "around a pipeline");

        check(to_string(vector<std::pair<number_t, string>>{{1, "a"}, {2, "b"}}) == "[(1,a),(2,b)]",
              "pairs: [(1,a),(2,b)]");

        using std::to_string, aoc::to_string;       // side by side - both functions, in the same scope: a lone
                                                    // `using std::to_string;` here would hide the outer one
        check(to_string(42) == "42" && to_string(numbers) == "[1,2,3]", "std::to_string still works");
    }

}

int main() {
    test_read_lines();
    test_read_text();
    test_read_data_as_blocks_of_a_text();
    test_read_data_as_blocks_of_a_file();
    test_read_data();
    test_read_a_puzzle();
    test_solve();
    test_block();
    test_line();
    test_split();
    test_to_number();
    test_to_numbers();
    test_to_strings();
    test_pipes();
    test_sorted();
    test_to_string();

    cout << '\n' << (failures == 0 ? "all checks passed" : std::to_string(failures) + " check(s) FAILED") << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
