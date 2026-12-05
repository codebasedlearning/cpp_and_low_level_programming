// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <iostream>
#include <algorithm>
#include <array>
#include <filesystem>
#include <vector>
#include <ranges>
#include <regex>
#include <functional>
#include <unordered_set>
#include <sstream>
#include <stdexcept>
#include <limits>
using std::cout, std::ostringstream, std::string, std::string_view, std::operator""sv;
using std::size_t, std::vector, std::pair, std::array, std::unordered_set;
using std::ranges::sort, std::ranges::to;
using std::views::filter, std::views::iota, std::views::transform, std::views::join;
using std::function, std::regex, std::regex_match, std::smatch;

#include "aoc/board.hpp"
#include "aoc/pipes.hpp"
#include "aoc/puzzle.hpp"
using aoc::Number, aoc::Puzzle, aoc::Board, aoc::RC, aoc::Lines;
using aoc::toString, aoc::toNumbers, aoc::block, aoc::line, aoc::sum;

//---

const std::filesystem::path data_dir{AOC_DAY_DIR};

const array puzzles{
    Puzzle{.data = data_dir / "input.txt", .part1 = 20946, .part2 = 38466243},    // sample 0
    Puzzle{.data = R"(
[9] [*9] [/2] [1->9] [oct] [bksp]
)"sv, .part1 = 4268, .part2 = 35332647},    // sample 1, part 1
};

//---

// instead of inheritance collect them as operations (std::variant also would be an approach)
using Operation = function<string(string)>;
using Operations = vector<Operation>;

// all ops as regex
static Operation opOf(const string& token) {
    constexpr size_t maxDigits{4};
    static const regex append{R"((\d+))"};                 // [9]
    static const regex times{R"(\*(\d+))"};                // [*9]
    static const regex divide{R"(/(\d+))"};                // [/2]
    static const regex replace{R"((\d+)->(\d+))"};         // [1->9]

    if (token == "oct") {
        return [](const string& display) {
            string next = (ostringstream() << std::oct << std::stoll(display)).str();
            return next.size()<=maxDigits ? next : display;
        };
    }
    if (token == "bksp") {
        return [](string display) {
            if (!display.empty()) display.pop_back();
            if (display.empty()) display="0";
            return display;
        };
    }
    smatch m{};
    if (regex_match(token, m, append)) {
        return [digits = m[1].str()](const string& display) {
            string next = display=="0" ? digits : display+digits;
            return next.size()<=maxDigits ? next : display;
        };
    }
    if (regex_match(token, m, times)) {
        return [n = std::stoll(m[1].str())](const string& display) {
            string next = std::to_string(std::stoll(display) * n);
            return next.size()<=maxDigits ? next : display;
        };
    }
    if (regex_match(token, m, divide)) {
        return [n = std::stoll(m[1].str())](const string& display) {
            string next = std::to_string(std::stoll(display) / n);
            return next.size()<=maxDigits ? next : display;
        };
    }
    if (regex_match(token, m, replace)) {
        return [from = m[1].str(), to = m[2].str()](string display) {
            for (size_t pos{display.find(from)}; pos != string::npos; pos = display.find(from, pos+to.size())) {
                display.replace(pos, from.size(), to);
            }
            if (std::stoll(display)==0) display = "0";
            return display;                 // assume only single digits, so length is preserved
        };
    }
    throw std::invalid_argument{"unknown token: ["+token+"]"};
}

// all ops
static Operations opsOf(const string& expression) {
    static const regex token{R"(\[([^\]]*)\])"};
    Operations ops{};
    for (auto it{std::sregex_iterator(expression.begin(), expression.end(), token)};
        it != std::sregex_iterator{}; ++it) {
        ops.push_back(opOf((*it)[1].str()));
    }
    return ops;
}

// breadth-first, reachable states
static unordered_set<string> within(const Operations& ops, const string& start, const size_t stop_at) {
    unordered_set seen{start};
    vector frontier{start};
    for (size_t i{0}; i<stop_at && !frontier.empty(); ++i) {
        vector<string> items{};
        for (const string& s: frontier) {
            for (const Operation& op: ops) {
                // note: insert returns a pair, an iterator to the element and, if the value was new
                if (string item{op(s)}; seen.insert(item).second) items.push_back(std::move(item));
            }
        }
        frontier = std::move(items);
    }
    return seen;
}

static Number count_results(const Operations& ops, const size_t stop_at=std::numeric_limits<size_t>::max()) {
    return within(ops, "0", stop_at) | toNumbers | sum;
}

// max. 3 press
static Number part1(const Operations& ops) {
    return count_results(ops,3);
}

// press until nothing changed anymore
static Number part2(const Operations& ops) {
    return count_results(ops);
}

/*
Input   | 0.032292000ms
Prepare | 0.029666000ms
Part 1: 20946 | ok | 0.018375000ms
Part 2: 38466243 | ok | 3.508209000ms
*/

int main() {
    constexpr auto day{5};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day,sample)
        .input([](const Lines& lines) { return lines | line(0); })
        .prepare([](const string& display) { return opsOf(display); })
        .solve(part1, part2);

    return 0;
}
