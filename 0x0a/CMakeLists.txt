# (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

# Threads: on some systems (older glibc, MinGW) a program with threads must be linked with the thread library. CMake
# knows how - and `link_libraries` applies to all targets below.
find_package(Threads REQUIRED)
link_libraries(Threads::Threads)

add_executable(a_recap_episode_0x0a i_preparation/a_recap_unit_0x09.cpp)
add_executable(b_threads i_preparation/b_threads.cpp)

add_executable(a_threads_revisited ii_session/a_threads_revisited.cpp)
add_executable(b_races ii_session/b_races.cpp)
add_executable(c_async_and_futures ii_session/c_async_and_futures.cpp)

add_executable(study_condition_variables iii_follow_up/study_condition_variables.cpp)
add_executable(tinker_threads_and_locks iii_follow_up/tinker_threads_and_locks.cpp)
add_executable(tinker_cache_lines iii_follow_up/tinker_cache_lines.cpp)

add_executable(westwheat_one_solution iv_solutions/westwheat_one_solution.cpp)
add_executable(coldwall_one_solution iv_solutions/coldwall_one_solution.cpp)
add_executable(granitefalls_one_solution iv_solutions/granitefalls_one_solution.cpp)
add_executable(otterbay_one_solution iv_solutions/otterbay_one_solution.cpp)
add_executable(junipergate_one_solution iv_solutions/junipergate_one_solution.cpp)
