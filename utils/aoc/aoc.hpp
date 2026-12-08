// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <format>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <ranges>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include <aoc/algo.hpp>
#include <aoc/graph.hpp>
#include <aoc/grid.hpp>
#include <aoc/input.hpp>
#include <aoc/pipes.hpp>
#include <aoc/puzzle.hpp>

using std::cout, std::string, std::string_view, std::operator""sv;
using std::size_t, std::array, std::vector, std::pair, std::map, std::set, std::queue;
using std::unordered_map, std::unordered_set, std::optional, std::variant;
using std::ranges::sort, std::ranges::max_element, std::ranges::to;
using std::views::filter, std::views::iota, std::views::transform, std::views::join;
using std::function, std::regex, std::regex_match, std::smatch, std::sregex_iterator, std::ostringstream;
using std::stoi, std::stoll, std::stod, std::to_string, std::ssize, std::format;

using aoc::Number, aoc::Lines, aoc::Blocks, aoc::Puzzle, aoc::Board, aoc::RC, aoc::Point2D;
using aoc::split, aoc::toString, aoc::toNumber, aoc::toNumbers, aoc::numbersIn, aoc::block, aoc::line, aoc::sum;
using aoc::isqrt, aoc::gaussianElimination;

// the day's folder, where its input.txt lives - set per day in CMakeLists.txt
#ifdef AOC_DAY_DIR
inline const std::filesystem::path data_dir{AOC_DAY_DIR};
#endif
