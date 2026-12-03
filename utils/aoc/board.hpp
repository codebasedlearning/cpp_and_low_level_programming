// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <compare>
#include <cstddef>
#include <utility>
#include <vector>
#include <aoc/input.hpp>
using std::vector;

/*
 * A board: the lines of a puzzle as a grid of characters, `board[row, col]` or `board[at]`. A position is an `RC` -
 * row and column, signed: a step off the board is a position, too, just not one on it. `contains` and `is` know.
 */

namespace aoc {

    // A position - or a step from one position to another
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

        // the step turned by 90 degrees
        [[nodiscard]] constexpr RC turned() const { return {col, -row}; }
    };

    class Board {
    public:
        explicit Board(Lines lines) : lines_{std::move(lines)} {}

        [[nodiscard]] int rows() const { return static_cast<int>(lines_.size()); }
        [[nodiscard]] int cols() const { return lines_.empty() ? 0 : static_cast<int>(lines_[0].size()); }

        // no check
        char operator[](const int row, const int col) const { return lines_[index(row)][index(col)]; }
        char operator[](const RC at) const { return (*this)[at.row, at.col]; }
        char& operator[](const int row, const int col) { return lines_[index(row)][index(col)]; }
        char& operator[](const RC at) { return (*this)[at.row, at.col]; }

        [[nodiscard]] bool contains(const RC at) const {
            return at.row >= 0 && at.row < rows() && at.col >= 0 && at.col < cols();
        }

        [[nodiscard]] bool is(const RC at, const char c) const { return contains(at) && (*this)[at] == c; }

        // all positions of `c` (sorted by row)
        [[nodiscard]] vector<RC> positionsOf(const char c) const {
            vector<RC> found{};
            for (int row{0}; row < rows(); ++row) {
                for (int col{0}; col < cols(); ++col) {
                    if ((*this)[row, col] == c) {
                        found.push_back({.row = row, .col = col});
                    }
                }
            }
            return found;
        }

    private:
        static std::size_t index(const int i) { return static_cast<std::size_t>(i); }

        Lines lines_;
    };

}
