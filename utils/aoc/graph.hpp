// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <aoc/input.hpp>

// a graph: nodes of any ordered type - int, string, RC

namespace aoc {

    using std::size_t, std::vector, std::set, std::map, std::queue;

    template <typename Node>
    class Graph {
    public:
        using Nodes = vector<Node>;

        // an edge both ways
        void addEdge(const Node& u, const Node& v) {
            adjacency_[u].insert(v);
            adjacency_[v].insert(u);
        }
        // an arc one way only
        void addArc(const Node& u, const Node& v) {
            adjacency_[u].insert(v);
            adjacency_[v];
        }

        [[nodiscard]] const set<Node>& neighbours(const Node& u) const { return adjacency_.at(u); }
        [[nodiscard]] size_t degree(const Node& u) const { return neighbours(u).size(); }
        [[nodiscard]] auto nodes() const { return std::views::keys(adjacency_); }      // sorted
        [[nodiscard]] size_t size() const { return adjacency_.size(); }
        [[nodiscard]] bool empty() const { return adjacency_.empty(); }

    private:
        map<Node, set<Node>> adjacency_{};
    };

    // the neighbors of `n` - from a graph or a grid or a lambda
    template <typename G, typename Node>
    decltype(auto) neighboursOf(const G& g, const Node& n) {
        if constexpr (requires { g.neighbours(n); }) {
            return g.neighbours(n);
        } else {
            return g(n);
        }
    }

    // breadth-first, from several starts at once
    template <typename G, typename Node>
    map<Node, int> distancesFromAll(const G& g, const vector<Node>& starts) {
        map<Node, int> steps{};
        queue<Node> next{};
        for (const Node& s : starts) {
            if (steps.emplace(s, 0).second) {
                next.push(s);
            }
        }
        while (!next.empty()) {
            const Node u{next.front()};
            next.pop();
            for (const Node& v : neighboursOf(g, u)) {
                if (steps.emplace(v, steps.at(u) + 1).second) {
                    next.push(v);
                }
            }
        }
        return steps;
    }

    // breadth-first, from one start
    template <typename G, typename Node>
    map<Node, int> distancesFrom(const G& g, const Node& start) {
        return distancesFromAll(g, vector<Node>{start});
    }

    // a node to an unordered_map
    template <typename T>
    concept StdHashable = requires(const T& value) {
        { std::hash<T>{}(value) } -> std::convertible_to<size_t>;
    };
    template <typename T>
    concept Hashable = StdHashable<T> || (std::ranges::input_range<T> && StdHashable<std::ranges::range_value_t<T>>);

    struct Hash {
        template <Hashable T>
        size_t operator()(const T& value) const {
            if constexpr (StdHashable<T>) {
                return std::hash<T>{}(value);
            } else {
                size_t h{0x9E3779B97F4A7C15ULL};                // combined element by element (as in boost)
                for (const auto& element : value) {
                    const size_t e{std::hash<std::ranges::range_value_t<T>>{}(element)};
                    h ^= e + 0x9E3779B97F4A7C15ULL + (h << 6) + (h >> 2);
                }
                return h;
            }
        }
    };

    // no estimate: A* without one is Dijkstra
    struct NoEstimate {
        template <typename Node>
        constexpr Number operator()(const Node&) const { return 0; }
    };

    namespace detail {

        // the costs so far: in an unordered_map if the node can be hashed, else in a map
        template <typename Node>
        using Costs = std::conditional_t<Hashable<Node>, std::unordered_map<Node, Number, Hash>, map<Node, Number>>;

        // the nodes in the order of "costs so far + estimate"; stops at the first goal taken from the queue - or, if
        // there is none, when all nodes that can be reached are done
        template <typename Next, typename Node, typename IsGoal, typename Estimate>
        std::optional<Number> search(const Next& next, const Node& start, const IsGoal& isGoal,
                                     const Estimate& estimate, Costs<Node>& costs) {
            using Entry = std::pair<Number, Node>;              // costs so far + estimate, and the node
            const auto later{[](const Entry& a, const Entry& b) { return a.first > b.first; }};   // only the priority
            std::priority_queue<Entry, vector<Entry>, decltype(later)> pending{later};
            costs[start] = 0;
            pending.emplace(estimate(start), start);
            while (!pending.empty()) {
                const auto [priority, at]{pending.top()};
                pending.pop();
                const Number done{costs.at(at)};
                if (priority != done + estimate(at)) {
                    continue;                                   // an old entry - the node was reached cheaper since
                }
                if (isGoal(at)) {
                    return done;
                }
                for (auto&& [to, cost] : next(at)) {
                    const Number via{done + static_cast<Number>(cost)};
                    if (const auto known{costs.find(to)}; known == costs.end() || via < known->second) {
                        costs.insert_or_assign(to, via);
                        pending.emplace(via + estimate(to), to);
                    }
                }
            }
            return std::nullopt;
        }

    }

    // A* - and Dijkstra
    template <typename Next, typename Node, typename IsGoal, typename Estimate = NoEstimate>
    std::optional<Number> shortestPath(const Next& next, const Node& start, const IsGoal& isGoal,
                                       const Estimate& estimate = {}) {
        detail::Costs<Node> costs{};
        return detail::search(next, start, isGoal, estimate, costs);
    }

    // Dijkstra to every node that can be reached
    template <typename Next, typename Node>
    detail::Costs<Node> costsFrom(const Next& next, const Node& start) {
        detail::Costs<Node> costs{};
        static_cast<void>(detail::search(next, start, [](const Node&) { return false; }, NoEstimate{}, costs));
        return costs;
    }

}
