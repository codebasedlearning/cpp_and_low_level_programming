// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <aoc/input.hpp>

/*
 * A grid: rows x cols cells of any type
 * A `Board` is a grid of characters, made from the lines
 */

namespace aoc {

    using std::size_t;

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
        friend constexpr RC operator*(const int k, const RC step) { return {k * step.row, k * step.col}; }   // k steps

        // the step turned by 90 degrees
        [[nodiscard]] constexpr RC turned() const { return {col, -row}; }
    };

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

        // no check - see `contains` and `is`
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

        // the cells around `at` that are on the grid: up, right, down, left - and with `diagonal` the corners, too
        [[nodiscard]] vector<RC> neighbours(const RC at, const bool diagonal = false) const {
            static constexpr RC straight[]{{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
            static constexpr RC corners[]{{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
            vector<RC> found{};
            for (const RC step : straight) {
                if (contains(at + step)) found.push_back(at + step);
            }
            if (diagonal) {
                for (const RC step : corners) {
                    if (contains(at + step)) found.push_back(at + step);
                }
            }
            return found;
        }

    private:
        [[nodiscard]] size_t index(const int row, const int col) const {
            return static_cast<size_t>(row) * static_cast<size_t>(cols_) + static_cast<size_t>(col);
        }

        int rows_;
        int cols_;
        vector<T> cells_;
    };

    using Board = Grid<char>;

}
