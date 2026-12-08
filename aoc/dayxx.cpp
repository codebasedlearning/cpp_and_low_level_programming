// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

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
static Number part1(const Lines& lines) {
    return 0;
}

// ...
static Number part2(const Lines& lines) {
    return 0;
}

int main() {
    constexpr auto day{3};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day,sample)
        .prepare([](Lines lines) { return lines; })
        .solve(part1, part2);

    return 0;
}
