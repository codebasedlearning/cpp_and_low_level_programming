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

#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::Lines, aoc::toString, aoc::toNumbers, aoc::Puzzle;

//---

constexpr auto day = 1;
const std::filesystem::path data_dir{AOC_DAY_DIR};

const array inputs{
    // puzzle{.data = data_dir / "input.txt", .part1 = 0, .part2 = 0},
    // puzzle{.data = data_dir / "input_example.txt", .part1 = 0, .part2 = 0},
    puzzle{.data = R"(
123
)"sv, .part1 = 0, .part2 = 0},
};

//---

static number_t part1() {
    return 0;
}

static number_t part2() {
    return 0;
}

int main() {
    constexpr auto day = 1;
    constexpr auto sample{0};

    // puzzles[sample]
    //     .intro(day,sample)
    //     .input([](const Lines& lines) { return lines | line(0); })
    //     .prepare([](const Lines& lines) { return frequenciesOf(lines | toNumbers); })
    //     .solve(part1, part2);

    return 0;
}
