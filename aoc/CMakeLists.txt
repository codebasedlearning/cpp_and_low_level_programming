# (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

# one executable per day; AOC_DAY_DIR is the day's folder, where its input.txt lives - an absolute path, since CLion,
# ctest and the shell all start in different working directories
function(add_aoc_day day)
    add_executable(${day} ${day}/${day}.cpp)
    target_compile_definitions(${day} PRIVATE AOC_DAY_DIR="${CMAKE_CURRENT_SOURCE_DIR}/${day}")
    target_compile_options(${day} PRIVATE $<$<CONFIG:Debug>:-O3>)
endfunction()

add_aoc_day(day01)
add_aoc_day(day02)
add_aoc_day(day03)
add_aoc_day(day04)
add_aoc_day(day05)
add_aoc_day(day06)
add_aoc_day(day07)
add_aoc_day(day08)

add_executable(aoc_tests tests/aoc_tests.cpp)

# the test data, by absolute path as well
target_compile_definitions(aoc_tests PRIVATE AOC_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
