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

namespace aoc {

    using std::string, std::string_view, std::vector;

    // The `|` for all pieces below: `range | piece` is `piece(range)`
    template <typename Piece>
    struct Pipeable {
        template <std::ranges::input_range R>
            requires std::invocable<const Piece&, R>
        friend decltype(auto) operator|(R&& range, const Piece& piece) {
            return piece(std::forward<R>(range));
        }
    };

    // Block `index` of the input
    struct BlockFn {
        std::size_t index;

        friend Lines operator|(Blocks&& all, const BlockFn self) {
            self.check(all);
            return std::move(all[self.index]);
        }
        friend const Lines& operator|(const Blocks& all, const BlockFn self) {
            self.check(all);
            return all[self.index];
        }

        void check(const Blocks& all) const {
            checkBlock(all, index, "block(" + std::to_string(index) + ")");
        }
    };
    constexpr BlockFn block(const std::size_t index) { return BlockFn{index}; }

    // All blocks of the input - `puzzle.input(blocks)` is the short form of `input([](Blocks all) { return all; })`.
    // As a piece, `all | blocks` is `all` itself: there is nothing to select, but a chain reads as with `block(i)`
    struct BlocksFn {
        Blocks operator()(Blocks all) const { return all; }    // takes no `Lines`: so `input` reads all blocks

        friend Blocks operator|(Blocks&& all, const BlocksFn) { return std::move(all); }
        friend const Blocks& operator|(const Blocks& all, const BlocksFn) { return all; }
    };
    inline constexpr BlocksFn blocks{};

    // Line `index` of a block - as `block`, one level down
    struct LineFn {
        std::size_t index;

        friend string operator|(Lines&& all, const LineFn self) {
            self.check(all);
            return std::move(all[self.index]);
        }
        friend const string& operator|(const Lines& all, const LineFn self) {
            self.check(all);
            return all[self.index];
        }

        void check(const Lines& all) const {
            if (index >= all.size()) {
                throw std::out_of_range{"line(" + std::to_string(index) + "): the block has "
                                        + std::to_string(all.size()) + (all.size() == 1 ? " line" : " lines")};
            }
        }
    };
    constexpr LineFn line(const std::size_t index) { return LineFn{index}; }

    inline constexpr auto asNumbers{
        std::views::transform([](const string_view text) { return toNumber(text); })
    };

    struct ToNumbersFn : Pipeable<ToNumbersFn> {
        template <std::ranges::input_range R>
            requires std::convertible_to<std::ranges::range_reference_t<R>, string_view>
        vector<Number> operator()(R&& texts) const {
            vector<Number> result{};
            if constexpr (std::ranges::sized_range<R>) {
                result.reserve(std::ranges::size(texts));
            }
            for (auto&& text : texts) {
                result.push_back(toNumber(text));
            }
            return result;
        }
    };
    inline constexpr ToNumbersFn toNumbers{};

    struct ToStringsFn : Pipeable<ToStringsFn> {
        template <std::ranges::input_range R>
            requires std::convertible_to<std::ranges::range_reference_t<R>, string_view>
        Lines operator()(R&& texts) const {
            Lines result{};
            if constexpr (std::ranges::sized_range<R>) {
                result.reserve(std::ranges::size(texts));
            }
            for (auto&& text : texts) {
                result.emplace_back(string_view{text});
            }
            return result;
        }
    };
    inline constexpr ToStringsFn toStrings{};

    // C++23 has `std::ranges::to<std::vector>()` for this
    struct ToVectorFn : Pipeable<ToVectorFn> {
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
    inline constexpr ToVectorFn toVector{};

    template <typename Compare = std::ranges::less>
    struct SortedFn : Pipeable<SortedFn<Compare>> {
        Compare compare{};

        template <std::ranges::input_range R>
            requires std::sortable<typename vector<std::ranges::range_value_t<R>>::iterator, Compare>
        auto operator()(R&& range) const {
            auto result{toVector(std::forward<R>(range))};
            std::ranges::sort(result, compare);
            return result;
        }

        template <typename Other>
            requires (!std::ranges::input_range<Other>)
        constexpr SortedFn<Other> operator()(Other other) const {
            return {{}, other};
        }
    };
    inline constexpr SortedFn<> sorted{};

    template <typename T>
    concept PairLike = requires { typename T::first_type; typename T::second_type; };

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
            } else if constexpr (PairLike<std::remove_cvref_t<T>>) {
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
    string toString(R&& range, const string_view open = "[", const string_view close = "]") {
        std::ostringstream os{};
        detail::write(os, std::forward<R>(range), open, close);
        return std::move(os).str();
    }

    struct SumFn : Pipeable<SumFn> {
        template <std::ranges::input_range R>
            requires std::integral<std::ranges::range_value_t<R>>
        Number operator()(R&& range) const {
            Number total{0};
            for (auto&& element : range) {
                total += static_cast<Number>(element);    // explicit: changes only unsigned values beyond Number
            }
            return total;
        }
    };
    inline constexpr SumFn sum{};

    // the same with `*`, starting at 1 - e.g. the product of the results of several boards
    struct ProductFn : Pipeable<ProductFn> {
        template <std::ranges::input_range R>
            requires std::integral<std::ranges::range_value_t<R>>
        Number operator()(R&& range) const {
            Number total{1};
            for (auto&& element : range) {
                total *= static_cast<Number>(element);
            }
            return total;
        }
    };
    inline constexpr ProductFn product{};

}
