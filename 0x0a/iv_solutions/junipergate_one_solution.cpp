// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

// One solution for task 'Juniper Gate', see ../tasks.md. Measure as Release.

#include <iostream>
#include <vector>
#include <thread>
#include <future>
#include <memory>
#include <random>
#include <algorithm>
#include <stop_token>
#include <cstddef>
#include <cstdlib>
#include <cbl/stopwatch.hpp>                // in your project: a copy of `stopwatch.hpp`

using std::cout, std::vector, std::jthread, std::stop_token, std::promise, std::future, std::future_error;
using std::shared_ptr, std::make_shared, std::size_t;

constexpr int needle{1'234'567'890};        // larger than every random number - it is only where we put it
constexpr size_t chunk{4096};               // how many elements between two looks at the stop token

/*
 * One part of the hay, [begin, end), a chunk at a time - and between two chunks a look at the token: has `main` asked
 * us to stop? Who finds the needle keeps the promise. Several threads may call `set_value` on the same promise - it
 * locks inside, as if it had a mutex - but only the first one succeeds; the others get a `future_error`.
 * `answer` is a reference to this thread's own copy of the `shared_ptr`: `jthread` copies its arguments into the
 * thread, like `thread`.
 */
void search(const stop_token& token, const vector<int>& hay, const size_t begin, const size_t end,
            const shared_ptr<promise<size_t>>& answer) {
    for (size_t from{begin}; from < end; from += chunk) {
        if (token.stop_requested()) {
            return;
        }
        const auto first{hay.begin() + static_cast<std::ptrdiff_t>(from)};
        const auto last{hay.begin() + static_cast<std::ptrdiff_t>(std::min(from + chunk, end))};
        const auto found{std::find(first, last, needle)};
        if (found != last) {
            const auto index{static_cast<size_t>(found - hay.begin())};
            try {
                answer->set_value(index);
            } catch (const future_error& e) {
                cout << "    " << index << " too late: " << e.what() << '\n';
            }
            return;
        }
    }
}

/*
 * `k` threads, one part each. The promise is shared by the threads - and only by them: `main` drops its `shared_ptr`
 * once all threads have theirs. When the last thread is done, the last `shared_ptr` destroys the promise - and a
 * promise destroyed without a value breaks: `get()` throws a `future_error`, `broken_promise`. That is the answer
 * "not found", from nobody in particular. If `main` kept its copy, the promise could never break, and `get()` would
 * wait forever.
 * `get()` returns as soon as one thread has found the needle - the others are still searching. Leaving the function
 * destroys the `jthread`s: `request_stop()` and `join()`, and the others stop at their next look at the token.
 */
long long search_with_promise(const vector<int>& hay, const int k) {
    auto answer{make_shared<promise<size_t>>()};
    future<size_t> result{answer->get_future()};
    vector<jthread> workers;
    for (int t{0}; t < k; ++t) {
        const size_t begin{hay.size() * static_cast<size_t>(t) / static_cast<size_t>(k)};
        const size_t end{hay.size() * static_cast<size_t>(t + 1) / static_cast<size_t>(k)};
        workers.emplace_back(search, std::cref(hay), begin, end, answer);
    }
    answer.reset();                         // from now on, only the threads hold the promise
    try {
        return static_cast<long long>(result.get());
    } catch (const future_error& e) {
        if (e.code() != std::future_errc::broken_promise) {
            throw;
        }
        return -1;
    }
}

/*
 * Extension: one `std::async` per part, each returns the index - or -1. A future per thread, no promise. But `main` can
 * only ask the futures one after the other: if the needle is in the last part, it waits for all parts before it,
 * searched to the end - nobody tells them to stop. And the futures of `std::async` wait in their destructors anyway.
 */
long long search_with_async(const vector<int>& hay, const int k) {
    vector<future<long long>> results;
    for (int t{0}; t < k; ++t) {
        const size_t begin{hay.size() * static_cast<size_t>(t) / static_cast<size_t>(k)};
        const size_t end{hay.size() * static_cast<size_t>(t + 1) / static_cast<size_t>(k)};
        results.push_back(std::async(std::launch::async, [&hay, begin, end]() -> long long {
            const auto first{hay.begin() + static_cast<std::ptrdiff_t>(begin)};
            const auto last{hay.begin() + static_cast<std::ptrdiff_t>(end)};
            const auto found{std::find(first, last, needle)};
            return found == last ? -1 : found - hay.begin();
        }));
    }
    for (future<long long>& r : results) {
        if (const long long index{r.get()}; index >= 0) {
            return index;
        }
    }
    return -1;
}

int main() {
    cout << "hardware threads: " << std::thread::hardware_concurrency() << '\n';

    constexpr size_t n{50'000'000};
    vector<int> hay(n);
    std::mt19937 generator{42};
    std::uniform_int_distribution<int> numbers{0, 999'999'999};
    for (int& x : hay) {
        x = numbers(generator);
    }

    // No needle: nobody keeps the promise. (The result first, then the line - the threads print, too.)
    const long long none{search_with_promise(hay, 4)};
    cout << "no needle:   " << none << '\n';

    // Two needles, each near the start of a part (k = 4): both threads find one, at almost the same time.
    const size_t second{n / 4 + 1000};
    const size_t third{n / 2 + 1000};
    hay[second] = needle;
    hay[third] = needle;
    const long long first_of_two{search_with_promise(hay, 4)};
    cout << "two needles: " << first_of_two << '\n';
    hay[second] = 0;
    hay[third] = 0;

    // One needle, at 90 %: one `std::find` against k threads.
    const size_t where{n / 10 * 9};
    hay[where] = needle;
    stopwatch watch{};
    const auto found{std::find(hay.begin(), hay.end(), needle) - hay.begin()};
    cout << "one needle at " << where << "\n  std::find:  " << found << ", " << watch.elapsed_ms() << " ms\n";
    for (const int k : {1, 2, 4, 8}) {
        watch.reset();
        const long long with_promise{search_with_promise(hay, k)};
        const double promise_ms{watch.elapsed_ms()};
        watch.reset();
        const long long with_async{search_with_async(hay, k)};
        const double async_ms{watch.elapsed_ms()};
        cout << "  k=" << k << " promise: " << with_promise << ", " << promise_ms << " ms; async: " << with_async
             << ", " << async_ms << " ms\n";
    }

    // Our runs, Release, gcc 11 on ARM64 Linux (a VM on an Apple M chip, 4 cores):
    // - No needle: -1, every time - the broken promise.
    // - Two needles: the one in the second part wins, almost always. 25,001,000 is reported "too late" - or not at
    //   all: `main` has its answer, leaves the function, and the stop request reaches the other thread before its
    //   needle. Now and then the third part wins (x86-64). The text is the library's: libstdc++ says "Promise already
    //   satisfied", libc++ "The state of the promise has already been set".
    // - One needle at 90 %: `std::find` 7.5 ms. With the promise, k = 2: 3.5 ms, k = 4: 1.5 ms - five times faster
    //   with four threads. No magic: the fourth part starts at 75 %, so the thread that finds the needle searches 15 %
    //   of the hay, not 90 %. The speedup is a matter of where the needle is: at 10 %, the first thread would have to
    //   search exactly as far as `std::find`, and the threads would gain nothing.
    // - With `std::async`, k = 4: 2.3 ms - the first three parts are searched to their end, 25 % each, before `main`
    //   even asks the fourth future. A promise gets the answer from whoever is first; the futures answer in the order
    //   `main` asks them.
    // - k = 8: no better than four, 1.8 to 2.5 ms - four cores.

    return EXIT_SUCCESS;
}
