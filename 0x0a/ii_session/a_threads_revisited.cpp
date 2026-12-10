// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - A thread is a stack of its own and a set of registers, and the operating system decides when it runs - on which
 *   core, and for how long.
 * - Everything else is shared: the global variables, the heap, the code. Every thread sees the same addresses.
 * - `thread_local` is the exception: one variable per thread, found through a register that points to the current
 *   thread's block.
 * - A `std::thread` is a handle, 8 bytes. What the thread runs - the callable and a copy of its arguments - is copied
 *   into a block on the heap.
 * - `std::ref` and `[&]` hand a thread an address - valid only as long as the variable lives.
 * - Starting a thread costs tens of microseconds - thousands of function calls.
 *   The operating system must create each thread: a stack, a control block, a place in its schedule - and a system
 *   call or two. Tens of microseconds per thread. A function call takes a nanosecond or less - if it is not inlined
 *   away anyway. So a thread is worth it for work of milliseconds, not of microseconds; programs that need many small
 *   tasks keep a few threads alive and hand them work - a thread pool.
 * - A `std::jthread` joins in its destructor, and it can be asked to stop - cooperatively: the thread must look.
 */

#include <iostream>
#include <array>
#include <vector>
#include <memory>
#include <thread>
#include <chrono>
#include <functional>
#include <stop_token>
#include <cstdint>                          // for uintptr_t
#include <cstdlib>
#include <cbl/printing.hpp>
#include <cbl/stopwatch.hpp>
#include <cbl/heap_watch.hpp>
#include <cbl/tracer.hpp>

using std::cout, std::array, std::vector, std::thread, std::unique_ptr, std::make_unique, std::uintptr_t;
using std::jthread, std::stop_token;
using std::chrono::milliseconds;

/* ---- Content ---- */

// see below
thread_local int per_thread{0};
thread_local tracer tl_tracer{};

namespace {

    /* --- .`fill_squares` --- Writes the squares into the vector it gets. */
    void fill_squares(vector<long long>& squares) {
        for (long long i{0}; i < squares.size(); ++i) {
            squares[i] = i * i;
        }
    }

    /* --- `why_ref` ---
     * std::ref does make a copy. It just copies an address instead of the object.
     * Why the thread always copies. std::thread t{fill_squares, squares}; doesn't call fill right away. It has
     * to keep the function and its arguments until the new thread runs, possibly after main has moved on. So it
     * decay-copies every argument into its heap block. When the thread starts, it calls the function with those
     * copies.
     *
     * What std::ref is. std::ref(squares) returns a std::reference_wrapper<vector<long long>>. That's a tiny class
     * holding nothing but a pointer. In libstdc++ it's literally _Tp* _M_data;, and sizeof is 8. It has two features:
     * - It's copyable. The thread copies the wrapper into its block, which means copying 8 bytes of address.
     *   The vector itself is never touched.
     * - It converts back. It has operator T&() (and get()), which return *_M_data.
     */
    void why_ref() {
        print_function_header();

        vector<long long> squares(5);
        thread t{fill_squares, std::ref(squares)};
        t.join();
        cout << " 1| squares:" << cbl::to_string(squares) << '\n';
    }

    /* --- `what_is_thread_local` ---
     * `main` and three threads, and the address of a local variable in each. `main`'s stack is where it always was,
     * near the top of the address space. The threads' stacks are somewhere else - blocks that the thread library got
     * from the operating system when it created the thread.
     * The stacks are the same kind of memory as the heap - only the addresses and the size are fixed when the thread
     * starts. What does not fit, overflows.
     * - !![#thread]
     *
     * A `thread_local` variable: every thread has its own `per_thread`, created when the thread starts, destroyed when it
     * ends.
     * - !![#thread-local]
     *
     * A local variable belongs to one call: it's born when the function is entered and gone at the }, and other
     * functions only see it if you pass it along. A thread_local belongs to the thread: it lives from the thread's
     * start (or first use) to the thread's end, and every function the thread runs can reach it by name.
     * Things to watch:
     * - Thread pools: the variable outlives the task. The next task on the same worker sees the leftovers,
     *   such as a stale request ID or a half-filled cache.
     * - Coroutines and async code: they can resume on another thread, and then "my" thread-local is suddenly
     *   someone else's.
     */
    void what_is_thread_local() {
        print_function_header();
        cout << ts() << " 1| start threads\n";

        vector<thread> threads;
        for (int i{1}; i <= 3; ++i) {
            threads.emplace_back([i] {
                const auto p_tracer = &tl_tracer;               // creates it
                const auto wait{i*10};
                do_some_work_for(wait);
                cout << ts() << " a| - &tracer " << p_tracer << " " << &wait << '\n';
                wait100ms();
                cout << ts() << " b| - done\n";
            });
        }
        cout << ts() << " 2| all started, now wait\n";

        for (thread& t : threads) {
            t.join();
        }
        cout << ts() << " 3| all joined\n";
    }

    /* --- `ask_them_to_stop` ---
     * A `std::jthread` (C++20) is a `std::thread` that cleans up after itself: its destructor asks the thread to stop
     * and then joins it - no forgotten `join`, no `terminate`. If the function takes a `std::stop_token` as its first
     * parameter, the `jthread` passes one in, and the function looks at it every now and then. Asking is all anyone
     * can do - nobody kills a thread from outside; a worker that never looks is never stopped.
     * Three workers work in rounds of 20, 40 and 60 ms until they are asked. `main` does not join - it leaves the
     * block, and the destructors ask and join, one worker after the other. Which one first is the vector's business.
     */
    void ask_them_to_stop() {
        print_function_header();
        cout << ts() << " 1| start jthreads\n";
        {
            vector<jthread> workers;
            for (int i{1}; i <= 3; ++i) {
                workers.emplace_back([i](const stop_token& token) {
                    int rounds{0};
                    while (!token.stop_requested()) {
                        do_some_work_for(i*20);
                        ++rounds;
                    }
                    cout << ts() << " a| - worker " << i << " asked to stop, after " << rounds << " rounds\n";
                });
            }
            cout << ts() << " 2| all started, no join - just leave the block\n";
            wait100ms();
        }                                           // ~jthread, for each worker: request_stop(), then join()
        cout << ts() << " 3| all stopped and joined\n";
    }

}

/* --- `main` --- */
int main() {
    why_ref();
    what_is_thread_local();
    ask_them_to_stop();

    return EXIT_SUCCESS;
}
