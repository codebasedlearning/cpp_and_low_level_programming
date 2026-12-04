// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <iostream>
#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <utility>
#include <vector>

using std::cout, std::vector, std::pair, std::map, std::array, std::size_t;
using std::operator""sv;
using std::ranges::sort;

#include "aoc/board.hpp"
#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::toString, aoc::toNumbers, aoc::Puzzle, aoc::Number, aoc::block, aoc::Lines;
using aoc::Board, aoc::RC;

//---

const std::filesystem::path data_dir{AOC_DAY_DIR};

const array puzzles{
    Puzzle{.data = data_dir / "input.txt", .part1 = 380, .part2 = 1980},    // sample 0
    Puzzle{.data = R"(
#..#
.##.
.##.
#..#
)"sv, .part1 = 2, .part2 = -1},             // sample 1, part 1
    Puzzle{.data = R"(
#####
#####
#####
#####
#####
)"sv, .part1 = 30, .part2 = -1},            // sample 2, part 1
    Puzzle{.data = R"(
.#...
....#
.....
#....
...#.)"sv, .part1 = -1, .part2 = 1},        // sample 3, part 2
    Puzzle{.data = R"(
#.###
.##.#
##.##
.#.#.
.##.#
)"sv, .part1 = -1, .part2 = 5},             // sample 4, part 2
    Puzzle{.data = R"(
#######
#######
#######
#######
#######
#######
#######
)"sv, .part1 = -1, .part2 = 196},           // sample 5, part 2
};

//---

// Counts the squares with a tree at each corner. The selector decides if turned squares
// are taken into account.
// Pairs are ordered, but we omit to optimize the inner loop any further for sake of simplicity.
template <typename Select>
static Number count_squares(const Board& board, const Select selected) {
    Number squares{0};
    for (const auto trees{board.positionsOf('#')}; const RC a: trees) {
        for (const RC b: trees) {
            const RC edge{b-a};
            if (!selected(edge)) continue;
            if (const RC side{edge.turned()}; board.is(a+side, '#') && board.is(b+side, '#')) {
                ++squares;
            }
        }
    }
    return squares;
}

// squares along the grid
static Number part1(const Board& board) {
    return count_squares(board, [](const RC edge) { return edge.row == 0 && edge.col > 0; });
}

// all squares, also turned
static Number part2(const Board& board) {
    return count_squares(board, [](const RC edge) { return edge.row >= 0 && edge.col > 0; });
}

int main() {
    constexpr auto day{3};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day,sample)
        .prepare([](Lines lines) { return Board{std::move(lines)}; })
        .solve(part1, part2);

    return 0;
}
