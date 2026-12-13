// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <array>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <aoc/input.hpp>

/*
 * a grid: rows x cols cells of any type
 * a `Board` is a grid of characters, made from the lines
 */

namespace aoc {

    using std::size_t;

    // a position - or a step from one position to another
    struct RC {
        int row;
        int col;

        auto operator<=>(const RC&) const = default;            // ==, <, sort - by row, then col

        constexpr RC& operator+=(const RC step) {
            row += step.row;
            col += step.col;
            return *this;
        }
        constexpr RC& operator-=(const RC step) {
            row -= step.row;
            col -= step.col;
            return *this;
        }
        friend constexpr RC operator+(RC at, const RC step) { return at += step; }
        friend constexpr RC operator-(RC at, const RC step) { return at -= step; }
        friend constexpr RC operator*(const int k, const RC step) { return {k * step.row, k * step.col}; }   // k steps

        // the step turned by 90 degrees
        [[nodiscard]] constexpr RC turned() const { return {col, -row}; }
    };

    // four directions as numbers - up, right, down, left, and as steps: `directions[d]`
    inline constexpr int up{0}, right{1}, down{2}, left{3};
    inline constexpr std::array<RC, 4> directions{{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}};
    constexpr int turnedRight(const int d) { return (d + 1) % 4; }
    constexpr int opposite(const int d) { return (d + 2) % 4; }
    constexpr int turnedLeft(const int d) { return (d + 3) % 4; }

    template <typename T>
    class Grid {

    public:
        Grid(const int rows, const int cols, const T& fill = T{})
            : rows_{rows}, cols_{cols}, cells_(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols), fill) {}

        // the lines of a puzzle as a grid of characters - all as long as the first
        explicit Grid(const Lines& lines)
            requires std::same_as<T, char>
            : Grid{static_cast<int>(lines.size()), lines.empty() ? 0 : static_cast<int>(lines[0].size())} {
            for (int row{0}; row < rows_; ++row) {
                const std::string& line{lines[static_cast<size_t>(row)]};
                if (static_cast<int>(line.size()) != cols_) {
                    throw std::invalid_argument{"wrong line size"};
                }
                for (int col{0}; col < cols_; ++col) {
                    (*this)[row, col] = line[static_cast<std::size_t>(col)];
                }
            }
        }

        [[nodiscard]] int rows() const { return rows_; }
        [[nodiscard]] int cols() const { return cols_; }

        // no check in a release build - see `contains` and `is`; in a debug build, an `assert` stops at a wrong index
        const T& operator[](const int row, const int col) const { return cells_[index(row, col)]; }
        const T& operator[](const RC at) const { return (*this)[at.row, at.col]; }
        T& operator[](const int row, const int col) { return cells_[index(row, col)]; }
        T& operator[](const RC at) { return (*this)[at.row, at.col]; }

        [[nodiscard]] bool contains(const RC at) const {
            return at.row >= 0 && at.row < rows_ && at.col >= 0 && at.col < cols_;
        }

        // `value` at `at` - false off the grid
        [[nodiscard]] bool is(const RC at, const T& value) const { return contains(at) && (*this)[at] == value; }

        // all positions of `value`, row by row - so sorted
        [[nodiscard]] vector<RC> positionsOf(const T& value) const {
            vector<RC> found{};
            for (int row{0}; row < rows_; ++row) {
                for (int col{0}; col < cols_; ++col) {
                    if ((*this)[row, col] == value) {
                        found.push_back({.row = row, .col = col});
                    }
                }
            }
            return found;
        }

        // all positions, row by row - a view: `for (const RC at : board.positions())`
        [[nodiscard]] auto positions() const {
            return std::views::iota(0, rows_ * cols_)
                   | std::views::transform([cols = cols_](const int i) { return RC{i / cols, i % cols}; });
        }

        // the cells around `at` that are on the grid: up, right, down, left - and with `diagonal` the corners, too
        [[nodiscard]] vector<RC> neighbours(const RC at, const bool diagonal = false) const {
            static constexpr RC corners[]{{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
            vector<RC> found{};
            for (const RC step : directions) {
                if (contains(at + step)) found.push_back(at + step);
            }
            if (diagonal) {
                for (const RC step : corners) {
                    if (contains(at + step)) found.push_back(at + step);
                }
            }
            return found;
        }

        // row by row, one line each - characters side by side, anything else with a space in between
        friend std::ostream& operator<<(std::ostream& os, const Grid& grid) {
            for (int row{0}; row < grid.rows_; ++row) {
                for (int col{0}; col < grid.cols_; ++col) {
                    if (!std::same_as<T, char> && col > 0) {
                        os << ' ';
                    }
                    os << grid[row, col];
                }
                os << '\n';
            }
            return os;
        }

    private:
        [[nodiscard]] size_t index(const int row, const int col) const {
            assert(row >= 0 && row < rows_ && col >= 0 && col < cols_ && "Grid: index off the grid");
            return static_cast<size_t>(row) * static_cast<size_t>(cols_) + static_cast<size_t>(col);
        }

        int rows_;
        int cols_;
        vector<T> cells_;
    };

    using Board = Grid<char>;

    // for the searches in graph.hpp: the neighbors of a position that are on the board and no wall, e.g.
    //      distancesFrom(openNeighbours(board), start)
    // note: the function keeps a reference to board, it must live as long as the function is used
    [[nodiscard]] inline auto openNeighbours(const Board& board, const char wall = '#') {
        return [&board, wall](const RC at) {
            vector<RC> open{};
            for (const RC step : directions) {
                if (const RC next{at + step}; board.contains(next) && board[next] != wall) {
                    open.push_back(next);
                }
            }
            return open;
        };
    }

}

// a hash for RC
template <>
struct std::hash<aoc::RC> {
    std::size_t operator()(const aoc::RC at) const noexcept {
        std::uint64_t x{(static_cast<std::uint64_t>(static_cast<std::uint32_t>(at.row)) << 32)
                        | static_cast<std::uint32_t>(at.col)};
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        return static_cast<std::size_t>(x ^ (x >> 31));
    }
};
