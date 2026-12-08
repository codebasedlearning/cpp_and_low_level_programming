// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <chrono>
#include <concepts>
#include <filesystem>
#include <format>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <aoc/input.hpp>

/*
 * A puzzle, e.g.
 *      puzzle.input([](const Lines& all) { return all | line(0); }).solve(part1, part2);
 *      puzzle.input([](Blocks all) { return std::move(all) | block(1); }).prepare(...).solve(part1, part2);
 *      puzzle.prepare([](Lines all) { return Board{std::move(all)}; }).solve(part1, part2);
 *      puzzle.solve(part1, part2);
 *
 * If the parts need different data, each can get a preparation of its own - on top of the common one, if any:
 *      puzzle.prepare(codesOf).prepare2([](const Codes& c) { return gridOf(c); }).solve(part1, part2);
 *      puzzle.prepare1([](const Lines& l) { ... }).prepare2([](const Lines& l) { ... }).solve(part1, part2);
 */

namespace aoc {

    // no preparation of its own: the part gets the common data
    struct NoPrepare {};

    template <typename Data, typename Prepare1 = NoPrepare, typename Prepare2 = NoPrepare>
    struct Prepared;

    // An expected answer: a number or a text - `.part1 = 1657`, `.part2 = "47,30"`; -1 while unknown
    using Answer = std::variant<Number, std::string>;

    [[nodiscard]] inline bool unknown(const Answer& expected) {
        return std::holds_alternative<Number>(expected) && std::get<Number>(expected) == -1;
    }

    template <typename T>
    [[nodiscard]] bool matches(const T& answer, const Answer& expected) {
        static_assert(std::integral<T> || std::convertible_to<const T&, string_view>,
                      "a part returns a number or a text");
        if constexpr (std::integral<T>) {                           // a number for a text: no match
            const auto* const wanted{std::get_if<Number>(&expected)};
            return wanted != nullptr && std::cmp_equal(answer, *wanted);  // also for a size_t, without a sign trap
        } else {                                                    // a text for a number: no match
            const auto* const wanted{std::get_if<std::string>(&expected)};
            return wanted != nullptr && string_view{answer} == *wanted;
        }
    }

    inline std::ostream& operator<<(std::ostream& os, const Answer& answer) {
        std::visit([&os](const auto& value) { os << value; }, answer);
        return os;
    }

    struct Puzzle {
        // a text - the example of a puzzle - or a file
        using Source = std::variant<string_view, std::filesystem::path>;

        Source data;
        Answer part1;
        Answer part2;
        string extra{};

        [[nodiscard]] Puzzle intro(const size_t day, const size_t sample) const {
            std::cout << "AOC Day " << day << " – Sample " << sample << '\n';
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

        // steps 1 and 2, for one part only - the other part gets the lines
        template <typename Prepare>
            requires std::invocable<const Prepare&, const Lines&>
        [[nodiscard]] auto prepare1(Prepare make) const {
            return input([](Lines all) { return all; }).prepare1(std::move(make));
        }
        template <typename Prepare>
            requires std::invocable<const Prepare&, const Lines&>
        [[nodiscard]] auto prepare2(Prepare make) const {
            return input([](Lines all) { return all; }).prepare2(std::move(make));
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
        template <typename Data, typename Prepare1, typename Prepare2>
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

        // runs `solve` on `input`, measures it, and reports - skipped if the expected answer is unknown
        template <typename Input, typename Solve>
        static bool check(const string_view part, const Input& input, Solve solve, const Answer& expected) {
            if (unknown(expected)) {
                return true;
            }
            const auto start{std::chrono::steady_clock::now()};
            const auto answer{solve(input)};                        // a number or a text, see `matches`
            const std::chrono::duration<double, std::milli> elapsed{std::chrono::steady_clock::now() - start};
            const bool ok{matches(answer, expected)};
            std::cout << part << ": " << answer;
            if (ok) {
                std::cout << " | ok | " << std::format("{:.9f}", elapsed.count()) << "ms\n";
            } else {
                std::cout << " | wrong, expected " << expected << "\n";
            }
            return ok;
        }
    };


    // the result of a step: its data, owned, and the puzzle with the expected answers - and, if a part needs data of
    // its own, the preparation for it, which runs only in `solve`
    template <typename Data, typename Prepare1, typename Prepare2>
    struct Prepared {
        const Puzzle& source;
        Data data;
        Prepare1 prepare1_{};
        Prepare2 prepare2_{};

        // step 2: builds what the parts need - only on the temporary of a chain, so the data can be moved on; and only
        // before the preparations of the parts, which build on it
        template <typename Prepare>
            requires std::invocable<const Prepare&, Data&&>
                     && std::same_as<Prepare1, NoPrepare> && std::same_as<Prepare2, NoPrepare>
        [[nodiscard]] auto prepare(const Prepare& make) && {
            const auto start{std::chrono::steady_clock::now()};
            auto result{source.own(make(std::move(data)))};
            Puzzle::reportTime("Prepare", start);
            return result;
        }

        // step 2 for part 1 or part 2 only: kept for `solve` - each at most once
        template <typename Prepare>
            requires std::invocable<const Prepare&, const Data&> && std::same_as<Prepare1, NoPrepare>
        [[nodiscard]] auto prepare1(Prepare make) && {
            return Prepared<Data, Prepare, Prepare2>{source, std::move(data), std::move(make), std::move(prepare2_)};
        }
        template <typename Prepare>
            requires std::invocable<const Prepare&, const Data&> && std::same_as<Prepare2, NoPrepare>
        [[nodiscard]] auto prepare2(Prepare make) && {
            return Prepared<Data, Prepare1, Prepare>{source, std::move(data), std::move(prepare1_), std::move(make)};
        }

        // step 3: each part with its data - prepared for it right now, or the common data
        template <typename Solve1, typename Solve2>
        bool solve(Solve1 solve1, Solve2 solve2) const {
            const bool ok1{solvePart("Part 1", "Prep 1 ", prepare1_, solve1, source.part1)};
            const bool ok2{solvePart("Part 2", "Prep 2 ", prepare2_, solve2, source.part2)};
            return ok1 && ok2;
        }

    private:
        template <typename Prepare, typename Solve>
        bool solvePart(const string_view part, const string_view step, const Prepare& make, Solve solve,
                       const Answer& expected) const {
            if constexpr (std::same_as<Prepare, NoPrepare>) {
                return Puzzle::check(part, data, solve, expected);
            } else {
                if (unknown(expected)) {
                    return true;                                    // skipped: not even prepared
                }
                using Owned = std::remove_cvref_t<std::invoke_result_t<const Prepare&, const Data&>>;
                static_assert(!std::ranges::view<Owned>, "prepare1/2: return the data, not a view");
                const auto start{std::chrono::steady_clock::now()};
                const auto prepared{make(data)};                    // `auto`: a reference into `data` is copied
                Puzzle::reportTime(step, start);
                return Puzzle::check(part, prepared, solve, expected);
            }
        }
    };

}
