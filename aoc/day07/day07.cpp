// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

const array puzzles{
    Puzzle{.data = data_dir / "input.txt",
           .part1 = "13317,17582", .part2 = "12080,15922"},     // sample 0
    Puzzle{.data = R"(
A is at 10606,13707
B is +17,-161 from A
C is -91,+60 from D
E is at 10379,13888
G is +0,-0 from H
SHOVEL is between F and C
F is at 9960,13817
D is between E and B
)"sv, .part1 = "10185,13797", .part2 = -1},                     // sample 1 - has no 'X'
};

//---

// E is at 10379,13888  => At
// G is +1,-2 from H    => From
// S is between F and C => Between
struct LocationInfo {
    struct At { Point2D pos; };
    struct From { Point2D step; string stepName; };
    struct Between { string name1; string name2; };

    string name;
    variant<At, From, Between> where;
};
using LocationInfos = vector<LocationInfo>;

static LocationInfo locationOf(const string& line) {
    static const regex at{R"(\s*(\w+) is at (-?\d+),(-?\d+)\s*)"};
    static const regex from{R"(\s*(\w+) is ([+-]?\d+),([+-]?\d+) from (\w+)\s*)"};
    static const regex between{R"(\s*(\w+) is between (\w+) and (\w+)\s*)"};
    smatch m{};
    const auto point{[&m] { return Point2D{.x = stod(m[3].str()), .y = stod(m[2].str())}; }};   // y,x
    if (regex_match(line, m, at)) {
        return {.name = m[1].str(), .where = LocationInfo::At{point()}};
    }
    if (regex_match(line, m, from)) {
        return {.name = m[1].str(), .where = LocationInfo::From{point(), m[4].str()}};
    }
    if (regex_match(line, m, between)) {
        return {.name = m[1].str(), .where = LocationInfo::Between{m[2].str(), m[3].str()}};
    }
    throw std::invalid_argument{"not a location: '" + line + "'"};
}

static Point2D findTargetLocation(const LocationInfos& locations, const string& target) {
    // E is at 10379,13888                         => 1*E = (y,x)
    // G is +1,-2 from H           H + (+1,-2) = G => 1*G -1*H = (+1,-2)
    // S is between F and C        S = (F+C)/2     => 1*S - 1/2*F - 1/2*C = 0
    map<string, size_t> names;                                  // each name its column, in order of appearance
    const auto add{[&names](const string& name) { names.try_emplace(name, names.size()); }};
    for (const LocationInfo& location : locations) {
        add(location.name);
        if (const auto* from = std::get_if<LocationInfo::From>(&location.where)) {
            add(from->stepName);
        } else if (const auto* between = std::get_if<LocationInfo::Between>(&location.where)) {
            add(between->name1);
            add(between->name2);
        }
    }
    vector A(locations.size(), vector<double>(names.size()));
    vector<Point2D> b(locations.size());

    for (size_t row{0}; row < locations.size(); ++row) {
        const auto& [name, where] = locations[row];
        A[row][names.at(name)] += 1.0;
        if (const auto* at = std::get_if<LocationInfo::At>(&where)) {
            b[row] = at->pos;
        } else if (const auto* from = std::get_if<LocationInfo::From>(&where)) {
            A[row][names.at(from->stepName)] -= 1.0;
            b[row] = from->step;
        } else if (const auto* between = std::get_if<LocationInfo::Between>(&where)) {
            A[row][names.at(between->name1)] -= 0.5;
            A[row][names.at(between->name2)] -= 0.5;
        }
    }

    const auto x = gaussianElimination(A, b);
    const auto p = x[names.at(target)];
    if (!p.has_value()) {
        throw std::invalid_argument{"cannot determine '" + target + "'"};
    }
    return p.value();
}

// as the input: row,col, i.e. y,x
static string rowCol(const Point2D p) {
    return format("{},{}", std::lround(p.y), std::lround(p.x));
}

// finding the necessary locations by building a dependency graph and solving it
// also works - but only for part 1...
static string part1(const LocationInfos& locations) {
    return rowCol(findTargetLocation(locations, "SHOVEL"));
}

// note 'X' is not given on the left side, so we have to build up a system of linear equations
// and solve it for 'X'; moreover, we have more unknowns than equations, but this is no problem
// for Gauss-Jordan here and as long as 'X' can be computed, everything is fine
static string part2(const LocationInfos& locations) {
    return rowCol(findTargetLocation(locations, "X"));
}

/*
AOC Day 7 – Sample 0
Input   | 0.138000000ms
Prepare | 1.765584000ms
Part 1: 13317,17582 | ok | 4.421208000ms
Part 2: 12080,15922 | ok | 4.764916000ms
 */
int main() {
    constexpr auto day{7};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .prepare([](const Lines& lines) { return lines | transform(locationOf) | to<vector>(); })
        .solve(part1, part2);

    return 0;
}
