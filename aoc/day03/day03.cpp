// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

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
static Number countSquares(const Board& board, const Select selected) {
    Number squares{0};
    for (const auto trees{board.positionsOf('#')}; const RC a : trees) {
        for (const RC b : trees) {
            const RC edge{b - a};
            if (!selected(edge)) continue;
            if (const RC side{edge.turned()}; board.is(a + side, '#') && board.is(b + side, '#')) {
                ++squares;
            }
        }
    }
    return squares;
}

// squares along the grid
static Number part1(const Board& board) {
    return countSquares(board, [](const RC edge) { return edge.row == 0 && edge.col > 0; });
}

// all squares, also turned
static Number part2(const Board& board) {
    return countSquares(board, [](const RC edge) { return edge.row >= 0 && edge.col > 0; });
}

/*
AOC Day 3 – Sample 0
Input   | 0.106792000ms
Prepare | 0.012000000ms
Part 1: 380 | ok | 1.132917000ms
Part 2: 1980 | ok | 3.119750000ms
*/
int main() {
    constexpr auto day{3};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .prepare([](const Lines& lines) { return Board{lines}; })
        .solve(part1, part2);

    return 0;
}
