// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - `++counter` is three steps in the machine: load, add, store. Two threads can interleave them - and an increment
 *   is lost.
 * - A data race - two threads, the same variable, at least one writes, no synchronization - is undefined behavior.
 *   The compiler may assume that it does not happen: it turns a loop of increments into one `add`, and removes a
 *   loop that waits for a plain `bool`.
 * - So the results of a race are not "sometimes wrong": they depend on the compiler, the options, the processor, and
 *   the moment. `volatile` does not help.
 *
 *    * - `std::atomic<int>` is an `int` - 4 bytes, no lock inside - whose operations are single steps for all cores:
 *   `++a` is `lock add` on x86-64, `ldadd` on ARM64. Two threads count to two million.
 * - An `atomic<bool>` is a flag another thread can wait for: every load is a real load, and everything written before
 *   the flag is visible after it.
 * - A `mutex` protects more than one variable, for as long as it is locked. A free mutex costs one atomic instruction;
 *   a taken one puts the waiting thread to sleep - a system call.
 * - Measured an atomic gets slower when two cores compete for it, a mutex much slower.
 */

#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <cbl/printing.hpp>

using std::cout, std::thread;

/* ---- Content ---- */

namespace {

    constexpr long long n{10000000};            // seems ok for 1000, not so for 1000000

    /* --- .`add_up` --- Adds n times `inc`. */
    void add_up(long long inc, long long& result) {
        long long sum{0};
        for (int i{1}; i <= n; ++i) {
            result += inc;
            sum += inc;
        }
    }

    /* --- `start_racing` ---
     * Two threads, the same memory location, at least one of them writes, and nothing orders the accesses: a data race,
     * and undefined behavior - not "a wrong number now and then". The compiler optimizes every thread as if it were
     * alone, and the processor may reorder loads and stores as long as its own thread cannot tell.
     * - !![#race-condition]
     */
    void start_racing() {
        print_function_header();

        long long result{0};
        cout << ts() << " 1| start two threads P and Q\n";

        thread P{add_up, +1, std::ref(result)};
        thread Q{add_up, -1, std::ref(result)};
        cout << ts() << " 2| P and Q started, now wait for them\n";

        P.join();
        Q.join();
        cout << ts() << " 3| both joined, result=" << result << '\n';
    }

    /* --- .`atomic_counter` ---
     * An atomic `int`, counted up with `++` or `+=` but only some operators exist.
     * `sizeof(atomic<long long>)` is 8 - the `long long`, nothing else.
     * - !![#atomic]
     */
    std::atomic<long long> atomic_counter{0};

    /* --- .`add_atomic_up` --- Adds n times `inc`. */
    void add_atomic_up(long long inc, std::atomic<long long>& result) {
        long long sum{0};
        for (int i{1}; i <= n; ++i) {
            result += inc;
            sum += inc;
        }
    }

    /* --- `start_atomic_racing` --- */
    void start_atomic_racing() {
        print_function_header();

        cout << ts() << " 1| start two threads P and Q\n";

        thread P{add_atomic_up, +1, std::ref(atomic_counter)};
        thread Q{add_atomic_up, -1, std::ref(atomic_counter)};
        cout << ts() << " 2| P and Q started, now wait for them\n";

        P.join();
        Q.join();
        cout << ts() << " 3| both joined, result=" << atomic_counter << '\n';
    }

    /* --- .`mutex` ---
     * A `mutex` is 40 bytes with glibc on x86-64, 48 on ARM64 - a counter of who holds it, and who waits. It
     * protects whatever the code between lock and unlock touches: here one `int`, in practice often a whole structure -
     * a `vector` and its size, a map and a count. `lock_guard` locks it, and unlocks at the `}`, also when an exception
     * leaves the block (see previous snippets: RAII).
     * - !![#mutex]
     */
    std::mutex guard;

    /* --- .`add_locked_up` --- Adds n times `inc`. */
    void add_locked_up(long long inc, long long& result) {
        long long sum{0};
        for (int i{1}; i <= n; ++i) {
            const std::lock_guard lock{guard};
            result += inc;
            sum += inc;
        }
    }

    /* --- `start_locked_racing` --- */
    void start_locked_racing() {
        print_function_header();

        long long result{0};
        cout << ts() << " 1| start two threads P and Q\n";

        thread P{add_locked_up, +1, std::ref(result)};
        thread Q{add_locked_up, -1, std::ref(result)};
        cout << ts() << " 2| P and Q started, now wait for them\n";

        P.join();
        Q.join();
        cout << ts() << " 3| both joined, result=" << result << '\n';
    }

    /* --- `start_clever_racing` --- */
    void start_clever_racing() {
        print_function_header();

        long long resultP{0};
        long long resultQ{0};
        cout << ts() << " 1| start two threads P and Q\n";

        thread P{add_up, +1, std::ref(resultP)};
        thread Q{add_up, -1, std::ref(resultQ)};
        cout << ts() << " 2| P and Q started, now wait for them\n";

        P.join();
        Q.join();
        cout << ts() << " 3| both joined, result=" << resultP+resultQ << '\n';
    }

}

/* --- `main` --- */
int main() {
    start_racing();
    start_atomic_racing();
    start_locked_racing();
    start_clever_racing();

    return EXIT_SUCCESS;
}
