// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace aoc {

    using std::vector, std::optional;

    // A point - or a step from one point to another
    struct Point2D {
        double x;
        double y;

        auto operator<=>(const Point2D&) const = default;            // ==, <, sort - by x, then y

        constexpr Point2D& operator+=(const Point2D step) {
            x += step.x;
            y += step.y;
            return *this;
        }
        constexpr Point2D& operator-=(const Point2D step) {
            x -= step.x;
            y -= step.y;
            return *this;
        }
        constexpr Point2D& operator*=(const double d) {
            x *= d;
            y *= d;
            return *this;
        }
        constexpr Point2D& operator/=(const double d) {
            x /= d;
            y /= d;
            return *this;
        }
        friend constexpr Point2D operator+(Point2D at, const Point2D step) { return at += step; }
        friend constexpr Point2D operator-(Point2D at, const Point2D step) { return at -= step; }
        friend constexpr Point2D operator*(Point2D step, const double d) { return step *= d; }
        friend constexpr Point2D operator*(const double d, Point2D step) { return step *= d; }
        friend constexpr Point2D operator/(Point2D step, const double d) { return step /= d; }

        friend std::ostream& operator<<(std::ostream& os, const Point2D p) { return os << p.x << ',' << p.y; }
    };

    [[nodiscard]] inline double magnitude(const double v) { return std::abs(v); }
    [[nodiscard]] inline double magnitude(const Point2D p) { return std::max(std::abs(p.x), std::abs(p.y)); }

    // what gaussianElimination needs of the right-hand sides
    template <typename V>
    concept LinearValue = requires(V a, const V b, const double s) {
        a -= s * b;
        a /= s;
        { magnitude(b) } -> std::convertible_to<double>;
    };

    // A x = b, m equations, n unknowns. Gauss-Jordan with partial pivoting.
    // Each unknown the equations determine gets its value, every other one nullopt.
    // https://en.wikipedia.org/wiki/Gaussian_elimination
    template <LinearValue V>
    [[nodiscard]] vector<optional<V>> gaussianElimination(vector<vector<double>> A, vector<V> b) {
        constexpr double eps{1e-9};
        constexpr double mag{1e-6};
        const size_t m{A.size()};
        const size_t n{m == 0 ? 0 : A[0].size()};
        if (b.size() != m) throw std::invalid_argument{"size of b does not fit"};

        vector<size_t> pivotCol{};                              // column of pivot row
        vector<bool> isPivot(n, false);
        size_t r{0};
        for (size_t col{0}; col < n && r < m; ++col) {
            size_t pivot{r};
            for (size_t row{r + 1}; row < m; ++row) {
                if (std::abs(A[row][col]) > std::abs(A[pivot][col])) pivot = row;
            }
            if (std::abs(A[pivot][col]) < eps) continue;
            std::swap(A[r], A[pivot]);                          // O(1): the rows swap their buffers
            std::swap(b[r], b[pivot]);
            const double p{A[r][col]};
            for (size_t k{col}; k < n; ++k)
                A[r][k] /= p;
            b[r] /= p;
            for (size_t row{0}; row < m; ++row) {               // all other rows: 0 in this column
                const double factor{A[row][col]};
                if (row == r || factor == 0.0) continue;        // nothing to eliminate in this row
                for (size_t k{col}; k < n; ++k)
                    A[row][k] -= A[r][k] * factor;
                b[row] -= b[r] * factor;
            }
            pivotCol.push_back(col);
            isPivot[col] = true;
            ++r;
        }
        for (size_t row{r}; row < m; ++row) {                   // left over: 0 = b, needs b is 0 also
            if (magnitude(b[row]) > mag) {
                throw std::runtime_error{"equation contradiction"};
            }
        }
        vector<optional<V>> x(n);
        for (size_t row{0}; row < r; ++row) {                   // no free unknown left in its row
            bool alone{true};
            for (size_t k{0}; k < n && alone; ++k) {
                alone = isPivot[k] || std::abs(A[row][k]) < eps;
            }
            if (alone) x[pivotCol[row]] = b[row];
        }
        return x;
    }

    [[nodiscard]] inline long long isqrt(const long long n) {
        if (n < 0) throw std::domain_error{"isqrt: negative"};
        auto r{static_cast<long long>(std::sqrt(static_cast<double>(n)))};
        while (r > 0 && r > n / r) --r;                    // r*r > n, without overflow
        while (r + 1 <= n / (r + 1)) ++r;                  // (r+1)^2 <= n, without overflow
        return r;
    }
}
