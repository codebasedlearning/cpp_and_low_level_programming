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
    //Puzzle{.data = data_dir / "input.txt", .part1 = 380, .part2 = 1980},    // sample 0
    Puzzle{.data = R"(
#..#
.##.
.##.
#..#
)"sv, .part1 = 2, .part2 = -1},             // sample 1, part 1
};

//---

// ...
static Number part1(const Board& grid) {
    return 0;
}

// ...
static Number part2(const Board& grid) {
    return 0;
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
