// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

/* ---- Preamble ----
 *
 * Teaching Focus
 * - `std::async` runs a function in another thread and returns a `std::future` - a ticket for the result.
 *   `get()` waits for it.
 * - An exception in the function travels through the future: `get()` throws it in the thread that asks.
 * - `std::promise` is the other end of a future: a thread keeps the promise, another one waits for it.
 * - `launch::async` starts a thread; `launch::deferred` runs the function in the thread that calls `get()`.
 * - Between the two ends is a shared state, on the heap - the result, or the exception, and a flag.
 * - A trap: the destructor of a future from `std::async` waits for the thread.
 */

#include <iostream>
#include <future>                           // for async, future, promise
#include <thread>
#include <chrono>
#include <stdexcept>
#include <utility>
#include <cstdlib>
#include <cbl/printing.hpp>
#include <cbl/stopwatch.hpp>
#include <cbl/heap_watch.hpp>

using std::cout, std::future, std::promise, std::thread;
using std::chrono::milliseconds;


/* ---- Content ---- */

namespace {

    /* --- .`sum_up_to` --- The sum 1 + 2 + ... + n, slowly - it pretends to be work. */
    long long sum_up_to(const int n, const long long wait) {
        std::this_thread::sleep_for(milliseconds{wait});
        long long sum{0};
        for (int i{1}; i <= n; ++i) {
            sum += i;
        }
        return sum;
    }

    /* --- `get_a_result` ---
     * `std::async(std::launch::async, f, args...)` starts `f(args...)` in a new thread, and returns at once - with a
     * `future<long long>`. `main` does something else meanwhile, and `get()` waits for the result: 100 ms in all,
     * not 200.
     * `get()` can be called once: it moves the result out.
     * - !![#async]
     *
     * Details:
     * - `std::launch::async` starts. "Started" means the thread exists and is ready to run. When it actually gets
     *   a core is up to the operating system: possibly before async returns, possibly a few microseconds later.
     * - `std::launch::deferred` starts nothing. The function runs only when someone calls get() or wait(),
     *   in that caller's thread.
     * - Without a policy, `std::async` may choose either - in practice, the libraries start a thread.
     */
    void get_a_result() {
        print_function_header();

        future<long long> future_sum{std::async(std::launch::async, sum_up_to, 1000, 200)};

        const long long result_l{sum_up_to(1000, 100)};
        const long long result_a{future_sum.get()};

        cout << ts() << " 1| result_l=" << result_l             // here after 200ms (not 300ms)
                     << ", result_a=" << result_a << "\n";

        // niche feature `deferred`
        //
        // const auto id_of_the_runner = [] { return std::this_thread::get_id(); };
        // future<thread::id> eager{std::async(std::launch::async, id_of_the_runner)};
        // future<thread::id> lazy{std::async(std::launch::deferred, id_of_the_runner)};
        // const thread::id main_id{std::this_thread::get_id()};
        //
        // cout << ts() << " 2| async ran in main's thread? " << (eager.get() == main_id)
        //              << ", deferred? " << (lazy.get() == main_id) << '\n';
    }

    /* --- `wait_in_the_destructor` ---
     * The future of `std::async` is special: its destructor waits until the thread is done. So a future that is not
     * kept - the return value of `std::async`, thrown away - waits at the `;`. Two such calls in a row run one after
     * the other, not at the same time: 200 ms, not 100.
     */
    void wait_in_the_destructor() {
        print_function_header();

        std::async(std::launch::async, sum_up_to, 10,100);      // waits at the `;`
        std::async(std::launch::async, sum_up_to, 10,100);
        cout << ts() << " 1| thrown away: " << "\n";
    }


    /*
     * ref: the caller owns the promise, so it must outlive the thread.
     * move and lambda: the thread owns it.
     * async: the return value is the promise.
     */

    void calc_result_ref(promise<int>& p) {
        wait100ms();
        p.set_value(23);
    }
    void calc_result_move(promise<int> p) {
        wait100ms();
        p.set_value(42);
    }
    int calc_result_async() {
        wait100ms();
        return 99;
    }

    /* --- `keep_a_promise` ---
     * A `promise` and its `future` are two ends of one shared state. The thread gets the promise - moved, it cannot be
     * copied - and sets the value when it has it; `main` waits at the other end.
     */
    void keep_a_promise() {
        print_function_header();

        {
            cout << ts() << " 1| ref-example started" << '\n';
            promise<int> answer;
            future<int> result{answer.get_future()};

            std::jthread worker{calc_result_ref,std::ref(answer)};

            const int value{result.get()};
            cout << ts() << " 2| ref-example value=" << value << '\n';

            // `answer` should better live here; works because of declaration order
            // cout << ts() << " 2| ref-example value=" << result.get() << '\n';
        }

        {
            cout << ts() << " 3| move-example started" << '\n';
            promise<int> answer;
            future<int> result{answer.get_future()};

            std::jthread worker{calc_result_move,std::move(answer)};

            const int value{result.get()};
            cout << ts() << " 4| move-example value=" << value << '\n';
        }

        {
            cout << ts() << " 5| lambda-move-example started" << '\n';
            promise<int> answer;
            future<int> result{answer.get_future()};

            std::jthread worker{[p = std::move(answer)]() mutable {
                wait100ms();
                p.set_value(100);
            }};
            const int value{result.get()};
            cout << ts() << " 6| lambda-move-example value=" << value << '\n';
        }

        {
            cout << ts() << " 7| future-example started" << '\n';
            future<int> result{std::async(std::launch::async, calc_result_async)};
            const int value{result.get()};
            cout << ts() << " 8| future-example value=" << value << '\n';
        }

        {
            cout << ts() << " 9| lambda-future-example started" << '\n';
            future<int> result{std::async(std::launch::async, [] {
                wait100ms();
                return 123;
            })};
            const int value{result.get()};
            cout << ts() << "10| lambda-future-example value=" << value << '\n';
        }
    }

    /* --- `pass_an_exception` ---
     * The function throws in its thread; the future stores the exception, and `get()` throws it again - in `main`,
     * where it can be caught.
     */
    void pass_an_exception() {
        print_function_header();

        future<int> result{std::async(std::launch::async, []() -> int {
            throw std::runtime_error{"no result today"};
        })};
        try {
            cout << result.get();
        } catch (const std::exception& e) {
            cout << ts() << " 1| caught: " << e.what() << '\n';
        }
    }

}

/* --- `main` --- */
int main() {
    get_a_result();
    wait_in_the_destructor();
    keep_a_promise();
    pass_an_exception();

    return EXIT_SUCCESS;
}
