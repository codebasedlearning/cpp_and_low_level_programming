// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#pragma once

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

/*
 * Reading puzzle input. An input is a text of lines in blocks, separated by blank lines - a text without a blank line
 * is one block:
 *
 *      alpha beta gamma                    block 0, lines with words
 *      delta epsilon
 *                                          <- a blank (or whitespace-only) line separates blocks
 *      1 2 3                               block 1, lines with a few numbers
 *      -7 800 9000
 *
 * `read_data_as_blocks` reads all blocks, from a file or from a text (the example of a puzzle); `read_data` only the
 * first (or only) block - most puzzles have no more. Everything after that is a pipe, see `pipes.hpp`.
 */

namespace aoc {

    using std::string, std::string_view, std::vector;

    // Usually go with large ints - there is always an AoC problem using it
    using number_t = long long;

    using lines = vector<string>;
    using blocks = vector<lines>;

    inline constexpr string_view whitespace{" \t\r\n"};

    // text helpers

    constexpr string_view trim(string_view text) {
        const auto first{text.find_first_not_of(whitespace)};
        if (first == string_view::npos) { return {}; }
        text.remove_prefix(first);
        text.remove_suffix(text.size() - 1 - text.find_last_not_of(whitespace));
        return text;
    }

    constexpr bool is_blank(const string_view line) {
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

    inline number_t to_number(const string_view text) {
        string_view digits{trim(text)};
        if (digits.size() > 1 && digits.front() == '+' && digits[1] != '-') {
            digits.remove_prefix(1);
        }
        number_t value{};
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

    // reading - from the bottom up: a file into a text, a text into lines, lines into blocks

    // Is there a block `index`? If not, an error that says who asked - used by `read_data` and `block`
    inline void check_block(const blocks& all, const std::size_t index, const string_view caller) {
        if (index >= all.size()) {
            throw std::out_of_range{string{caller} + ": the input has " + std::to_string(all.size())
                                    + (all.size() == 1 ? " block" : " blocks")};
        }
    }

    // The whole file as it is, line endings included
    inline string read_text(const std::filesystem::path& path) {
        std::ifstream file{path, std::ios::binary};
        if (!file) {
            throw std::runtime_error{"read_data: cannot open '" + path.string() + "'"};
        }
        return string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }

    // All lines of a text, without line endings - also without the `\r` of a Windows `\r\n`
    inline lines read_lines(string_view text) {
        lines result{};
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

    // All blocks of a text. Blank lines separate blocks; leading, trailing or repeated ones make no empty blocks
    inline blocks read_data_as_blocks(const string_view text) {
        blocks result{};
        bool in_block{false};
        for (string& line : read_lines(text)) {
            if (is_blank(line)) {
                in_block = false;
                continue;
            }
            if (!in_block) {
                result.emplace_back();
                in_block = true;
            }
            result.back().push_back(std::move(line));
        }
        return result;
    }

    inline blocks read_data_as_blocks(const std::filesystem::path& path) {
        return read_data_as_blocks(string_view{read_text(path)});
    }

    // The first or only block of a text
    inline lines read_data(const string_view text) {
        blocks all{read_data_as_blocks(text)};
        check_block(all, 0, "read_data");
        return std::move(all.front());
    }

    // The first or only block of a file
    inline lines read_data(const std::filesystem::path& path) {
        return read_data(string_view{read_text(path)});
    }

}
