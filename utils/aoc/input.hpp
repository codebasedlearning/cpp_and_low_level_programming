// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <regex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

/*
 * Reading puzzle input.
 */

namespace aoc {

    using std::string, std::string_view, std::vector;

    // usually go with large ints - there is always an AoC problem using it
    using Number = long long;

    using Lines = vector<string>;
    using Blocks = vector<Lines>;

    inline constexpr string_view whitespace{" \t\r\n"};

    // text helpers

    constexpr string_view trim(string_view text) {
        const auto first{text.find_first_not_of(whitespace)};
        if (first == string_view::npos) { return {}; }
        text.remove_prefix(first);
        text.remove_suffix(text.size() - 1 - text.find_last_not_of(whitespace));
        return text;
    }

    constexpr bool isBlank(const string_view line) {
        return line.find_first_not_of(whitespace) == string_view::npos;
    }

    inline vector<string_view> split(string_view line, const string_view separators = " \t") {
        vector<string_view> parts{};
        while (true) {
            const auto first{line.find_first_not_of(separators)};
            if (first == string_view::npos) {
                break;
            }
            line.remove_prefix(first);
            const auto last{line.find_first_of(separators)};
            parts.push_back(line.substr(0, last));  // npos means "up to the end"
            if (last == string_view::npos) {
                break;
            }
            line.remove_prefix(last);
        }
        return parts;
    }

    inline Number toNumber(const string_view text) {
        string_view digits{trim(text)};
        if (digits.size() > 1 && digits.front() == '+' && digits[1] != '-') {
            digits.remove_prefix(1);
        }
        Number value{};
        const char* const end{digits.data() + digits.size()};
        const auto [stop, error]{std::from_chars(digits.data(), end, value)};
        if (error == std::errc::result_out_of_range) {
            throw std::out_of_range{"to_number: '" + string{text} + "' does not fit into a number_t"};
        }
        if (error != std::errc{} || stop != end) {
            throw std::invalid_argument{"to_number: '" + string{text} + "' is not a number"};
        }
        return value;
    }

    // all integers in a text, with their signs - "B is +17,-161 from A" -> {17, -161}. A '+' or '-'
    // right before a digit is always taken as the sign, also in a word like "x-1" -> {-1}
    inline vector<Number> numbersIn(const string_view text) {
        constexpr string_view digits{"0123456789"};
        vector<Number> numbers{};
        std::size_t pos{0};
        while (true) {
            std::size_t first{text.find_first_of(digits, pos)};
            if (first == string_view::npos) {
                break;
            }
            const std::size_t last{std::min(text.find_first_not_of(digits, first), text.size())};
            if (first > pos && (text[first - 1] == '-' || text[first - 1] == '+')) {
                --first;
            }
            numbers.push_back(toNumber(text.substr(first, last - first)));
            pos = last;
        }
        return numbers;
    }

    // reading - from the bottom up: a file into a text, a text into lines, lines into blocks

    // is there a block `index`? If not, an error that says who asked - used by `readData` and `block`
    inline void checkBlock(const Blocks& all, const std::size_t index, const string_view caller) {
        if (index >= all.size()) {
            throw std::out_of_range{string{caller} + ": the input has " + std::to_string(all.size())
                                    + (all.size() == 1 ? " block" : " blocks")};
        }
    }

    // the whole file as it is
    inline string readText(const std::filesystem::path& path) {
        std::ifstream file{path, std::ios::binary};
        if (!file) {
            throw std::runtime_error{"readData: cannot open '" + path.string() + "'"};
        }
        return string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }

    // all lines of a text, without line endings
    inline Lines readLines(string_view text) {
        Lines result{};
        while (!text.empty()) {
            const auto end{text.find('\n')};
            string_view line{text.substr(0, end)};
            if (line.ends_with('\r')) {
                line.remove_suffix(1);
            }
            result.emplace_back(line);
            text.remove_prefix(end == string_view::npos ? text.size() : end + 1);
        }
        return result;
    }

    // all blocks of a text, blank lines separate blocks
    inline Blocks readDataAsBlocks(const string_view text) {
        Blocks result{};
        bool inBlock{false};
        for (string& line : readLines(text)) {
            if (isBlank(line)) {
                inBlock = false;
                continue;
            }
            if (!inBlock) {
                result.emplace_back();
                inBlock = true;
            }
            result.back().push_back(std::move(line));
        }
        return result;
    }

    inline Blocks readDataAsBlocks(const std::filesystem::path& path) {
        return readDataAsBlocks(string_view{readText(path)});
    }

    // the first or only block of a text
    inline Lines readData(const string_view text) {
        Blocks all{readDataAsBlocks(text)};
        checkBlock(all, 0, "readData");
        return std::move(all.front());
    }

    // the first or only block of a file
    inline Lines readData(const std::filesystem::path& path) {
        return readData(string_view{readText(path)});
    }

    // parsing a line with a regular expression - numbered as in the pattern: [0] the whole line, [1] the first group,
    // ...; a group that did not take part is an empty text

    // the groups, if the whole line matches - for several patterns, tried one after the other
    [[nodiscard]] inline std::optional<vector<string>> tryCaptures(const string& line, const std::regex& pattern) {
        std::smatch match{};
        if (!std::regex_match(line, match, pattern)) {
            return std::nullopt;
        }
        vector<string> groups{};
        for (const auto& group : match) {
            groups.push_back(group.str());
        }
        return groups;
    }

    // the groups - the whole line must match, else an error with the line in the message
    [[nodiscard]] inline vector<string> captures(const string& line, const std::regex& pattern) {
        auto groups{tryCaptures(line, pattern)};
        if (!groups) {
            throw std::invalid_argument{"captures: cannot read '" + line + "'"};
        }
        return std::move(*groups);
    }

}
