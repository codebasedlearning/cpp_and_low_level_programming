// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <cassert>
#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 65837772, .part2 = 49776384}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 186276, .part2 = 193050}},                       // example 1
    {"E2", {.file = data_dir / "input_sample2.txt", .text = R"(
)"sv, .part1 = 105, .part2 = 189}},                             // example 2
    {"E3", {.text = R"(
1
2
3
4
)"sv, .part1 = 6, .part2 = 24}},                                // example 3
};

//---

using Frequencies = vector<pair<Number, Number>>;               // (value, count)

static Frequencies frequenciesOf(const vector<Number>& numbers) {
    map<Number, Number> counts{};
    for (const Number x : numbers) {
        ++counts[x];
    }
    Frequencies result(counts.begin(), counts.end());
    sort(result, {}, [](const auto& p) { return pair{-p.second, p.first}; });
    return result;
}

static Number part1(const Frequencies& f) {
    assert(f.size() >= 3);
    return f[0].first * f[1].first * f[2].first;
}

static Number part2(const Frequencies& f) {
    assert(f.size() >= 3);
    const auto n{f.size()};
    return f[n - 1].first * f[n - 2].first * f[n - 3].first;
}

/*
AOC Day 1 – I (input.txt)
Input   | 0.101000000ms
Prepare | 0.127708000ms
Part 1: 65837772 | ok | 0.000083000ms
Part 2: 49776384 | ok | 0.000042000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .prepare([](const Lines& lines) { return frequenciesOf(lines | toNumbers); })
        .solve(part1, part2);
    return 0;
}
