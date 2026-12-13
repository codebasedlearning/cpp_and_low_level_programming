// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

// for the structure and details, see the README
const Puzzles puzzles{
    {"I", {.file = data_dir / "input.txt", .part1 = 7917554176, .part2 = 8650695882}},   // puzzle input
    {"E1", {.file = data_dir / "input_sample1.txt", .text = R"(
)"sv, .part1 = 290521, .part2 = 662985}},                       // example 1, part 1
    {"E2", {.file = data_dir / "input_sample2.txt", .text = R"(
)"sv, .part1 = 50104, .part2 = -1}},                            // example 2, part 1
    {"E3", {.file = data_dir / "input_sample3.txt", .text = R"(
)"sv, .part1 = 1853455, .part2 = 2663193}},                     // example 3, part 1
};

//---

// four directions up, right, down, left
constexpr int bit(const int d) { return 1 << d; }

// byMask[mask] is the piece with these openings, byMask.find(piece) its mask - e.g.
// - L is up|right = 1|2 = 3    => index 3
// - F is right|down = 2|4 = 6  => index 6
// masks that are no piece '.'.
constexpr string_view byMask{"...L.|F..J-.7..."};

static int openings(const char piece) {
    const auto mask{byMask.find(piece)};
    return mask == string_view::npos ? 0 : static_cast<int>(mask);       // '.' and '#': no openings
}

enum class Edge { yes, no, unknown };

// is edge rc into direction d part of the loop?
static Edge edge(const Board& board, const RC rc, const int d) {
    const RC next{rc + directions[d]};
    if (!board.contains(next) || board[next] == '#') {
        return Edge::no;
    }
    if (board[next] == '.') {
        return Edge::unknown;
    }
    return (openings(board[next]) & bit(opposite(d))) != 0 ? Edge::yes : Edge::no;
}

// rc into direction d (along the pipes) to where the path is still open and the number of pipes on the way
static pair<RC, int> openEnd(const Board& board, RC at, int d) {
    int pipes{0};
    at += directions[d];
    while (board[at] != '.') {
        ++pipes;
        d = std::countr_zero(static_cast<unsigned>(openings(board[at]) & ~bit(opposite(d))));
        at += directions[d];
    }
    return {at, pipes};
}

// fills what the neighbors decide, until nothing changes
static Number fillAndCost(Board board, const bool oneLoop) {
    const int cells{board.rows() * board.cols() - static_cast<int>(board.positionsOf('#').size())};
    for (bool changed{true}; changed;) {
        changed = false;
        for (const RC rc : board.positionsOf('.')) {
            int yes{0};
            int no{0};
            for (int d{0}; d < 4; ++d) {
                const Edge e{edge(board, rc, d)};
                if (e == Edge::yes) {
                    yes |= bit(d);
                } else if (e == Edge::no) {
                    no |= bit(d);
                }
            }
            // no loop before the end, i.e. if the path that enters rc from d is open next to rc, say in direction e,
            // rc must not connect to it - unless that loop takes all cells
            for (int d{0}; oneLoop && d < 4; ++d) {
                if ((yes & bit(d)) == 0) {
                    continue;
                }
                const auto [end, pipes]{openEnd(board, rc, d)};
                for (int e{0}; e < 4; ++e) {
                    if (e != d && rc + directions[e] == end && pipes + 2 < cells) {
                        no |= bit(e);
                    }
                }
            }
            const int piece{std::popcount(static_cast<unsigned>(yes)) == 2   ? yes
                            : std::popcount(static_cast<unsigned>(no)) == 2 ? 0b1111 & ~no
                                                                             : 0};
            if (piece != 0) {
                board[rc] = byMask[static_cast<size_t>(piece)];
                changed = true;
            }
        }
    }

    // costs from the task
    const map<char, Number> costs{{'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13}};
    Number result{0};
    for (const RC at : board.positions()) {
        if (costs.contains(board[at])) {
            result += costs.at(board[at]) * (1 + at.row + at.col * 1000);
        }
    }
    return result;
}

// only what the neighbours decide
static Number part1(const Board& board) {
    return fillAndCost(board, false);
}

// one loop through all cells
static Number part2(const Board& board) {
    return fillAndCost(board, true);
}

/*
AOC Day 9 – I (input.txt)
Input   | 0.107042000ms
Prepare | 0.013875000ms
Part 1: 7917554176 | ok | 1.819708000ms
Part 2: 8650695882 | ok | 13.834583000ms
*/
int main() {
    puzzles.pick(day_number, "I")
        .prepare([](const Lines& lines) { return Board{lines}; })
        .solve(part1, part2);
    return 0;
}
