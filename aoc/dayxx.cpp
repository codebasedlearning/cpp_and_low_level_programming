// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <iostream>
#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <set>
#include <utility>
#include <vector>
#include <ranges>
using std::cout, std::string, std::string_view, std::operator""sv;
using std::size_t, std::vector, std::pair, std::map, std::array, std::set;
using std::ranges::sort, std::ranges::to;
using std::views::filter, std::views::iota, std::views::transform, std::views::join;

#include "aoc/board.hpp"
#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::Puzzle, aoc::Board, aoc::RC, aoc::Lines;
using aoc::toString, aoc::toNumbers, aoc::block, aoc::line, aoc::sum;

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
