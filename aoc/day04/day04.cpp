// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

const array puzzles{
    Puzzle{.data = data_dir / "input.txt", .part1 = 7936, .part2 = 1532},   // sample 0
    Puzzle{.data = R"(
rgbrgbrgbr
?rv
o??v???y
??bg?v??
??b?????
???
)"sv, .part1 = 16, .part2 = -1},            // sample 1, part 1 | 3 2 5 ovyvo 4 1 1
    Puzzle{.data = R"(
rro??
?g
?g???
??r?????
??g?
??
yy?v?o
???v
b?g??
?y??v?or
????r?o
??
?????
?r??v?r
)"sv, .part1 = -1, .part2 = 16},            // sample 2, part 2
};

//---

static bool fits(const string_view code, const size_t len) {
    string pattern(code.substr(0, len));
    for (size_t pos{len}; pos < code.size(); ++pos) {
        const auto c{code[pos]};
        if (c == '?') continue;
        if (char& c0{pattern[pos % len]}; c0 == '?') c0 = c;                                  // c is required here
        else if (c0 != c) return false;
    }
    return true;
}

static size_t shortestPeriod(const string_view code) {
    for (size_t len{1}; len < code.size(); ++len) {
        if (fits(code, len)) return len;
    }
    return code.size();
}

// sum the shortest period over all codes
static Number part1(const Lines& codes) {
    return codes | transform(shortestPeriod) | sum;
}

// same, but basically only one code (20000 chars)
static Number part2(const string& code) {
    return static_cast<Number>(shortestPeriod(code));
}

/*
AOC Day 4 – Sample 0
Input   | 0.219041000ms
Part 1: 7936 | ok | 0.123708000ms
Prep 2  | 0.040625000ms
Part 2: 1532 | ok | 0.164833000ms
*/
int main() {
    constexpr auto day{4};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .prepare2([](const Lines& lines) { return lines | join | to<string>(); })
        .solve(part1, part2);

    return 0;
}
