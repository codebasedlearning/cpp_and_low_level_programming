// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <cassert>
#include "aoc/aoc.hpp"

//---

const array puzzles{
    Puzzle{.data = data_dir / "input.txt", .part1 = 65837772, .part2 = 49776384},
    Puzzle{.data = data_dir / "input_example.txt", .part1 = 186276, .part2 = 193050},
    Puzzle{.data = R"(
5
3
5
7
3
5
9
)"sv, .part1 = 105, .part2 = 189},
}; // 5:3 3:2 7:1 9:1 => 5*3*7=105, 3*7*9=189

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
AOC Day 1 – Sample 0
Input   | 0.108625000ms
Prepare | 0.133833000ms
Part 1: 65837772 | ok | 0.000042000ms
Part 2: 49776384 | ok | 0.000000000ms
*/
int main() {
    constexpr auto day{1};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .prepare([](const Lines& lines) { return frequenciesOf(lines | toNumbers); })
        .solve(part1, part2);

    return 0;
}
