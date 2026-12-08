// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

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
    smatch m{};
    if (regex_match(token, m, append)) {
        return [digits = m[1].str()](const string& display) {
            return ifFits(display == "0" ? digits : display + digits, display);
        };
    }
    if (regex_match(token, m, times)) {
        return [n = stoll(m[1].str())](const string& display) {
            return ifFits(to_string(stoll(display) * n), display);
        };
    }
    if (regex_match(token, m, divide)) {
        return [n = stoll(m[1].str())](const string& display) {
            return ifFits(to_string(stoll(display) / n), display);
        };
    }
    if (regex_match(token, m, replace)) {
        return [from = m[1].str(), to = m[2].str()](string display) {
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
AOC Day 5 – Sample 0
Input   | 0.032292000ms
Prepare | 0.029666000ms
Part 1: 20946 | ok | 0.018375000ms
Part 2: 38466243 | ok | 3.508209000ms
*/
int main() {
    constexpr auto day{5};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .input([](const Lines& lines) { return lines | line(0); })
        .prepare(opsOf)
        .solve(part1, part2);

    return 0;
}
