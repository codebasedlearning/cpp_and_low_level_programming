// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string_view>
#include <variant>
#include <aoc/input.hpp>

/*
 * A puzzle: its data - the example of the puzzle as a text in the code, or a file - and the answers it should
 * give, -1 while they are unknown.
 */

namespace aoc {

    struct puzzle {
        // a text - the example of a puzzle - or a file
        using source = std::variant<string_view, std::filesystem::path>;

        source data;
        number_t part1;
        number_t part2;

        // the first or only block of the data - `visit` picks the read_data for a text or a file
        [[nodiscard]] lines read() const {
            return std::visit([](const auto& s) { return read_data(s); }, data);
        }

        // all blocks of the data
        [[nodiscard]] blocks read_blocks() const {
            return std::visit([](const auto& s) { return read_data_as_blocks(s); }, data);
        }

        // runs both parts on `input` - the prepared data - and reports each; true if no part is wrong
        template <typename Input, typename Solve1, typename Solve2>
        bool solve(const Input& input, Solve1 solve1, Solve2 solve2) const {
            const bool ok1{check("Part 1", input, solve1, part1)};
            const bool ok2{check("Part 2", input, solve2, part2)};
            return ok1 && ok2;
        }

    private:
        // runs `solve` on `input`, measures it, and reports - skipped if the expected answer is -1
        template <typename Input, typename Solve>
        static bool check(const string_view part, const Input& input, Solve solve, const number_t expected) {
            if (expected == -1) {
                return true;
            }
            const auto start{std::chrono::steady_clock::now()};
            const number_t answer{solve(input)};
            const std::chrono::duration<double, std::milli> elapsed{std::chrono::steady_clock::now() - start};
            const bool ok{answer == expected};
            std::cout << part << ": " << answer;
            if (ok) {
                //std::cout << " [ok, " << elapsed.count() << " ms]\n";
                std::cout << " [ok, " << std::format("{:.9f}", elapsed.count()) << " ms]\n";
            } else {
                std::cout << " [wrong, expected " << expected << "]\n";
            }
            return ok;
        }
    };

}
