// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - A `string` holds bytes, not characters. In UTF-8, an ASCII character is one byte, a `ü` two, a `€` three, an
 *   emoji four - so `size()` counts bytes, and "Grüße" has seven of them.
 * - The first bytes of a character say how many follow; every following byte starts with the bits `10`. Decoding and
 *   encoding are shifts and masks.
 * - Everything that works on single bytes can break a character: `substr` at the wrong place, `reverse`, `toupper`.
 * - `char8_t` (C++20) is a type of its own for UTF-8 text - and `cout` does not take it.
 * - This file is UTF-8, and gcc and clang keep the bytes of a literal as they are. MSVC needs `/utf-8` for that, and a
 *   console on Windows shows UTF-8 only with code page 65001.
 */

#include <iostream>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>                           // for toupper
#include <iomanip>
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cbl/printing.hpp>

using std::cout, std::string, std::string_view, std::u8string, std::size_t, std::uint32_t;


/* ---- Content ---- */

namespace {

    /* --- .`print_bytes` --- The bytes of a text in hex. A `char` may be signed, so via `unsigned char` first. */
    void print_bytes(const string_view text) {
        cout << std::hex;
        for (const char c : text) {
            cout << ' ' << static_cast<int>(static_cast<unsigned char>(c));
        }
        cout << std::dec;
    }

    /* --- `count_bytes_not_characters` ---
     * "Grüße": `G`, `r` and `e` are ASCII, one byte each, below 0x80. `ü` is `c3 bc`, `ß` is `c3 9f`. Seven bytes,
     * five characters. To count characters, count the bytes that start one: all but those of the form `10xxxxxx` -
     * the ones where `b & 0xc0` is `0x80`.
     * - !![#string]
     */
    void count_bytes_not_characters() {
        print_function_header();

        const string greeting{"Grüße"};
        cout << " 1| '" << greeting << "' size()=" << greeting.size() << ", bytes:";
        print_bytes(greeting);
        cout << '\n';

        int characters{0};
        for (const char c : greeting) {
            if ((static_cast<unsigned char>(c) & 0xc0) != 0x80) {
                ++characters;
            }
        }
        cout << " 2| characters: " << characters << '\n';
    }

    /* --- .`decode` ---
     * The character that starts at `text[i]`, as a number - its code point - and `i` moves behind it. The first byte
     * says the length: `0xxxxxxx` one byte, `110xxxxx` two, `1110xxxx` three, `11110xxx` four. Its `x` bits are the
     * highest bits of the code point; every following byte adds 6 more, from its `10xxxxxx`. No check for broken
     * text - a real decoder needs one.
     */
    char32_t decode(const string_view text, size_t& i) {
        const auto first{static_cast<unsigned char>(text[i])};
        if (first < 0x80) {
            ++i;
            return first;
        }
        const int length{first >= 0xf0 ? 4 : first >= 0xe0 ? 3 : 2};
        auto code_point{static_cast<char32_t>(first & (0x7f >> length))};
        for (int k{1}; k < length; ++k) {
            code_point = (code_point << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3fu);
        }
        i += length;
        return code_point;
    }

    /* --- `read_the_encoding` ---
     * Four characters, one to four bytes each. `ü` is `c3 bc`: `110 00011` and `10 111100` - the `x` bits `00011` and
     * `111100` together are `0xfc`, U+00FC. The code points are the numbers of Unicode, the bytes are UTF-8, one way to
     * store them. A `char32_t` holds one code point - and `cout << c32` does not compile since C++20, it would print a
     * number where a character is expected. So: as a number, on purpose.
     */
    void read_the_encoding() {
        print_function_header();

        const string text{"Gü€😀"};
        int line{0};
        for (size_t i{0}; i < text.size(); ) {
            const size_t start{i};
            const char32_t code_point{decode(text, i)};
            cout << ' ' << ++line << "| U+" << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
                 << static_cast<uint32_t>(code_point) << std::nouppercase << std::setfill(' ') << std::dec << ", "
                 << i - start << " byte(s):";
            print_bytes(string_view{text}.substr(start, i - start));
            cout << '\n';
        }
    }

