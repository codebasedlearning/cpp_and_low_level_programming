// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// very unusual to provide infos on the goal just in text and not in the input file, so in some way
// we simulate a second block (.extra)

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 1657, .part2 = "30,40",
           .extra = "2026; 1:47,30 2:29,59 3:56,35"}},          // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 6, .part2 = "12,22",
      .extra = "7; 1:11,20 2:10,22 3:12,20"}},                  // example 1
};

//---

using Graph = aoc::Graph<int>;
using Grid = aoc::Grid<int>;

// the graph's parsing is heavy: "6-9,8" - node 6 has the neighbours 9 and 8
static Graph graphOf(const Lines& lines) {
    static const regex lineRe(R"(^\s*(\d+)\s*-\s*(\d+(?:\s*,\s*\d+)*)\s*$)");

    Graph g;
    for (const auto& line : lines) {
        const auto group{captures(line, lineRe)};               // an error with the line, if it does not match
        const int key{stoi(group[1])};
        for (const Number neighbour : numbersIn(group[2])) {    // "9,8" -> 9, 8
            g.addEdge(key, static_cast<int>(neighbour));
        }
    }
    return g;
}

// the node to find, and three nodes whose places are known
struct Extra {
    struct Anchor { int node; RC world; };   // "node 123 is at (x, y)": world = {y, x}

    int target;
    array<Anchor, 3> anchors;
};

// "2026; 1:47,30 2:29,59 3:56,35" - the target, then three anchors node:x,y - numbers may be negative
static Extra extraOf(const string& text) {
    const vector<Number> n{numbersIn(text)};
    if (n.size() != 10) {
        throw std::invalid_argument{"extra: expected 10 numbers, got " + to_string(n.size())};
    }
    const auto anchor{[&n](const size_t i) {                    // x,y -> {y, x}
        return Extra::Anchor{.node = static_cast<int>(n[i]),
                             .world = RC{static_cast<int>(n[i + 2]), static_cast<int>(n[i + 1])}};
    }};
    return {.target = static_cast<int>(n[0]), .anchors = {anchor(1), anchor(4), anchor(7)}};
}

// the deepest nodes: distance to the nearest border, and all nodes at that distance
static pair<int, Graph::Nodes> deepestNodes(const Graph& g) {
    if (g.empty()) {
        return {-1, {}};
    }
    // the border: fewer neighbours than the inner nodes
    const auto degree{[&g](const int u) { return g.degree(u); }};
    const size_t maxDeg{std::ranges::max(g.nodes() | transform(degree))};
    const auto border{g.nodes() | filter([&](const int u) { return degree(u) < maxDeg; }) | to<vector>()};

    // collect deepest nodes (distance to border)
    int depth{-1};
    Graph::Nodes nodes;
    for (const auto& [u, d] : aoc::distancesFromAll(g, border)) {     // from all border nodes at once
        if (d > depth) { depth = d; nodes.clear(); }  // new deepest layer
        if (d == depth) nodes.push_back(u);
    }
    return {depth, std::move(nodes)};
}

// Reconstructs the 2D layout, the result is unique mod. rotation/mirroring.
static Grid layoutGrid(const Graph& g) {
    const auto corners{g.nodes() | filter([&g](const int u) { return g.degree(u) == 2; }) | to<vector>()};
    if (corners.size() != 4) {
        throw std::runtime_error("expected 4 corners");
    }
    // corner A becomes (0,0)
    const int A{corners[0]};
    const auto dA{aoc::distancesFrom(g, A)};

    // the two nearest corners share an edge with A
    vector<int> others(corners.begin() + 1, corners.end());
    sort(others, [&dA](const int a, const int b) { return dA.at(a) < dA.at(b); });
    const int B{others[0]};             // -> (0, W-1)
    const int C{others[1]};             // -> (H-1, 0)

    const int W{dA.at(B) + 1};
    const int H{dA.at(C) + 1};
    if (static_cast<size_t>(W) * static_cast<size_t>(H) != g.size()) {
        throw std::runtime_error("not a full rectangular grid");
    }
    const auto dB{aoc::distancesFrom(g, B)};

    // dA = r + c,  dB = r + (W-1-c)  =>  solve for r and c
    Grid grid{H, W, -1};
    for (const int u : g.nodes()) {
        const int s{dA.at(u)};
        const int t{dB.at(u)};
        grid[(s + t - (W - 1)) / 2, (s - t + (W - 1)) / 2] = u;
    }
    return grid;
}

// for a world point (x, y): row = y, col = x.

// 8 ways a grid can lie
static RC oriented(const RC step, const int way) {
    RC turned{way < 4 ? step : RC{step.row, -step.col}};
    for (int i{0}; i < way % 4; ++i) {
        turned = turned.turned();
    }
    return turned;
}

// where the target lies in the world: the one way the three anchors fit - then the same way for the target
static RC placeTarget(const Grid& grid, const Extra& extra) {
    const auto& [target, anchors]{extra};
    const auto at{[&grid](const int node) {
        const auto found{grid.positionsOf(node)};
        if (found.empty()) {
            throw std::runtime_error("node " + to_string(node) + " not in grid");
        }
        return found.front();
    }};
    const RC origin{at(anchors[0].node)};
    vector<int> ways{};
    for (int way{0}; way < 8; ++way) {
        if (std::ranges::all_of(anchors, [&](const Extra::Anchor& a) {
                return a.world - anchors[0].world == oriented(at(a.node) - origin, way);
            })) {
            ways.push_back(way);
        }
    }
    if (ways.size() != 1) {
        throw std::runtime_error(to_string(ways.size()) + " ways fit the anchors, not exactly one");
    }
    return anchors[0].world + oriented(at(target) - origin, ways[0]);
}

// ...
static Number part1(const Graph& g) {
    auto [_, nodes] = deepestNodes(g);
    return nodes.front();
}

// ...
static string part2(const pair<Grid, Extra>& gridExtra) {
    const auto& [grid, extra] = gridExtra;
    const RC rc{placeTarget(grid, extra)};
    return format("{},{}", rc.col, rc.row);                     // as x,y
}

/*
AOC Day 6 – I (input.txt)
Input   | 0.149333000ms
Prepare | 2.983333000ms
Part 1: 1657 | ok | 0.765083000ms
Prep 2  | 1.363708000ms
Part 2: 30,40 | ok | 0.015792000ms
*/
int main() {
    const Puzzle& puzzle{puzzles.pick(day_number, "I")};     // prepare2 needs its extra, too

    puzzle
        .prepare(graphOf)
        .prepare2([&puzzle](const Graph& g) { return pair{layoutGrid(g), extraOf(puzzle.extra)}; })
        .solve(part1, part2);
    return 0;
}
