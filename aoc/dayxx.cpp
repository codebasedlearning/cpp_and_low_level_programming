// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = unknown, .part2 = unknown}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = unknown, .part2 = unknown}},                     // example 1 - answers shown with '?'
};

//---

// ...
static Number part1(const Lines& /*lines*/) {
    return 0;
}

// ...
static Number part2(const Lines& /*lines*/) {
    return 0;
}

int main() {
    puzzles.pick(day_number, "E1")
        .solve(part1, part2);
    return 0;
}
