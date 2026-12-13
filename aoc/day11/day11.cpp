// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <numeric>

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt",
           .part1 = 11223038, .part2 = 157523398050348}},       // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 3545, .part2 = 40}},                             // example 1, part 1
};

//---

/*
main idea: start with acc=[2026] and collect possible intervalls to reach acc (then merge intervalls);
iterate in reverse order with inverted ops (undone)
                                       [2026]
acc = acc + -359                    => [2385]
acc = 4769 - acc if acc < 2385      => [2384, 2385]
acc = acc + -1 if acc < 2384        => [2384, 2385]
acc = 4765 - acc if acc < 2382      => [2380, 2381], [2384, 2385]
acc = acc + 1 if acc > 2380         => [2380], [2383, 2384]
etc.
*/

struct Instruction {
    enum class Op { addTo, subFrom };
    enum class Condition { always, less, greater };

    Op op;
    Number value;
    Condition condition;
    Number limit;

    [[nodiscard]] bool holds(const Number acc) const {
        switch (condition) {
            case Condition::less:
                return acc < limit;
            case Condition::greater:
                return acc > limit;
            default: // always
                return true;                // or std::unreachable
        }
    }

    [[nodiscard]] Number operator()(const Number acc) const {
        if (!holds(acc)) return acc;
        switch (op) {
            case Op::addTo:
                return acc + value;
            case Op::subFrom:
                return value - acc;
        }
        std::unreachable();
    }

    // the other way round: all numbers x with (this op), i.e. (*this)(x) in r:
    // - where the condition does not hold, x stays x
    // - where it holds, the operation is undone on r
    [[nodiscard]] vector<Interval> inverse(const Interval rg) const {
        constexpr Number low{std::numeric_limits<Number>::min()};
        constexpr Number high{std::numeric_limits<Number>::max()};
        const Interval holdsFor{condition == Condition::greater ? limit + 1 : low,
                             condition == Condition::less ? limit - 1 : high};
        using aoc::overlap;
        vector<Interval> result{};
        if (condition == Condition::less) {                 // stays: acc >= limit
            if (const auto stays{overlap(rg, {limit, high})}) {
                result.push_back(*stays);
            }
        } else if (condition == Condition::greater) {       // stays: acc <= limit
            if (const auto stays{overlap(rg, {low, limit})}) {
                result.push_back(*stays);
            }
        }
        const Interval undone{op == Op::addTo ? Interval{rg.first - value, rg.last - value}
                                           : Interval{value - rg.last, value - rg.first}};
        if (const auto moved{overlap(undone, holdsFor)}) {
            result.push_back(*moved);
        }
        return result;
    }
};

static Instruction parseLine(const string& line) {
    static const regex pattern{R"(acc = (?:acc \+ (-?\d+)|(-?\d+) - acc)(?: if acc ([<>]) (-?\d+))?)"};
    const auto group{captures(line, pattern)};                  // an error with the line, if it does not match
    const bool add{!group[1].empty()};                          // group 1: acc + value, group 2: value - acc
    return {.op = add ? Instruction::Op::addTo : Instruction::Op::subFrom,
            .value = toNumber(add ? group[1] : group[2]),
            .condition = group[3].empty() ? Instruction::Condition::always
                         : group[3] == "<" ? Instruction::Condition::less
                                           : Instruction::Condition::greater,
            .limit = group[4].empty() ? 0 : toNumber(group[4])};
}

// for part 1
static Number endsIn(const vector<Instruction>& program, const Number start) {
    return std::ranges::fold_left(program, start, [](const Number acc, const Instruction& i) { return i(acc); });
}

// for part 2: run the programm backwards, see above; note: pipes are crazy...
static vector<Interval> startsFor(const vector<Instruction>& program, const Number end) {
    const auto step{[](const vector<Interval>& ranges, const Instruction& i) {
        return aoc::merged(ranges | transform([&i](const Interval r) { return i.inverse(r); }) | join | to<vector>());
    }};
    return std::ranges::fold_left(program | std::views::reverse, vector<Interval>{{end, end}}, step);
}

// start from a number
static Number part1(const vector<Instruction>& program) {
    return endsIn(program, 2026);
}

// collect all possible numbers as intervalls
static Number part2(const vector<Instruction>& program) {
    return startsFor(program,2026) | transform(&Interval::size) | sum;;
}

/*
AOC Day 11 – I (input.txt)
Input   | 0.058042000ms
Prepare | 0.288791000ms
Part 1: 11223038 | ok | 0.000875000ms
Part 2: 157523398050348 | ok | 17.987792000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .prepare([](const Lines& lines) { return lines | transform(parseLine) | to<vector>(); })
        .solve(part1, part2);
    return 0;
}
