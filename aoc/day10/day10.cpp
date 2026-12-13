// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include <cassert>

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt",
           .part1 = 33525596160, .part2 = 620928000}},          // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 48384, .part2 = 11424}},                         // example 1, part 1
};

//---

// if you need it: robots are all in line 1, shelters in second-to-last line, and,
// fortunately, they alternate
static pair<vector<RC>, vector<RC>> findStartsAndEnds(const Board& board) {
    const vector<RC> starts{board.positionsOf('@')};
    const vector<RC> ends{board.positionsOf('S')};
    assert(starts.size() == ends.size());
    return {starts,ends};
}

// number of steps from start to end or -1 if there is no way - breadth-first, on the cells that are no wall
static int findShortestPath(const Board& board, const RC start, const RC end) {
    const auto steps{aoc::distancesFrom(openNeighbours(board), start)};
    return steps.contains(end) ? steps.at(end) : -1;
}

// where all walkers are
using State = vector<RC>;

// all walkers one step into direction step (if no wall)
static State moved(const Board& board, State at, const RC step) {
    for (RC& p : at) {
        if (board[p + step] != '#') { p += step; }
    }
    return at;
}

// search is over states but all positions at once; a plain breadth-first search is too (large) slow;
// with A* the estimate is the largest distance of a single walker to its end computed once per walker
static int findShortestPath(const Board& board, const State& starts, const State& ends) {
    vector<map<RC, int>> toEnd{};                               // per walker the distance of each cell to its end
    for (const RC end : ends) {
        toEnd.push_back(aoc::distancesFrom(openNeighbours(board), end));
    }
    const auto estimate{[&toEnd](const State& at) {             // -1 for a walker that cannot reach its end
        int most{0};
        for (size_t i{0}; i < at.size(); ++i) {
            const auto found{toEnd[i].find(at[i])};
            if (found == toEnd[i].end()) {
                return -1;
            }
            most = std::max(most, found->second);
        }
        return most;
    }};
    if (estimate(starts) < 0) {
        return -1;
    }

    const auto commands{[&board](const State& at) {             // the four commands, one step each
        vector<pair<State, int>> next{};
        next.reserve(directions.size());
        for (const RC step : directions) {
            next.emplace_back(moved(board, at, step), 1);
        }
        return next;
    }};
    const auto allHome{[&ends](const State& at) { return at == ends; }};
    return static_cast<int>(aoc::shortestPath(commands, starts, allHome, estimate).value_or(-1));
}

// ...
static Number part1(const vector<Board>& boards) {
    const auto stepsOf{[](const Board& board) {
        const auto [starts, ends]{findStartsAndEnds(board)};
        return std::views::zip(starts, ends)
            | transform([&board](const auto& startEnd) {
                return Number{findShortestPath(board, std::get<0>(startEnd), std::get<1>(startEnd))};
              })
            | sum;
    }};
    // over all boards: the product
    return boards | transform(stepsOf) | product;
}

// ...
static Number part2(const vector<Board>& boards) {
    // per board: the steps of all walkers together - and over all boards the product
    return boards | transform([](const Board& board) {
               const auto [starts, ends]{findStartsAndEnds(board)};
               return Number{findShortestPath(board, starts, ends)};
           })
           | product;
}

/*
AOC Day 10 – I (input.txt)
Input   | 0.064792000ms
Prepare | 0.005000000ms
Part 1: 33525596160 | ok | 0.727208000ms
Part 2: 620928000 | ok | 167.109834000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .input(blocks)
        .prepare([](const Blocks& all) {
            return all | transform([](const Lines& b) { return Board{b}; }) | to<vector>();
        })
        .solve(part1, part2);
    return 0;
}
