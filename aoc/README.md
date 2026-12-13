[© A.Voß, FH Aachen, codebasedlearning.dev](mailto:info@codebasedlearning.dev)

# Advent of Code (AoC)

Many thanks to Eric Wastl for Advent of Code - for the puzzles, their stories, and the care that goes into every one
of them.

## The spirit

Most people do the AoC puzzles for fun and to learn something - for me, that means solving problems with the tools,
approaches and best practices of modern C++. This matters more than ever, because an AI can solve most of the puzzles
on its own. So everyone has to find their own way: whether to use AI at all, and if so, how much.

For me, the challenge is how a puzzle can be solved, and how efficient and fast a solution can be - to write and to run.
And modern C++ has new ways I like to see in practice, e.g., views and pipes. So I do not write every function myself,
as long as I lead the way to the algorithm. Once a solution works and the answer is right, comes the second step: I let
an AI suggest improvements - and that is where I learn the most.

So if a solution looks clever, or AI-generated, it is the end of a back-and-forth: not every line is mine, but the idea
behind it is - with one exception, day 12, where the key idea came from the AI.

## Build and run

- C++23, including `std::ranges::to`: e.g., clang 17 or later with libc++, a current AppleClang, or gcc 14 or later
  (gcc 13 is not enough).
- CMake builds one program per day, `day01` to `day12`, and `aoc_tests`, the tests of the library in `utils/aoc`.
- Neither the puzzle inputs nor the examples of the puzzle texts are part of the repository - AoC asks not to publish
  them. Each day has its `puzzles`, one entry per key - `"I"` your input, `"E1"`, `"E2"`, ... the examples - each with
  a file, a raw string and the expected answers. An entry reads its file if it exists, else its raw string: paste the
  example from the puzzle text into it, and put your own input into `dayNN/input.txt` (`input_sample1.txt` would do
  for `"E1"`, too). `puzzles.pick(day_number, "E1")` in `main` runs one of them; `day_number` and `data_dir`, the
  day's folder, come from the build, see `CMakeLists.txt`.

## Puzzles

Days: [1](#day-1) · [2](#day-2) · [3](#day-3) · [4](#day-4) · [5](#day-5) · [6](#day-6) · [7](#day-7) · [8](#day-8) · [9](#day-9) · [10](#day-10) · [11](#day-11) · [12](#day-12)

In every day: the chain `Puzzle` → `input` → `prepare` → `solve` with expected answers, pipes and `std::ranges` views,
lambdas, `{}` initialization, structured bindings, `constexpr`. The library itself is tested in
[tests/aoc_tests.cpp](tests/aoc_tests.cpp).

## Days

For each day, the links and a few things that are required or could be helpful - the solution is up to you. The levels
are my own impression (imho): what feels easy depends on what you have seen before.

### Day 1 - count numbers <a id="day-1"></a>

[Code](day01/day01.cpp) · [Puzzle](https://adventofcode.com/2026/day/1) · easy

Things required or could be helpful:
- reading numbers
- counting how often something occurs, `std::map` or `std::unordered_map` 
- sorting by a criterion of your own, e.g., with `std::ranges::sort` with a comparison or a projection
- `std::pair`, and how pairs compare

### Day 2 - program robot <a id="day-2"></a>

[Code](day02/day02.cpp) · [Puzzle](https://adventofcode.com/2026/day/2) · easy+

Things required or could be helpful:
- a character as an index, e.g., a lookup table, maybe built at compile time with `constexpr`
- the remainder `%` on a cycle - and what it does with negative numbers
- `std::string_view` for text without copies

### Day 3 - 2D squares <a id="day-3"></a>

[Code](day03/day03.cpp) · [Puzzle](https://adventofcode.com/2026/day/3) · easy+

Things required or could be helpful:
- a grid of characters and positions in it
- vectors in 2D: adding, subtracting, turning by 90 degrees
- a function that gets a lambda as a parameter, e.g., as a template parameter

### Day 4 - damaged barcodes <a id="day-4"></a>

[Code](day04/day04.cpp) · [Puzzle](https://adventofcode.com/2026/day/4) · easy+

Things required or could be helpful:
- `std::string_view` and `substr` - parts of a text without copies
- comparing parts of a text
- putting several lines together into one text, e.g., `std::views::join` and `std::ranges::to<std::string>`

### Day 5 - program microwave <a id="day-5"></a>

[Code](day05/day05.cpp) · [Puzzle](https://adventofcode.com/2026/day/5) · medium

Things required or could be helpful:
- reading tokens with `std::regex`, e.g., all matches with `std::sregex_iterator`
- operations as values: `std::function` and lambdas with captures
- numbers and text: `std::to_string`, `std::stoll`, and other bases than 10 (`std::oct`)
- a set of what you have seen so far, e.g., `std::unordered_set`

### Day 6 - 2D grid+math <a id="day-6"></a>

[Code](day06/day06.cpp) · [Puzzle](https://adventofcode.com/2026/day/6) · medium+

Things required or could be helpful:
- a graph: nodes and their neighbours
- breadth-first search
- a grid to place things in, and turning or mirroring positions
- parsing lines like `6-9,8`

### Day 7 - positions, linear equations <a id="day-7"></a>

[Code](day07/day07.cpp) · [Puzzle](https://adventofcode.com/2026/day/7) · medium+

Things required or could be helpful:
- `std::regex` with several patterns, one after the other
- `std::variant` to hold one of several kinds of line
- a system of linear equations, e.g., Gaussian elimination
- `double` - and rounding back to whole numbers, `std::lround`

### Day 8 - build long strings <a id="day-8"></a>

[Code](day08/day08.cpp) · [Puzzle](https://adventofcode.com/2026/day/8) · medium

Things required or could be helpful:
- large numbers: `long long`
- integer arithmetic without floating-point errors, e.g., an integer square root
- recursion - and turning it into a loop

### Day 9 - pipe loop, fill the gaps <a id="day-9"></a>

[Code](day09/day09.cpp) · [Puzzle](https://adventofcode.com/2026/day/9) · medium+

Things required or could be helpful:
- a grid of characters, and directions as numbers 0..3
- bit masks: `|`, `&`, `std::popcount`, `std::countr_zero`
- `enum class` for states

### Day 10 - mazes, walkers moving together <a id="day-10"></a>

[Code](day10/day10.cpp) · [Puzzle](https://adventofcode.com/2026/day/10) · hard

Things required or could be helpful:
- several blocks of input
- breadth-first search in a grid
- shortest paths when breadth-first search gets too slow: A*, `std::priority_queue`
- `std::unordered_map` with a hash of your own
- `std::views::zip` to walk through two ranges side by side

### Day 11 - accumulator program <a id="day-11"></a>

[Code](day11/day11.cpp) · [Puzzle](https://adventofcode.com/2026/day/11) · medium+

Things required or could be helpful:
- reading lines with `std::regex`
- `enum class` and `switch`
- a struct you can call like a function: `operator()`
- intervals of whole numbers, and merging them
- `std::ranges::fold_left`

### Day 12 - recursive rooms, shortest path <a id="day-12"></a>

[Code](day12/day12.cpp) · [Puzzle](https://adventofcode.com/2026/day/12) · hard

Things required or could be helpful:
- several blocks of input that belong together
- breadth-first search in a grid
- shortest paths with costs: Dijkstra, `std::priority_queue`
- large numbers: `long long`

## Comments

Questions, improvements, or clever suggestions? Send friendly notes (and constructive critique) to [me](mailto:info@codebasedlearning.dev).
