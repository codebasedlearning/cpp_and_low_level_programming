// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <cstddef>
#include <map>
#include <queue>
#include <ranges>
#include <set>
#include <utility>
#include <vector>

/*
 * A graph: nodes of any ordered type - int, string, RC - and who is a neighbor of whom.
 */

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

    // breadth-first
    template <typename G, typename Node>
    map<Node, int> distancesFrom(const G& g, const vector<Node>& starts) {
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

    template <typename G, typename Node>
    std::map<Node, int> distancesFrom(const G& g, const Node& start) {
        return distancesFrom(g, std::vector<Node>{start});
    }

}
