// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <iostream>
#include <algorithm>
#include <array>
#include <filesystem>
#include <string_view>

using std::cout, std::string_view, std::array;
using std::operator""sv;
using std::ranges::max_element;

#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::Lines, aoc::Puzzle, aoc::line;

//---

const std::filesystem::path data_dir{AOC_DAY_DIR};

const array puzzles{
     Puzzle{.data = data_dir / "input.txt", .part1 = 3625, .part2 = 6007},
     Puzzle{.data = R"(
obbvb
 )"sv, .part1 = 16, .part2 = -1},           // example 1, part 1
    Puzzle{.data = R"(
roygbv
 )"sv, .part1 = 11, .part2 = -1},           // example 2, part 1
    Puzzle{.data = R"(
rybryb
 )"sv, .part1 = -1, .part2 = 32},           // example 3, part 2
    Puzzle{.data = R"(
vrvbvg
 )"sv, .part1 = -1, .part2 = 33},           // example 4, part 2
};

//---

constexpr string_view colors{"roygbv"};     // repeating pattern roygbvroygbv
constexpr int n_colors{colors.size()};

// the index of each color, by its character (same as some sort of map char->dist)
// we assume correct input here: any other character gets index 0 - it would count as 'r'
constexpr auto index_of{[] {
    array<int, 256> table{};
    for (size_t i{0}; i < n_colors; ++i) {
        table[static_cast<unsigned char>(colors[i])] = static_cast<int>(i);
    }
    return table;
}()};

static constexpr int distance(const char from, const char to) {
    const int n_from = index_of[static_cast<unsigned char>(from)];
    const int n_to = index_of[static_cast<unsigned char>(to)];
    return (n_to - n_from + n_colors - 1) % n_colors + 1;
}

static Number part1(const string_view program) {
    // simply add distances
    Number result{0};
    char from = 'r';
    for (const auto to: program) {
        result += distance(from,to);
        from = to;
    }
    return result;
}

static Number part2(const string_view program) {
    // build table with char counters as it only matters how many are left, not their position
    array<int, 256> left{};
    for (const char c: program) {
        ++left[static_cast<unsigned char>(c)];
    }

    // we can rearrange the program and use part 1 or add all remaining occurrences from the table
    Number result{0};
    char from{'r'};
    for (size_t step{0}; step<program.size(); ++step) {
        const char to{*max_element(colors, {}, [&](const char c) {
            return left[static_cast<unsigned char>(c)] > 0 ? distance(from, c) : 0;
        })};
        --left[static_cast<unsigned char>(to)];
        result += distance(from, to);
        from = to;
    }
    return result;
}

int main() {
    constexpr auto day{2};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day,sample)
        .input([](const Lines& lines) { return lines | line(0); })
        .solve(part1, part2);

    return 0;
}
