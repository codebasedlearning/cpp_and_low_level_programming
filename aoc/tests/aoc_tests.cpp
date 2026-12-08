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

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <variant>
#include <type_traits>
#include <ranges>
#include <filesystem>
#include <stdexcept>
#include <limits>
#include <functional>                       // for ranges::greater
#include <cstdlib>                          // for abs
#include <source_location>
#include <cstdlib>
#include <cbl/printing.hpp>
#include <aoc/algo.hpp>
#include <aoc/graph.hpp>
#include <aoc/grid.hpp>
#include <aoc/input.hpp>
#include <aoc/pipes.hpp>
#include <aoc/puzzle.hpp>

using std::cout, std::string, std::string_view, std::vector;
using std::operator""sv;                    // the literal "..."sv is a string_view
using aoc::Number, aoc::Lines, aoc::Blocks;
using aoc::readData, aoc::readDataAsBlocks, aoc::split, aoc::toNumber, aoc::Puzzle;
using aoc::block, aoc::line, aoc::asNumbers, aoc::toNumbers, aoc::toStrings, aoc::toVector, aoc::sorted, aoc::sum;
using aoc::toString, aoc::numbersIn;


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

    const Blocks expected_blocks{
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

    /* --- `test_read_lines` --- The step in front of `readData`: a text into lines. */
    void test_read_lines() {
        print_function_header();
        using aoc::readLines;

        const Lines two{"a", "b"};
        check(readLines("a\nb\n") == two, "a final newline ends a line, no empty one after it");
        check(readLines("a\nb") == two, "no final newline, same lines");
        check(readLines("a\r\nb\r\n") == two, "no '\\r' from CRLF");
        check(readLines("a\n\nb") == Lines{"a", "", "b"}, "an empty line in between is kept");
        check(readLines("\n") == Lines{""}, "a lone newline is one empty line");
        check(readLines("").empty(), "no text, no lines");
        check(readLines(example).size() == 12, "the example: the empty first line and 11 more");
    }

    /* --- `test_read_text` --- The step in front of `readData` for a file: the whole file as it is. */
    void test_read_text() {
        print_function_header();
        using aoc::readText;

        check(readText(data_dir / "blocks.txt") == example.substr(1),
              "blocks.txt is the example, without its first newline");
        check(readText(data_dir / "blocks_messy.txt").size() == 95, "blocks_messy.txt has 95 bytes, all kept");
        check(readText(data_dir / "empty.txt").empty(), "an empty file is an empty text");
        check_throws<std::runtime_error>([] { readText(data_dir / "missing.txt"); },
                                         "a missing file throws runtime_error");
    }

    /* --- `test_read_data_as_blocks_of_a_text` --- */
    void test_read_data_as_blocks_of_a_text() {
        print_function_header();

        check(readDataAsBlocks(example) == expected_blocks, "the example gives the expected blocks");
        check(readDataAsBlocks("42"sv) == Blocks{{"42"}}, "one line, one block");
        check(readDataAsBlocks(" \n\t\n"sv).empty() && readDataAsBlocks(""sv).empty(),
              "only blank lines, no blocks");

        // readDataAsBlocks("day01.txt");               // compiler error: ambiguous - a file or a text?
        check(readDataAsBlocks("day01.txt"sv) == Blocks{{"day01.txt"}}, "with sv: a text of one line");
    }

    /* --- `test_read_data_as_blocks_of_a_file` --- */
    void test_read_data_as_blocks_of_a_file() {
        print_function_header();

        const Blocks all{readDataAsBlocks(data_dir / "blocks.txt")};
        check(all.size() == 3 && all == expected_blocks, "blocks.txt has the 3 expected blocks");
        check(readDataAsBlocks(data_dir / "blocks_messy.txt") == expected_blocks,
              "blocks_messy.txt gives the same blocks");
        check(readDataAsBlocks(data_dir / "empty.txt").empty(), "an empty file has no blocks");
        check(message_of([] { readDataAsBlocks(data_dir / "missing.txt"); }).starts_with("readData: cannot open '"),
              "a missing file: 'readData: cannot open ...'");
    }

    /* --- `test_read_data` --- Only the first (or only) block. */
    void test_read_data() {
        print_function_header();

        check(readData(example) == expected_blocks[0], "the first block of the example");
        check(readData(data_dir / "blocks_messy.txt") == expected_blocks[0], "the first block of a file");
        check(readData("5\n6\n"sv) == Lines{"5", "6"}, "the only block");
        check(message_of([] { readData(data_dir / "empty.txt"); }) == "readData: the input has 0 blocks",
              "an empty file: 'readData: the input has 0 blocks'");
        check(message_of([] { readData(data_dir / "missing.txt"); }).starts_with("readData: cannot open '"),
              "a missing file: 'readData: cannot open ...'");
        // readData(example) | block(0);                // compiler error: no match for `|` - it is a block already
    }

    /* --- `test_read_a_puzzle` --- A puzzle holds a text or a path as its `Source`, and reads like either. */
    void test_read_a_puzzle() {
        print_function_header();

        const Puzzle text{.data = example, .part1 = 0, .part2 = 0};
        const Puzzle file{.data = data_dir / "blocks.txt", .part1 = 0, .part2 = 0};
        check(text.data.index() == 0 && file.data.index() == 1, "a string_view is alternative 0, a path alternative 1");
        check(text.readBlocks() == expected_blocks, "all blocks of a text");
        check(file.readBlocks() == expected_blocks, "all blocks of a file");
        check(text.read() == expected_blocks[0] && file.read() == expected_blocks[0], "the first block of both");
        const auto read_missing{[] {
            static_cast<void>(Puzzle{.data = data_dir / "missing.txt", .part1 = 0, .part2 = 0}.read());
        }};
        check(message_of(read_missing).starts_with("readData: cannot open '"),
              "a missing file: 'readData: cannot open ...'");

        const Puzzle numbers{.data = "1\n2\n"sv, .part1 = 3, .part2 = 0};
        check(aoc::matches(numbers.read() | toNumbers | sum, numbers.part1), "data and expected answer");
        // const Puzzle::Source bare{"day01.txt"};      // compiler error: a file or a text?
    }

    /* --- `test_solve` --- Both parts measured and reported; the verdict; a skipped part does not even run. */
    void test_solve() {
        print_function_header();

        const auto total{[](const Lines& numbers) { return numbers | toNumbers | sum; }};
        bool ran{false};
        const auto never{[&ran](const Lines&) {
            ran = true;
            return Number{0};
        }};

        const Puzzle skipped{.data = "1\n2\n"sv, .part1 = 3, .part2 = -1};
        check(skipped.solve(skipped.read(), total, never), "part 1 right, part 2 skipped (-1)");
        check(!ran, "a skipped part does not even run");

        const Puzzle wrong{.data = "1\n2\n"sv, .part1 = 3, .part2 = 4};
        check(!wrong.solve(wrong.read(), total, total), "one part wrong - the whole verdict is wrong");
    }

    /* --- `test_prepare` --- Read, prepare, solve; what `prepare` returns is owned - a reference is copied. */
    void test_prepare() {
        print_function_header();

        const Puzzle numbers{.data = "1\n2\n3\n"sv, .part1 = 6, .part2 = 3};
        const auto count{[](const auto& all) { return static_cast<Number>(all.size()); }};
        check(numbers.prepare([](const Lines& all) { return all | toNumbers; })
                  .solve([](const vector<Number>& all) { return all | sum; }, count),
              "prepared to numbers: both parts ok");
        check(numbers.solve([](const Lines& all) { return all | toNumbers | sum; }, count),
              "nothing to prepare: the parts get the lines");

        const auto first{numbers.prepare([](const Lines& all) -> const string& { return all[0]; })};
        check(std::is_same_v<decltype(first.data), string> && first.data == "1",
              "a reference into the lines is copied - a string, not a dangling reference");
        // numbers.prepare([](const Lines& all) { return string_view{all[0]}; });   // compiler error: a view
    }

    /* --- `test_input` --- The lines of the first block, or all blocks - whichever the lambda takes. */
    void test_input() {
        print_function_header();

        const Puzzle numbers{.data = "1\n2\n3\n"sv, .part1 = 2, .part2 = -1};
        const auto none{[](const string&) { return Number{0}; }};
        check(numbers.input([](const Lines& all) { return all | line(1); })
                  .solve([](const string& second) { return toNumber(second); }, none),
              "a lambda for lines gets the first block - one line selected");
        check(numbers.input([](const auto& all) { return all.size(); }).data == 3, "a generic lambda gets the lines");

        const Puzzle two_blocks{.data = "1\n2\n\n10\n20\n30\n"sv, .part1 = 60, .part2 = 3};
        const auto count{[](const vector<Number>& all) { return static_cast<Number>(all.size()); }};
        check(two_blocks.input([](Blocks all) { return std::move(all) | block(1); })
                  .prepare([](const Lines& all) { return all | toNumbers; })
                  .solve([](const vector<Number>& all) { return all | sum; }, count),
              "a lambda for blocks gets all - block 1 selected, prepared, solved");
    }

    /* --- `test_prepare_parts` --- A preparation for one part, or for each - run only if the part is not skipped. */
    void test_prepare_parts() {
        print_function_header();

        const Puzzle numbers{.data = "3\n1\n2\n"sv, .part1 = 6, .part2 = 3};
        const auto total{[](const vector<Number>& all) { return all | sum; }};
        const auto largest{[](const vector<Number>& all) { return std::ranges::max(all); }};
        const auto count{[](const Lines& all) { return static_cast<Number>(all.size()); }};
        const auto toNumbersOf{[](const Lines& all) { return all | toNumbers; }};

        check(numbers.prepare1(toNumbersOf).solve(total, count), "part 1 prepared, part 2 gets the lines");
        check(numbers.prepare(toNumbersOf)
                  .prepare2([](const vector<Number>& all) { return all | sorted(std::ranges::greater{}); })
                  .solve(total, [](const vector<Number>& all) { return all[0]; }),
              "common, and on top of it part 2's own");
        check(numbers.prepare1(toNumbersOf).prepare2(toNumbersOf).solve(total, largest), "each part its own");

        bool prepared{false};
        const Puzzle skipped{.data = "3\n1\n2\n"sv, .part1 = 6, .part2 = -1};
        check(skipped.prepare(toNumbersOf)
                  .prepare2([&prepared](const vector<Number>& all) {
                      prepared = true;
                      return all;
                  })
                  .solve(total, largest),
              "part 2 skipped");
        check(!prepared, "a skipped part is not even prepared");
        // numbers.prepare1(toNumbersOf).prepare(toNumbersOf);      // compiler error: the common one comes first
        // numbers.prepare1(toNumbersOf).prepare1(toNumbersOf);     // compiler error: part 1 is prepared already
    }

    /* --- `test_answers` --- A number or a text, expected and given; any integer type counts as a number. */
    void test_answers() {
        print_function_header();

        using aoc::Answer, aoc::matches, aoc::unknown;
        const Puzzle mixed{.data = "abc\n"sv, .part1 = 3, .part2 = "cba"};
        check(std::holds_alternative<Number>(mixed.part1) && std::holds_alternative<string>(mixed.part2),
              ".part1 = 3 is a number, .part2 = \"cba\" a text");
        check(std::holds_alternative<Number>(Answer{0}), "a plain 0 is a number - not a null pointer");
        const Puzzle with_extra{.data = "abc\n"sv, .part1 = 3, .part2 = -1, .extra = "1:47,30"};
        check(mixed.extra.empty() && with_extra.extra == "1:47,30", "extra: empty unless given");
        check(matches(std::size_t{3}, mixed.part1) && matches(3, mixed.part1), "size_t and int count as numbers");
        check(matches(string{"cba"}, mixed.part2) && matches("cba"sv, mixed.part2), "string and string_view as text");
        check(!matches(string{"3"}, mixed.part1) && !matches(3, Answer{"3"}), "a text is no number, and vice versa");
        check(unknown(Answer{-1}) && !unknown(Answer{"-1"}), "-1 is unknown - the text \"-1\" is not");

        const auto reversed{[](const Lines& all) { return string{all[0].rbegin(), all[0].rend()}; }};
        const auto length{[](const Lines& all) { return all[0].size(); }};
        check(mixed.solve(length, reversed), "part 1 a size_t, part 2 a string");
        // mixed.solve(length, [](const Lines&) { return 2.5; });     // compiler error: a number or a text
    }

    /* --- `test_board` --- Positions with arithmetic; a board that knows what is on it and what is off it. */
    void test_board() {
        print_function_header();

        using aoc::Board, aoc::RC;
        const RC a{1, 2};
        const RC b{3, 5};
        check(b - a == RC{2, 3} && a + (b - a) == b, "b - a is the step from a to b, a + step is b");
        check(RC{0, 1}.turned() == RC{1, 0} && RC{1, 0}.turned() == RC{0, -1}, "turned: right to down, down to left");
        check(RC{0, 1}.turned().turned().turned().turned() == RC{0, 1}, "four turns: the same step");
        check(3 * RC{0, 1} == RC{0, 3} && a + 2 * (b - a) == RC{5, 8}, "k * step: k steps");

        const Board board{Lines{"#.", ".#", "##"}};
        check(board.rows() == 3 && board.cols() == 2 && board[2, 0] == '#' && board[RC{0, 1}] == '.', "size, cells");
        check(board.is(RC{1, 1}, '#') && !board.is(RC{1, 2}, '#') && !board.is(RC{-1, 0}, '#'),
              "is: false off the board - right of it, above it");
        check(board.positionsOf('#') == vector<RC>{{0, 0}, {1, 1}, {2, 0}, {2, 1}}, "positionsOf: row by row");
        check(Board{Lines{}}.cols() == 0 && Board{Lines{}}.positionsOf('#').empty(), "an empty board: no columns");
        check_throws<std::invalid_argument>([] { Board{Lines{"##", "#"}}; }, "lines must be equal");

        aoc::Grid<int> ids{2, 3, -1};
        ids[1, 2] = 7;
        check(ids.rows() == 2 && ids.cols() == 3 && ids[RC{1, 2}] == 7 && ids.positionsOf(-1).size() == 5,
              "a Grid<int>: 2 rows, 3 cols, filled with -1, one set");
        check(board.neighbours(RC{0, 0}) == vector<RC>{{0, 1}, {1, 0}}, "neighbours of a corner: only 2 on the grid");
        check(board.neighbours(RC{1, 0}, true).size() == 5, "with diagonals: 5 of 8 around the middle of an edge");
    }

    /* --- `test_graph` --- A graph of nodes, and steps from a start - in a graph, and in a maze on a grid. */
    void test_graph() {
        print_function_header();

        using aoc::Graph, aoc::Board, aoc::RC, aoc::distancesFrom;
        Graph<int> g{};
        g.addEdge(1, 2);
        g.addEdge(2, 3);
        g.addEdge(3, 1);
        g.addEdge(3, 4);
        g.addArc(4, 5);
        check(g.size() == 5 && g.degree(3) == 3 && g.degree(5) == 0, "5 nodes, 3 has 3 neighbours, 5 none (arc)");
        check(distancesFrom(g, 1) == std::map<int, int>{{1, 0}, {2, 1}, {3, 1}, {4, 2}, {5, 3}}, "steps from 1");
        check(distancesFrom(g, vector{1, 4}).at(3) == 1 && distancesFrom(g, 5).size() == 1,
              "from 1 and 4 at once; from 5 nowhere - the arc goes one way");

        const Board maze{Lines{"S.#", ".##", "..E"}};
        const auto open{[&maze](const RC at) {
            return maze.neighbours(at) | std::views::filter([&maze](const RC n) { return maze[n] != '#'; });
        }};
        const auto steps{distancesFrom(open, RC{0, 0})};
        check(steps.at(RC{2, 2}) == 4 && !steps.contains(RC{0, 2}), "a maze: 4 steps to E, the walls never reached");
    }

    /* --- `test_solve_linear` --- */
    void test_solve_linear() {
        print_function_header();

        using aoc::Point2D, aoc::gaussianElimination, aoc::magnitude;
        using Matrix = vector<vector<double>>;
        const auto near{[](const auto a, const auto b) { return magnitude(a - b) < 1e-9; }};

        const auto x{gaussianElimination(Matrix{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}}, vector<double>{8, -11, -3})};
        check(x.size() == 3 && x[0] && x[1] && x[2] && near(*x[0], 2.0) && near(*x[1], 3.0) && near(*x[2], -1.0),
              "3 equations, 3 unknowns, double: 2, 3, -1");

        const auto p{gaussianElimination(Matrix{{1, 0, 0}, {0, 1, -1}, {2, 0, 0}},
                                         vector<Point2D>{{5, 5}, {1, 0}, {10, 10}})};
        check(p[0] && near(*p[0], Point2D{5, 5}) && !p[1] && !p[2],
              "Point2D: x0 = (5,5) determined, x1 - x2 = (1,0) leaves both free; a repeated equation is fine");

        check(near(Point2D{1, 2} + 2 * Point2D{3, 4} - Point2D{1, 1} / 0.5, Point2D{5, 8}), "Point2D: +, *, -, /");

        check_throws<std::runtime_error>(
            [] { (void)gaussianElimination(Matrix{{1}, {1}}, vector<Point2D>{{1, 1}, {2, 2}}); },
            "x0 = (1,1) and x0 = (2,2) contradict each other");
        check_throws<std::invalid_argument>([] { (void)gaussianElimination(Matrix{{1}}, vector<double>{1, 2}); },
                                            "2 right-hand sides for 1 equation");
    }

    /* --- `test_block` --- */
    void test_block() {
        print_function_header();

        check((readDataAsBlocks(example) | block(0)) == expected_blocks[0], "block 0 of a temporary - moved out");
        check((readDataAsBlocks(data_dir / "blocks.txt") | block(2)) == expected_blocks[2], "block 2 of a file");

        const Blocks all{readDataAsBlocks(example)};
        const Lines& numbers{all | block(1)};
        check(&numbers == &all[1], "block 1 of a named variable - a reference, not a copy");

        check(message_of([&all] { all | block(3); }) == "block(3): the input has 3 blocks",
              "a missing block: 'block(3): the input has 3 blocks'");
        check(message_of([] { readDataAsBlocks(data_dir / "empty.txt") | block(0); })
                  == "block(0): the input has 0 blocks", "an empty file has no block 0");
        check_throws<std::out_of_range>([] { readDataAsBlocks("1\n2\n"sv) | block(1); }, "one block, no block 1");
    }

    /* --- `test_line` --- */
    void test_line() {
        print_function_header();

        check((readData(example) | line(1)) == expected_blocks[0][1], "line 1 of a temporary - moved out");
        check((readDataAsBlocks(example) | block(2) | line(0)) == expected_blocks[2][0], "block 2, line 0");

        const Lines first{readData(example)};
        const string& second{first | line(1)};
        check(&second == &first[1], "line 1 of a named variable - a reference, not a copy");

        check(message_of([] { readData("1\n2\n"sv) | line(2); }) == "line(2): the block has 2 lines",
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

        check(toNumber("42") == 42, "42");
        check(toNumber(" -7\t") == -7, "negative, whitespace around");
        check(toNumber("+5") == 5, "a leading +");
        check(toNumber("9223372036854775807") == std::numeric_limits<Number>::max(), "the largest number_t");

        check_throws<std::invalid_argument>([] { toNumber("abc"); }, "'abc' throws invalid_argument");
        check_throws<std::invalid_argument>([] { toNumber("12x"); }, "'12x' throws, not 12");
        check_throws<std::invalid_argument>([] { toNumber(""); }, "'' throws");
        check_throws<std::invalid_argument>([] { toNumber("+-3"); }, "'+-3' throws");
        check_throws<std::out_of_range>([] { toNumber("9223372036854775808"); }, "one more throws out_of_range");
    }

    /* --- `test_numbers_in` --- */
    void test_numbers_in() {
        print_function_header();

        check(numbersIn("B is +17,-161 from A") == vector<Number>{17, -161}, "signs: + and -");
        check(numbersIn("A is at 10606,13707") == vector<Number>{10606, 13707}, "two, separated by a comma");
        check(numbersIn("Password start: 60") == vector<Number>{60}, "one, at the end");
        check(numbersIn("12abc34") == vector<Number>{12, 34} && numbersIn("3-4") == vector<Number>{3, -4},
              "at the start, glued to letters; '3-4' is 3 and -4");
        check(numbersIn("x-1") == vector<Number>{-1}, "a '-' in a word counts as a sign - trusting");
        check(numbersIn("").empty() && numbersIn("no digits - +").empty(), "none");
        check_throws<std::out_of_range>([] { (void)numbersIn("id 99999999999999999999"); }, "too large: throws");
    }

    /* --- `test_to_numbers` --- */
    void test_to_numbers() {
        print_function_header();

        const Blocks all{readDataAsBlocks(example)};
        check((readDataAsBlocks(example) | block(2) | toNumbers) == vector<Number>{1000, 2000, 3000},
              "one number per line");
        check((readData("7\n8\n"sv) | toNumbers) == vector<Number>{7, 8}, "readData, straight to numbers");
        check((split(all[1][2]) | toNumbers) == vector<Number>{-7, 800, 9000}, "the numbers within one line");

        vector<vector<Number>> rows{};
        for (const string& line : all | block(1)) {
            rows.push_back(split(line) | toNumbers);
        }
        check(rows == vector<vector<Number>>{{1, 2, 3}, {40, 50, 60}, {-7, 800, 9000}},
              "a block as rows of numbers");

        check(toNumbers(Lines{}).empty(), "called instead of piped: no texts, no numbers");
        check_throws<std::invalid_argument>([&all] { all | block(0) | toNumbers; }, "words throw");
    }

    /* --- `test_to_strings` --- */
    void test_to_strings() {
        print_function_header();

        check((split("a bb  ccc") | toStrings) == Lines{"a", "bb", "ccc"}, "the parts of a line, owning");

        Lines words{};
        {
            const string line{"x y"};
            words = split(line) | toStrings;
        }                                           // the line is gone - its views would dangle, the copies do not
        check(words == Lines{"x", "y"}, "the strings outlive the line");

        const Lines all{readDataAsBlocks(example) | std::views::join | toStrings};
        check(all.size() == 9 && all.front() == "alpha beta gamma" && all.back() == "3000", "the lines of all blocks");
        check(toStrings(vector<string_view>{}).empty(), "called instead of piped: nothing, no strings");
    }

    /* --- `test_pipes` --- `asNumbers`, `toVector` and `sum`. */
    void test_pipes() {
        print_function_header();

        const Blocks all{readDataAsBlocks(example)};
        check((all | block(2) | asNumbers | toVector) == vector<Number>{1000, 2000, 3000}, "a block as numbers");
        check((all | block(2) | asNumbers | sum) == 6000, "a block, summed");
        check((split(all[1][2]) | asNumbers | sum) == 9793, "a line, summed");
        check((readData("1\n2\n3\n"sv) | asNumbers | sum) == 6, "from a temporary - nothing dangles");
        check((all[0] | toVector) == all[0] && toVector(all[2]) == all[2], "to_vector, piped and called");

        check((vector{2'000'000'000, 2'000'000'000} | sum) == 4'000'000'000, "ints, summed beyond int");
        check((split("3000000000 3000000000") | asNumbers | sum) == 6'000'000'000, "beyond int, too");
        check((Lines{} | asNumbers | sum) == 0 && (Lines{} | asNumbers | toVector).empty(), "nothing sums to 0");
        // const auto total{vector{1.5, 2.5} | sum};    // compiler error: no match for `|` - only integers

        const auto lazy{all[0] | asNumbers};           // words - but nothing is converted yet
        check(true, "as_numbers on words: no exception, it is lazy");
        check_throws<std::invalid_argument>([&lazy] { lazy | sum; }, "... until the sum iterates");
    }

    /* --- `test_sorted` --- */
    void test_sorted() {
        print_function_header();

        check((split("3 1 2") | toNumbers | sorted) == vector<Number>{1, 2, 3}, "ascending by default");
        check((split("3 1 2") | toNumbers | sorted(std::ranges::greater{})) == vector<Number>{3, 2, 1},
              "sorted(greater) - descending");
        check((split("3 -4 2") | toNumbers | sorted([](const Number a, const Number b) {
                  return std::abs(a) < std::abs(b); })) == vector<Number>{2, 3, -4}, "any comparison, here by size");
        check((split("b a c") | toStrings | sorted) == Lines{"a", "b", "c"}, "strings, too");
        check((split("3 -1 2") | asNumbers | sorted) == vector<Number>{-1, 2, 3}, "from a view");

        const vector<Number> original{3, 1, 2};
        check(sorted(original) == vector<Number>{1, 2, 3} && original == vector<Number>{3, 1, 2},
              "called - a sorted copy, the original stays");
        check((split("2 1") | toNumbers | sorted | sum) == 3, "more may follow");
    }

    /* --- `test_to_string` --- */
    void test_to_string() {
        print_function_header();

        const vector<Number> numbers{1, 2, 3};
        check(toString(numbers) == "[1,2,3]", "[1,2,3]");
        check(toString(numbers, "<", ">") == "<1,2,3>", "<1,2,3> - other brackets");
        check(toString(numbers, "", "") == "1,2,3", "1,2,3 - none at all");
        check(toString(vector<Number>{}) == "[]", "empty: []");
        check(toString(split("x y")) == "[x,y]" && toString(Lines{"ab", "c"}) == "[ab,c]", "strings stay strings");
        check(toString(vector<vector<Number>>{{1, 2}, {3}}) == "[[1,2],[3]]", "nested: [[1,2],[3]]");
        check(toString(readDataAsBlocks("a\n\nb c"sv)) == "[[a],[b c]]", "blocks: [[a],[b c]]");
        check(toString(numbers | std::views::filter([](const Number x) { return x % 2 == 1; })) == "[1,3]",
              "a filter view - not iterable through const&");
        check(toString(split("3 1 2") | toNumbers | sorted) == "[1,2,3]", "around a pipeline");

        check(toString(vector<std::pair<Number, string>>{{1, "a"}, {2, "b"}}) == "[(1,a),(2,b)]",
              "pairs: [(1,a),(2,b)]");

        using std::to_string, aoc::toString;       // side by side - both functions, in the same scope: a lone
                                                    // `using std::to_string;` here would hide the outer one
        check(to_string(42) == "42" && toString(numbers) == "[1,2,3]", "std::to_string still works");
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
    test_prepare();
    test_input();
    test_prepare_parts();
    test_answers();
    test_board();
    test_graph();
    test_solve_linear();
    test_block();
    test_line();
    test_split();
    test_to_number();
    test_numbers_in();
    test_to_numbers();
    test_to_strings();
    test_pipes();
    test_sorted();
    test_to_string();

    cout << '\n' << (failures == 0 ? "all checks passed" : std::to_string(failures) + " check(s) FAILED") << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
