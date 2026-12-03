// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <chrono>
#include <concepts>
#include <filesystem>
#include <format>
#include <iostream>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <aoc/input.hpp>

/*
 * A puzzle: its data - the example of the puzzle as a text in the code, or a file - and the answers it should
 * give, -1 while they are unknown. A day goes in three steps, each measured: `input` selects from the data what is
 * needed, `prepare` builds what the parts need from it, `solve` runs both parts and checks them.
 *
 *      puzzle.input([](const Lines& all) { return all | line(0); }).solve(part1, part2);    // one line, as it is
 *      puzzle.input([](Blocks all) { return std::move(all) | block(1); }).prepare(...).solve(part1, part2);
 *      puzzle.prepare([](Lines all) { return Board{std::move(all)}; }).solve(part1, part2);  // input: the lines
 *      puzzle.solve(part1, part2);                                                           // the lines, as they are
 *
 * Every step owns what it returns: the step before is gone afterwards. So a step returns values - a reference is
 * copied, a view is a compiler error.
 */

namespace aoc {

    template <typename Data>
    struct Prepared;

    struct Puzzle {
        // a text - the example of a puzzle - or a file
        using Source = std::variant<string_view, std::filesystem::path>;

        Source data;
        Number part1;
        Number part2;

        [[nodiscard]] Puzzle intro(const size_t day, const size_t sample) const {
            //constexpr auto sample{0};
            cout << "AOC Day " << day << " – Sample " << sample << '\n';
            return *this;
        }
        // the first or only block of the data - `visit` picks the readData for a text or a file
        [[nodiscard]] Lines read() const {
            return std::visit([](const auto& s) { return readData(s); }, data);
        }

        // all blocks of the data
        [[nodiscard]] Blocks readBlocks() const {
            return std::visit([](const auto& s) { return readDataAsBlocks(s); }, data);
        }

        // step 1: reads the data and selects what is needed - `select` takes the lines of the first block or, if
        // it cannot, all blocks. A generic lambda gets the lines.
        template <typename Select>
            requires std::invocable<const Select&, Lines> || std::invocable<const Select&, Blocks>
        [[nodiscard]] auto input(const Select& select) const {
            const auto start{std::chrono::steady_clock::now()};
            auto result{[&] {
                if constexpr (std::invocable<const Select&, Lines>) {
                    return own(select(read()));
                } else {
                    return own(select(readBlocks()));
                }
            }()};
            reportTime("Input  ", start);
            return result;
        }

        // steps 1 and 2, the input being the lines as they are
        template <typename Prepare>
            requires std::invocable<const Prepare&, Lines>
        [[nodiscard]] auto prepare(const Prepare& make) const {
            return input([](Lines all) { return all; }).prepare(make);
        }

        // steps 1 and 3: the parts get the lines
        template <typename Solve1, typename Solve2>
        bool solve(Solve1 solve1, Solve2 solve2) const {
            return input([](Lines all) { return all; }).solve(solve1, solve2);
        }

        // runs both parts on `input` - the prepared data - and reports each; true if no part is wrong
        template <typename Input, typename Solve1, typename Solve2>
        bool solve(const Input& input, Solve1 solve1, Solve2 solve2) const {
            const bool ok1{check("Part 1", input, solve1, part1)};
            const bool ok2{check("Part 2", input, solve2, part2)};
            return ok1 && ok2;
        }

    private:
        template <typename Data>
        friend struct Prepared;

        // the result of a step: owned - a reference is copied, a view refused. The step's input is still alive here.
        template <typename T>
        [[nodiscard]] auto own(T&& value) const {
            using Owned = std::remove_cvref_t<T>;
            static_assert(!std::ranges::view<Owned>, "input/prepare: return the data, not a view - the input is gone");
            return Prepared<Owned>{*this, std::forward<T>(value)};
        }

        // one line per step: its name and how long it took
        static void reportTime(const string_view step, const std::chrono::steady_clock::time_point start) {
            const std::chrono::duration<double, std::milli> elapsed{std::chrono::steady_clock::now() - start};
            std::cout << step << " | " << std::format("{:.9f}", elapsed.count()) << "ms\n";
        }

        // runs `solve` on `input`, measures it, and reports - skipped if the expected answer is -1
        template <typename Input, typename Solve>
        static bool check(const string_view part, const Input& input, Solve solve, const Number expected) {
            if (expected == -1) {
                return true;
            }
            const auto start{std::chrono::steady_clock::now()};
            const Number answer{solve(input)};
            const std::chrono::duration<double, std::milli> elapsed{std::chrono::steady_clock::now() - start};
            const bool ok{answer == expected};
            std::cout << part << ": " << answer;
            if (ok) {
                //std::cout << " [ok, " << elapsed.count() << " ms]\n";
                std::cout << " | ok | " << std::format("{:.9f}", elapsed.count()) << "ms\n";
            } else {
                std::cout << " | wrong, expected " << expected << "\n";
            }
            return ok;
        }
    };


    // the result of a step: its data, owned, and the puzzle with the expected answers
    template <typename Data>
    struct Prepared {
        const Puzzle& source;
        Data data;

        // step 2: builds what the parts need - only on the temporary of a chain, so the data can be moved on
        template <typename Prepare>
            requires std::invocable<const Prepare&, Data&&>
        [[nodiscard]] auto prepare(const Prepare& make) && {
            const auto start{std::chrono::steady_clock::now()};
            auto result{source.own(make(std::move(data)))};
            Puzzle::reportTime("Prepare", start);
            return result;
        }

        // step 3
        template <typename Solve1, typename Solve2>
        bool solve(Solve1 solve1, Solve2 solve2) const {
            return source.solve(data, solve1, solve2);
        }
    };

}
