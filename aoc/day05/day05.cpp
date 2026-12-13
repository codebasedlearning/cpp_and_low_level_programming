// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 20946, .part2 = 38466243}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 4268, .part2 = 35332647}},                       // example 1, part 1
};

//---

// instead of inheritance collect them as operations (std::variant also would be an approach)
using Operation = function<string(string)>;
using Operations = vector<Operation>;

constexpr size_t maxDigits{4};

// the display shows at most `maxDigits` digits - a longer result is not taken
static string ifFits(string next, string display) {
    return next.size() <= maxDigits ? next : display;
}

// all ops as regex
static Operation opOf(const string& token) {
    static const regex append{R"((\d+))"};                 // [9]
    static const regex times{R"(\*(\d+))"};                // [*9]
    static const regex divide{R"(/(\d+))"};                // [/2]
    static const regex replace{R"((\d+)->(\d+))"};         // [1->9]

    if (token == "oct") {
        return [](const string& display) {
            return ifFits((ostringstream() << std::oct << stoll(display)).str(), display);
        };
    }
    if (token == "bksp") {
        return [](string display) {
            if (!display.empty()) display.pop_back();
            if (display.empty()) display = "0";
            return display;
        };
    }
    if (const auto g{tryCaptures(token, append)}) {
        return [digits = (*g)[1]](const string& display) {
            return ifFits(display == "0" ? digits : display + digits, display);
        };
    }
    if (const auto g{tryCaptures(token, times)}) {
        return [n = stoll((*g)[1])](const string& display) {
            return ifFits(to_string(stoll(display) * n), display);
        };
    }
    if (const auto g{tryCaptures(token, divide)}) {
        return [n = stoll((*g)[1])](const string& display) {
            return ifFits(to_string(stoll(display) / n), display);
        };
    }
    if (const auto g{tryCaptures(token, replace)}) {
        return [from = (*g)[1], to = (*g)[2]](string display) {
            for (size_t pos{display.find(from)}; pos != string::npos; pos = display.find(from, pos + to.size())) {
                display.replace(pos, from.size(), to);
            }
            return to_string(stoll(display));          // no leading zeros: "05" -> "5", "00" -> "0"
        };
    }
    throw std::invalid_argument{"unknown token: [" + token + "]"};
}

// all ops
static Operations opsOf(const string& expression) {
    static const regex token{R"(\[([^\]]*)\])"};
    Operations ops{};
    for (auto it{sregex_iterator(expression.begin(), expression.end(), token)}; it != sregex_iterator{}; ++it) {
        ops.push_back(opOf((*it)[1].str()));
    }
    return ops;
}

// breadth-first, reachable states
static unordered_set<string> within(const Operations& ops, const string& start, const size_t stopAt) {
    unordered_set seen{start};
    vector frontier{start};
    for (size_t i{0}; i < stopAt && !frontier.empty(); ++i) {
        vector<string> items{};
        for (const string& s : frontier) {
            for (const Operation& op : ops) {
                // note: insert returns a pair, an iterator to the element and, if the value was new
                if (string item{op(s)}; seen.insert(item).second) items.push_back(std::move(item));
            }
        }
        frontier = std::move(items);
    }
    return seen;
}

static Number countResults(const Operations& ops, const size_t stopAt = std::numeric_limits<size_t>::max()) {
    return within(ops, "0", stopAt) | toNumbers | sum;
}

// at most 3 presses
static Number part1(const Operations& ops) {
    return countResults(ops, 3);
}

// press until nothing changes any more
static Number part2(const Operations& ops) {
    return countResults(ops);
}

/*
AOC Day 5 – I (input.txt)
Input   | 0.032833000ms
Prepare | 0.033000000ms
Part 1: 20946 | ok | 0.019917000ms
Part 2: 38466243 | ok | 3.955417000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .input([](const Lines& lines) { return lines | line(0); })
        .prepare(opsOf)
        .solve(part1, part2);
    return 0;
}
