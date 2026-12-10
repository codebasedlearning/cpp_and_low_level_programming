// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#ifndef CBL_TIMELINE_HPP
#define CBL_TIMELINE_HPP

#include <atomic>                           // atomic
#include <chrono>                           // steady_clock, duration
#include <iomanip>                          // setw, setprecision
#include <sstream>                          // ostringstream
#include <string>                           // string, to_string
#include <string_view>                      // string_view
#include <thread>                           // this_thread::get_id

/*
 * When - the time since the start, in seconds with ms as decimals - and in which thread, in front of a line:
 *
 *      cout << ts() << " 1| main starts a thread\n";             // '[   0.000 | Main]  1| main starts a thread'
 *      cout << ts() << " a| - hello from a thread\n";            // '[   0.001 | Aron]  a| - hello from a thread'
 *
 * There is one start for the whole program, so every function and every thread can call 'ts()' - no object to pass
 * around. 'print_function_header()' sets the start to now, so the times of a topic count from its beginning;
 * 'reset_ts()' does the same by hand. The start is an 'atomic': one thread may reset it while another reads it.
 *
 * The main thread is 'Main'. The others get names in the order in which they first ask - Aron, Bill, Cora, Dana,
 * then T5, T6, ... - and keep them for life. 'reset_thread_names()' starts over for new threads - so does
 * 'print_function_header()', which calls both resets. Or name a thread yourself: 'name_this_thread("Boss")'.
 *
 * A line written by several '<<' is not written in one piece: lines of different threads may mix. Where that
 * matters, put the line together first - in a 'string' or an 'ostringstream' - and write it with one '<<'.
 */

// The start, as a number of ticks of the steady clock - a plain number, so that it can be atomic
inline std::atomic<std::chrono::steady_clock::rep> ts_start{
    std::chrono::steady_clock::now().time_since_epoch().count()};

// The next name for a thread - a count, since the last reset
inline std::atomic<int> ts_next_name{0};

inline void reset_ts() { ts_start = std::chrono::steady_clock::now().time_since_epoch().count(); }

// New threads get names from the beginning again - threads that have a name keep it
inline void reset_thread_names() { ts_next_name = 0; }

// The id of the main thread - an inline variable is initialized before 'main' starts, so in the main thread
inline const std::thread::id ts_main_thread{std::this_thread::get_id()};

// The name of the calling thread - each thread has its own ('thread_local'), chosen on its first use
inline std::string& this_thread_name() {
    thread_local std::string name{[] {
        if (std::this_thread::get_id() == ts_main_thread) {
            return std::string{"Main"};
        }
        constexpr std::string_view names[]{"P   ", " Q  ", "  R ", "   S"};
        const int n{ts_next_name++};
        return n < 4 ? std::string{names[n]} : "T" + std::to_string(n + 1);
    }()};
    return name;
}

inline void name_this_thread(const std::string_view name) { this_thread_name() = name; }

// '[   1.234 | Aron] ' - the time since the start, in seconds with ms as decimals, and the calling thread's name
[[nodiscard]] inline std::string ts() {
    using clock = std::chrono::steady_clock;
    const clock::time_point start{clock::duration{ts_start.load()}};
    const std::chrono::duration<double, std::milli> elapsed{clock::now() - start};
    std::ostringstream text{};
    text << "[" << std::fixed << std::setprecision(3) << std::setw(6) << elapsed.count()/1000 << " "
         << std::left << std::setw(4) << this_thread_name() << "]  ";
    return text.str();
}

inline void do_some_work_for(const long long ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds{ms});
}

inline void wait100ms() { do_some_work_for(100); }

#endif // CBL_TIMELINE_HPP
