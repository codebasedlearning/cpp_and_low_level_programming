// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - A thread runs a function at the same time as the rest of the program. `std::thread t{f};` starts it, `t.join()`
 *   waits until it is done.
 * - A thread runs a function or a lambda, with arguments - which are copied. `std::ref` passes a reference instead.
 * - Threads that print at the same time mix their output.
 */

#include <iostream>
#include <string>
#include <vector>
#include <thread>                           // for thread, this_thread
#include <mutex>                            // for mutex, lock_guard
#include <chrono>                           // for milliseconds
#include <functional>                       // for ref
#include <cstdlib>
#include <cbl/printing.hpp>
#include <cbl/timeline.hpp>

using std::cout, std::string, std::to_string, std::vector, std::thread, std::mutex, std::lock_guard;
using std::chrono::milliseconds;


/* ---- Content ---- */

namespace {

    /* --- `count_hardware_threads` ---
     * It gives the number of hardware threads, and only as a hint (maybe 0).
     * This is not cores. It's the number of logical CPUs the operating system sees. With SMT/Hyper-Threading
     * (most Intel and AMD CPUs) that's twice the cores.
     */
    void count_hardware_threads() {
        print_function_header();

        cout << ts() << " 1| hardware threads: " << std::thread::hardware_concurrency() << '\n';
    }

    /* --- .`say_hello` --- A function for a thread. */
    void say_hello() {
        cout << ts() << " a| - hello from a thread, working for 1s" << "\n";
        do_some_work_for(1000);
        cout << ts() << " b| - end working, end of thread\n";
    }

    /* --- `start_a_thread` ---
     * `thread P{say_hello}` starts a new thread, which runs `say_hello` - while `main` goes on with the next line.
     * `join` waits until the thread has finished. Every thread must be joined before its `thread` object is destroyed;
     * otherwise the program ends right there, with `std::terminate`.
     * - !![#thread]
     */
    void start_a_thread() {
        print_function_header();

        cout << ts() << " 1| main starts thread P\n";
        thread P{say_hello};
        cout << ts() << " 2| P started\n";

        wait100ms();
        cout << ts() << " 3| after 100ms, threads running in parallel\n";
        wait100ms();
        cout << ts() << " 4| again 100ms, still running, now wait for P\n";

        P.join();                           // comment out, what happens?
        cout << ts() << " 5| P joined, done\n";
    }

    /* --- .`add_up` --- Adds n times `inc`. */
    void add_up(const long long inc, const long long n, long long& result) {
        cout << ts() << " a| - add " << inc << "\n";
        long long sum{0};
        for (int i{1}; i<=n; ++i) {
            result += inc;
            sum += inc;
        }
        cout << ts() << " b| - done, sum=" << sum << "\n";
    }

    /* --- `start_racing` ---
     * The arguments after the function are copied into the new thread - all of them, even where the function takes a
     * reference. `add_up` would get a reference to the copy, and `result` would stay 0 - the compiler sees that coming
     * and refuses. `std::ref(result)` passes the variable itself (we'll discuss how).
     * A lambda does the same with `[&result]`.
     */
    void start_racing() {
        print_function_header();

        long long result{0};
        const long long n{1000};
        cout << ts() << " 1| start two threads P and Q\n";

        thread P{add_up, +1, n, std::ref(result)};
        thread Q{add_up, -1, n, std::ref(result)};
        cout << ts() << " 2| P and Q started, now wait for them\n";

        P.join();
        Q.join();
        cout << ts() << " 3| both joined, result=" << result << '\n';
    }

}

/* --- `main` --- */
int main() {
    count_hardware_threads();
    start_a_thread();
    start_racing();

    return EXIT_SUCCESS;
}
