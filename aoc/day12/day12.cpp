// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 900676207871750, .part2 = -1}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 19472200, .part2 = -1}},                         // example 1
};

//---

/*
 * AI first in this task. Two comments:
 * - First: obviously the map is too large to be built, so there must be another way. One typical thing in these kind of
 *   tasks is to look inside the data, i.e. the maze, for a special characteristic, a pattern, something special one
 *   can exploit to reduce the complexity. Here this is the distribution of the connected doors and the self-similarity.
 * - Second: As the AI in form of Claude 5.5 was able to improve or solidify in some sense all my solutions before
 *   I wondered if it was able to solve this puzzle all by its own, aware of the fact, that it cannot just build a
 *   solution with known algorithms but needs to look for a clever way.
 *
 * What should I say? Claude was successful on the first try and I leave its code and comments here as there were.
 * All credits go to Claude and implicitly all contributors it has learned from.
 */

//---

/*
    The map is too large to be built: with rooms of 19x19 and eight expansions, it is 19^10 cells wide. But it does not
    need to be. Every room is walled except for one door in the middle of each side, and the same holds for a whole
    block of rooms: a block - a room expanded k times - has many doors on its outer sides, but only the four in the
    middle of its sides are connected to each other inside; every other door leads into a dead end. So a path can only
    pass through a block from middle door to middle door, and a block is just a room again: four doors, and the
    distances between them.
    Why it holds: a block is a grid of smaller blocks, and with their connections - which of their four doors lead to
    which - only its own middle doors connect (checked for every room). In the input, every room keeps its
    connections on all levels, so the same check holds level by level, up to the top. And against the map itself: a
    breadth-first search on the built map gives the same distances - example up to 4 expansions (15625 x 15625
    cells), input up to 1 (6859 x 6859); beyond that, the map does not fit into memory.

    So, level by level: level 0 are the rooms deployed in mundane mode - the distances between their doors by a
    breadth-first search on their 19x19 cells. A room on level k is its recursive diagram, a grid of rooms of level
    k-1: the distances between its middle doors by Dijkstra on the doors of that grid - through a room of level k-1 at
    the cost its table says, from a door to the facing door of the neighbouring room in one step. The answer: room T,
    from its left to its right door, on level 9 - eight expansions, and the mundane rooms below.
*/

// The four doors of a room - up, right, down, left - as indices; the opposite of `d` is `(d + 2) % 4`
using aoc::up, aoc::right, aoc::down, aoc::left;          // and `directions`, `opposite` - from grid.hpp

constexpr Number noWay{std::numeric_limits<Number>::max() / 4};     // no way - still safe to add two of them

// The distances between the four doors of a room: `doors[a][b]`, or `noWay`
using Doors = array<array<Number, 4>, 4>;

struct Room {
    Lines recursive;                                        // the names of the rooms in recursive mode
    Lines mundane;                                          // walls '#' and floor '.' in mundane mode
};

// Each room is three blocks of the input: `Room "T":`, its recursive diagram, its mundane diagram
static map<char, Room> roomsOf(const Blocks& all) {
    map<char, Room> rooms{};
    for (size_t i{0}; i + 2 < all.size(); i += 3) {
        rooms[all[i].at(0).at(6)] = Room{.recursive = all[i + 1], .mundane = all[i + 2]};    // `Room "T":` -> 'T'
    }
    return rooms;
}

// Level 0: the distances between the door cells of a room in mundane mode - breadth-first on its cells
static Doors mundaneDoors(const Lines& mundane) {
    const Board board{mundane};
    const int middle{board.rows() / 2};
    const array<RC, 4> door{{{0, middle}, {middle, board.cols() - 1}, {board.rows() - 1, middle}, {middle, 0}}};
    Doors doors{};
    for (int a{0}; a < 4; ++a) {
        const auto steps{aoc::distancesFrom(openNeighbours(board), door[a])};
        for (int b{0}; b < 4; ++b) {
            doors[a][b] = steps.contains(door[b]) ? steps.at(door[b]) : noWay;
        }
    }
    return doors;
}

// One level up: the distances between the middle doors of a room's recursive diagram, built from rooms of `below`.
// The nodes are the doors of the rooms in the grid - (row, col, door) as one number - and Dijkstra (`costsFrom` from
// graph.hpp) goes from each middle door; `next` says where a door leads and at which cost.
static Doors blockDoors(const Lines& diagram, const map<char, Doors>& below) {
    const int n{static_cast<int>(diagram.size())};
    const int middle{n / 2};
    const auto node{[n](const int r, const int c, const int d) { return static_cast<size_t>(((r * n) + c) * 4 + d); }};
    const array<size_t, 4> port{node(0, middle, up), node(middle, n - 1, right), node(n - 1, middle, down),
                                node(middle, 0, left)};
    const auto next{[&](const size_t at) {
        const int r{static_cast<int>(at / 4) / n};
        const int c{static_cast<int>(at / 4) % n};
        const int door{static_cast<int>(at % 4)};
        vector<pair<size_t, Number>> to{};
        const Doors& room{below.at(diagram[static_cast<size_t>(r)][static_cast<size_t>(c)])};
        for (int other{0}; other < 4; ++other) {            // through this room, to another of its doors
            if (room[door][other] < noWay) {
                to.emplace_back(node(r, c, other), room[door][other]);
            }
        }
        const RC out{RC{r, c} + directions[door]};          // out of the door, one step into the facing door
        if (out.row >= 0 && out.row < n && out.col >= 0 && out.col < n) {
            to.emplace_back(node(out.row, out.col, opposite(door)), 1);
        }
        return to;
    }};
    Doors doors{};
    for (int a{0}; a < 4; ++a) {
        const auto costs{aoc::costsFrom(next, port[a])};
        for (int b{0}; b < 4; ++b) {
            doors[a][b] = costs.contains(port[b]) ? costs.at(port[b]) : noWay;
        }
    }
    return doors;
}

// The distances between the doors of every room after `levels` levels - level 0: the mundane rooms
static map<char, Doors> doorsAfter(const map<char, Room>& rooms, const int levels) {
    map<char, Doors> doors{};
    for (const auto& [name, room] : rooms) {
        doors[name] = mundaneDoors(room.mundane);
    }
    for (int level{1}; level <= levels; ++level) {
        map<char, Doors> next{};
        for (const auto& [name, room] : rooms) {
            next[name] = blockDoors(room.recursive, doors);
        }
        doors = std::move(next);
    }
    return doors;
}

// From the left side of the map to its right: room T's left door to its right door - eight expansions, and the
// mundane rooms below: level 9
static Number part1(const map<char, Room>& rooms) {
    return doorsAfter(rooms, 9).at('T')[left][right];
}

// ...
static Number part2(const map<char, Room>&) {
    return 0;
}

/*
AOC Day 12 – I (input.txt)
Input   | 0.182542000ms
Prepare | 0.007292000ms
Part 1: 900676207871750 | ok | 65.425959000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .input(blocks)
        .prepare(roomsOf)
        .solve(part1, part2);
    return 0;
}
