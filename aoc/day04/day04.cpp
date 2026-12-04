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

using std::cout, std::vector, std::pair, std::map, std::array, std::size_t, std::string, std::string_view, std::set;
using std::operator""sv;
using std::ranges::sort, std::views::filter, std::ranges::to, std::views::iota, std::views::transform;

#include "aoc/board.hpp"
#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::toString, aoc::toNumbers, aoc::Puzzle, aoc::Number, aoc::block, aoc::Lines;
using aoc::Board, aoc::RC;

//---

const std::filesystem::path data_dir{AOC_DAY_DIR};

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

// first try
//
// static Number sum_codes_up(const Lines& codes) {
//     Number total_length{0};
//     for (const auto& code : codes) {
//         for (size_t len{1}; len <= code.size(); ++len) {                    // check all possible length
//             string req_code{code};
//             bool is_ok{true};
//             for (size_t pos{len}; pos < req_code.size(); ++pos) {           // remaining positions
//                 const auto pos0{pos % len};                                 // pos in start pattern
//                 const auto c0{req_code[pos0]};
//                 const auto c{req_code[pos]};
//                 if (c0 == '?') { req_code[pos0] = c; }                      // c is required here
//                 else if (c != '?' && c0 != c) { is_ok = false; break;}      // does not fit
//             }
//             if (is_ok) {
//                 total_length += static_cast<Number>(len);
//                 break;
//             }
//         }
//     }
//     return total_length;
// }

// refactored

static bool fits(const string_view code, const size_t len) {
    string req_code(code.substr(0, len));
    for (size_t pos{len}; pos < code.size(); ++pos) {
        char& c0{req_code[pos % len]};
        const auto c{code[pos]};
        if (c == '?') continue;
        if (c0 == '?') c0 = c;                                  // c is required here
        else if (c0 != c) return false;
    }
    return true;
}

static size_t shortest_period(const string_view code) {
    for (size_t len{1}; len < code.size(); ++len) {
        if (fits(code, len)) return len;
    }
    return code.size();
}

// ...
static Number part1(const Lines& codes) {
    return codes | std::views::transform(shortest_period) | aoc::sum;
}

// ...
static Number part2(const Lines& codes) {
    return codes | std::views::transform(shortest_period) | aoc::sum;
}

int main() {
    constexpr auto day{4};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day,sample)
        // .prepare1([](const Lines& lines) { return lines; })
        .prepare2([](const Lines& lines) { return Lines{lines | std::views::join | to<string>()}; })
        .solve(part1, part2);

    return 0;
}