    /* --- .`encode` ---
     * The way back: the code point decides the length, then its bits are distributed - the highest ones into the first
     * byte, behind its marker, 6 at a time into the following ones, behind `10`.
     */
    string encode(const char32_t code_point) {
        string bytes;
        if (code_point < 0x80) {
            bytes += static_cast<char>(code_point);
        } else if (code_point < 0x800) {
            bytes += static_cast<char>(0xc0 | (code_point >> 6));
            bytes += static_cast<char>(0x80 | (code_point & 0x3f));
        } else if (code_point < 0x10000) {
            bytes += static_cast<char>(0xe0 | (code_point >> 12));
            bytes += static_cast<char>(0x80 | ((code_point >> 6) & 0x3f));
            bytes += static_cast<char>(0x80 | (code_point & 0x3f));
        } else {
            bytes += static_cast<char>(0xf0 | (code_point >> 18));
            bytes += static_cast<char>(0x80 | ((code_point >> 12) & 0x3f));
            bytes += static_cast<char>(0x80 | ((code_point >> 6) & 0x3f));
            bytes += static_cast<char>(0x80 | (code_point & 0x3f));
        }
        return bytes;
    }

    /* --- `write_the_encoding` --- U+00E9 is `é`, U+2192 an arrow - encoded by hand, printed as text. */
    void write_the_encoding() {
        print_function_header();

        const string e_acute{encode(0xe9)};
        const string arrow{encode(0x2192)};
        cout << " 1| U+00E9: '" << e_acute << "', bytes:";
        print_bytes(e_acute);
        cout << '\n';
        cout << " 2| U+2192: '" << arrow << "', bytes:";
        print_bytes(arrow);
        cout << '\n';
    }

    /* --- `break_a_character` ---
     * Three operations that know bytes, not characters:
     * - `substr(0, 3)` keeps `c3`, the first half of the `ü`. Printed, it is no character: the console shows a
     *   replacement character, or nothing.
     * - `reverse` turns `c3 bc` into `bc c3`: a following byte in front, a start byte behind - no character at all.
     * - `toupper` changes `a` to `z` into `A` to `Z`, and leaves every byte from 0x80 on as it is: "GRüßE". Upper case
     *   for `ü` needs a library that knows Unicode - and `ß` has no single upper case letter.
     * - !![#string-view]
     */
    void break_a_character() {
        print_function_header();

        const string greeting{"Grüße"};
        const string_view cut{string_view{greeting}.substr(0, 3)};
        cout << " 1| substr(0, 3), bytes:";
        print_bytes(cut);
        cout << '\n';

        string reversed{greeting};
        std::reverse(reversed.begin(), reversed.end());
        cout << " 2| reversed, bytes:";
        print_bytes(reversed);
        cout << '\n';

        string upper{greeting};
        for (char& c : upper) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        cout << " 3| toupper: '" << upper << "'\n";
    }

    /* --- `meet_char8_t` ---
     * `u8"..."` is a literal of `char8_t` since C++20 - the same bytes, but a type of its own, which says "UTF-8".
     * `u8string` is a `basic_string<char8_t>`. `cout` has no `<<` for it - on purpose, a `char8_t` text is not
     * assumed to fit the console. To print it anyway, look at its bytes as `char`s: a `reinterpret_cast` to
     * `const char*`, allowed for `char` (see previous units).
     */
    void meet_char8_t() {
        print_function_header();

        const u8string greeting{u8"Grüße"};
        cout << " 1| sizeof(u8\"ü\")=" << sizeof(u8"ü") << ", size()=" << greeting.size() << '\n';
        cout << " 2| as chars: '" << reinterpret_cast<const char*>(greeting.c_str()) << "'\n";
        // cout << greeting;                // compiler error: no `operator<<` for a `u8string`
    }

}

/* --- `main` --- */
int main() {
    count_bytes_not_characters();
    read_the_encoding();
    write_the_encoding();
    break_a_character();
    meet_char8_t();

    return EXIT_SUCCESS;
}
