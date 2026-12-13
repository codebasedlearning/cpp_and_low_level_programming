// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 7936, .part2 = 1532}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 16, .part2 = -1}},                               // example 1, part 1 | 3 2 5 ovyvo 4 1 1
    {"E2", {.file = data_dir / "input_sample2.txt", .text = R"(
)"sv, .part1 = -1, .part2 = 16}},                               // example 2, part 2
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
AOC Day 4 – I (input.txt)
Input   | 0.218459000ms
Part 1: 7936 | ok | 0.118292000ms
Prep 2  | 0.040666000ms
Part 2: 1532 | ok | 0.168000000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .prepare2([](const Lines& lines) { return lines | join | to<string>(); })
        .solve(part1, part2);
    return 0;
}
