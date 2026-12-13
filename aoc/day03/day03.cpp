// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 380, .part2 = 1980}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 2, .part2 = -1}},                                // example 1, part 1
    {"E2", {.file = data_dir / "input_sample2.txt", .text = R"(
)"sv, .part1 = 30, .part2 = -1}},                               // example 2, part 1
    {"E3", {.file = data_dir / "input_sample3.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 1}},                                // example 3, part 2
    {"E4", {.file = data_dir / "input_sample4.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 5}},                                // example 4, part 2
    {"E5", {.file = data_dir / "input_sample5.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 196}},                              // example 5, part 2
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
AOC Day 3 – I (input.txt)
Input   | 0.102667000ms
Prepare | 0.013875000ms
Part 1: 380 | ok | 1.198042000ms
Part 2: 1980 | ok | 2.502417000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .prepare([](const Lines& lines) { return Board{lines}; })
        .solve(part1, part2);
    return 0;
}
