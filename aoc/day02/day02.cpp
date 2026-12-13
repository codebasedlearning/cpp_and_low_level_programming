// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 3625, .part2 = 6007}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 16, .part2 = -1}},                               // example 1, part 1
    {"E2", {.file = data_dir / "input_sample2.txt", .text = R"(
)"sv, .part1 = 11, .part2 = -1}},                               // example 2, part 1
    {"E3", {.file = data_dir / "input_sample3.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 32}},                               // example 3, part 2
    {"E4", {.file = data_dir / "input_sample4.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 33}},                               // example 4, part 2
};

//---

constexpr string_view colors{"roygbv"};     // repeating pattern roygbvroygbv
constexpr int nColors{colors.size()};

// the index of each color, by its character (same as some sort of map char->dist)
// we assume correct input here: any other character gets index 0 - it would count as 'r'
constexpr auto indexOf{[] {
    array<int, 256> table{};
    for (size_t i{0}; i < nColors; ++i) {
        table[static_cast<unsigned char>(colors[i])] = static_cast<int>(i);
    }
    return table;
}()};

static constexpr int distance(const char from, const char to) {
    const int nFrom{indexOf[static_cast<unsigned char>(from)]};
    const int nTo{indexOf[static_cast<unsigned char>(to)]};
    return (nTo - nFrom + nColors - 1) % nColors + 1;
}

static Number part1(const string_view program) {
    // simply add distances
    Number result{0};
    char from{'r'};
    for (const char to : program) {
        result += distance(from, to);
        from = to;
    }
    return result;
}

static Number part2(const string_view program) {
    // build table with char counters as it only matters how many are left, not their position
    array<int, 256> left{};
    for (const char c : program) {
        ++left[static_cast<unsigned char>(c)];
    }

    // we can rearrange the program and use part 1 or add all remaining occurrences from the table
    Number result{0};
    char from{'r'};
    for (size_t step{0}; step < program.size(); ++step) {
        const char to{*max_element(colors, {}, [&](const char c) {
            return left[static_cast<unsigned char>(c)] > 0 ? distance(from, c) : 0;
        })};
        --left[static_cast<unsigned char>(to)];
        result += distance(from, to);
        from = to;
    }
    return result;
}

/*
AOC Day 2 – I (input.txt)
Input   | 0.031041000ms
Part 1: 3625 | ok | 0.000334000ms
Part 2: 6007 | ok | 0.015583000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .input([](const Lines& lines) { return lines | line(0); })
        .solve(part1, part2);
    return 0;
}
