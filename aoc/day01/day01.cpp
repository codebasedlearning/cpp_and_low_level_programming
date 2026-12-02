// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <iostream>
#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <map>
#include <utility>
#include <vector>

using std::cout, std::vector, std::pair, std::map, std::array;
using std::operator""sv;
using std::ranges::sort;

#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::number_t, aoc::to_string, aoc::to_numbers, aoc::puzzle;

//---

constexpr auto day = 1;
const std::filesystem::path data_dir{AOC_DAY_DIR};

const array inputs{
    puzzle{.data = data_dir / "input.txt", .part1 = 65837772, .part2 = 49776384},
    puzzle{.data = data_dir / "input_example.txt", .part1 = 186276, .part2 = 193050},
    puzzle{.data = R"(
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

using frequencies = vector<pair<number_t, number_t>>;

static frequencies prepare(const vector<number_t>& numbers) {
    map<number_t, number_t> counts{};
    for (const number_t x : numbers) {
        ++counts[x];
    }
    frequencies result(counts.begin(), counts.end());
    sort(result, {}, [](const auto& p) { return pair{-p.second, p.first}; });
    return result;
}

static number_t part1(const frequencies& f) {
    assert(f.size() >= 3);
    return f[0].first * f[1].first * f[2].first;
}

static number_t part2(const frequencies& f) {
    assert(f.size() >= 3);
    const auto n{f.size()};
    return f[n - 1].first * f[n - 2].first * f[n - 3].first;
}

int main() {
    constexpr auto current{0};
    const auto& puzzle{inputs[current]};

    cout << "AOC Day " << day << " – Input " << current << '\n';

    const auto numbers{puzzle.read() | to_numbers};
    const frequencies data{prepare(numbers)};
    puzzle.solve(data, part1, part2);

    return 0;
}
