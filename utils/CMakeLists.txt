# (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

# header-only helper library, no sources to compile - utils/ is the include root for cbl/ and aoc/
add_library(utils INTERFACE)
target_include_directories(utils INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
