// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <algorithm>
#include <optional>
#include <ostream>
#include <vector>
#include <aoc/input.hpp>

/*
 * Intervals of whole numbers
 */

namespace aoc {

    using std::vector;

    // the numbers first, first + 1, ..., last - both included; printed as [first..last]
    struct Interval {
        Number first;
        Number last;

        [[nodiscard]] Number size() const { return last - first + 1; }
        [[nodiscard]] bool contains(const Number x) const { return first <= x && x <= last; }

        auto operator<=>(const Interval&) const = default;     // sorted by `first`, then `last`
        friend std::ostream& operator<<(std::ostream& os, const Interval& i) {
            return os << '[' << i.first << ".." << i.last << ']';
        }
    };

    // the numbers in both - or nothing, if they have none in common
    [[nodiscard]] inline std::optional<Interval> overlap(const Interval a, const Interval b) {
        const Interval both{std::max(a.first, b.first), std::min(a.last, b.last)};
        return both.first <= both.last ? std::optional{both} : std::nullopt;
    }

    // sorted, and intervals that overlap or touch joined into one: [0..5] [3..8] -> [0..8], [0..5] [6..9] -> [0..9]
    [[nodiscard]] inline vector<Interval> merged(vector<Interval> intervals) {
        std::ranges::sort(intervals);
        vector<Interval> result{};
        for (const Interval i : intervals) {
            if (!result.empty() && i.first <= result.back().last + 1) {
                result.back().last = std::max(result.back().last, i.last);
            } else {
                result.push_back(i);
            }
        }
        return result;
    }

    // how many numbers the intervals hold - each number once, if they are merged (or do not overlap)
    [[nodiscard]] inline Number totalSize(const vector<Interval>& intervals) {
        Number total{0};
        for (const Interval i : intervals) {
            total += i.size();
        }
        return total;
    }

}
