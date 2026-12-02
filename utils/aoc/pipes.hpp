// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev
//
// Thx to Claude here for the Pipes :-)

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#include <aoc/input.hpp>

/*
 * Pipelines on what `read_data` has read:
 *
 *      const auto nums{read_data(input) | to_numbers};                         // vector<number_t>
 *      const auto total{read_data(input) | as_numbers | sum};                  // number_t
 *      const auto rules{read_data_as_blocks(input) | block(1)};                // lines
 *      const auto program{read_data(input) | line(0)};                         // string - the first line
 *      const auto row{split(line) | to_numbers | sorted};                      // the numbers within one line, sorted
 *      const auto words{split(line) | to_strings};                             // owning - the line may go
 *      const auto all{read_data_as_blocks(input) | std::views::join | to_strings};    // the lines of all blocks
 *      cout << to_string(row) << '\n';                                         // [1,2,3]
 */
namespace aoc {

    using std::string, std::string_view, std::vector;

    // The `|` for all pieces below: `range | piece` is `piece(range)`
    template <typename Piece>
    struct pipeable {
        template <std::ranges::input_range R>
            requires std::invocable<const Piece&, R>
        friend decltype(auto) operator|(R&& range, const Piece& piece) {
            return piece(std::forward<R>(range));
        }
    };

    // Block `index` of the input
    struct block_fn {
        std::size_t index;

        friend lines operator|(blocks&& all, const block_fn self) {
            self.check(all);
            return std::move(all[self.index]);
        }
        friend const lines& operator|(const blocks& all, const block_fn self) {
            self.check(all);
            return all[self.index];
        }

        void check(const blocks& all) const {
            check_block(all, index, "block(" + std::to_string(index) + ")");
        }
    };
    constexpr block_fn block(const std::size_t index) { return block_fn{index}; }

    // Line `index` of a block - as `block`, one level down
    struct line_fn {
        std::size_t index;

        friend string operator|(lines&& all, const line_fn self) {
            self.check(all);
            return std::move(all[self.index]);
        }
        friend const string& operator|(const lines& all, const line_fn self) {
            self.check(all);
            return all[self.index];
        }

        void check(const lines& all) const {
            if (index >= all.size()) {
                throw std::out_of_range{"line(" + std::to_string(index) + "): the block has "
                                        + std::to_string(all.size()) + (all.size() == 1 ? " line" : " lines")};
            }
        }
    };
    constexpr line_fn line(const std::size_t index) { return line_fn{index}; }

    inline constexpr auto as_numbers{
        std::views::transform([](const string_view text) { return to_number(text); })
    };

    struct to_numbers_fn : pipeable<to_numbers_fn> {
        template <std::ranges::input_range R>
            requires std::convertible_to<std::ranges::range_reference_t<R>, string_view>
        vector<number_t> operator()(R&& texts) const {
            vector<number_t> result{};
            if constexpr (std::ranges::sized_range<R>) {
                result.reserve(std::ranges::size(texts));
            }
            for (auto&& text : texts) {
                result.push_back(to_number(text));
            }
            return result;
        }
    };
    inline constexpr to_numbers_fn to_numbers{};

    struct to_strings_fn : pipeable<to_strings_fn> {
        template <std::ranges::input_range R>
            requires std::convertible_to<std::ranges::range_reference_t<R>, string_view>
        lines operator()(R&& texts) const {
            lines result{};
            if constexpr (std::ranges::sized_range<R>) {
                result.reserve(std::ranges::size(texts));
            }
            for (auto&& text : texts) {
                result.emplace_back(string_view{text});
            }
            return result;
        }
    };
    inline constexpr to_strings_fn to_strings{};

    // C++23 has `std::ranges::to<std::vector>()` for this
    struct to_vector_fn : pipeable<to_vector_fn> {
        template <std::ranges::input_range R>
        auto operator()(R&& range) const {
#if defined(__cpp_lib_ranges_to_container) && __cpp_lib_ranges_to_container >= 202202L
            return std::ranges::to<vector>(std::forward<R>(range));
#else
            vector<std::ranges::range_value_t<R>> result{};
            if constexpr (std::ranges::sized_range<R>) {
                result.reserve(std::ranges::size(range));
            }
            for (auto&& element : range) {
                result.push_back(std::forward<decltype(element)>(element));
            }
            return result;
#endif
        }
    };
    inline constexpr to_vector_fn to_vector{};

    template <typename Compare = std::ranges::less>
    struct sorted_fn : pipeable<sorted_fn<Compare>> {
        Compare compare{};

        template <std::ranges::input_range R>
            requires std::sortable<typename vector<std::ranges::range_value_t<R>>::iterator, Compare>
        auto operator()(R&& range) const {
            auto result{to_vector(std::forward<R>(range))};
            std::ranges::sort(result, compare);
            return result;
        }

        template <typename Other>
            requires (!std::ranges::input_range<Other>)
        constexpr sorted_fn<Other> operator()(Other other) const {
            return {{}, other};
        }
    };
    inline constexpr sorted_fn<> sorted{};

    template <typename T>
    concept pair_like = requires { typename T::first_type; typename T::second_type; };

    namespace detail {

        /* `T&&`, not `const T&`: a `filter` view cannot be iterated through a `const&` (see `joined` in unit 0x09). */
        template <typename T>
        void write(std::ostream& os, T&& value, const string_view open, const string_view close) {
            if constexpr (std::ranges::input_range<T> && !std::convertible_to<T, string_view>) {
                os << open;
                string_view gap{};
                for (auto&& element : value) {
                    os << gap;
                    write(os, element, open, close);
                    gap = ",";
                }
                os << close;
            } else if constexpr (pair_like<std::remove_cvref_t<T>>) {
                os << '(';
                write(os, value.first, open, close);
                os << ',';
                write(os, value.second, open, close);
                os << ')';
            } else {
                os << value;
            }
        }

    }

    template <std::ranges::input_range R>
    string to_string(R&& range, const string_view open = "[", const string_view close = "]") {
        std::ostringstream os{};
        detail::write(os, std::forward<R>(range), open, close);
        return std::move(os).str();
    }

    struct sum_fn : pipeable<sum_fn> {
        template <std::ranges::input_range R>
            requires std::integral<std::ranges::range_value_t<R>>
        number_t operator()(R&& range) const {
            number_t total{0};
            for (auto&& element : range) {
                total += static_cast<number_t>(element);    // explicit: only an unsigned 64-bit value could change
            }
            return total;
        }
    };
    inline constexpr sum_fn sum{};

}
