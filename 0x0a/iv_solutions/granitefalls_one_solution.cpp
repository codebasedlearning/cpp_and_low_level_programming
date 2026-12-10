// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

// One solution for task 'Granite Falls', see ../tasks.md. Measure as Release.

#include <iostream>
#include <iomanip>                          // for setprecision
#include <vector>
#include <thread>
#include <mutex>
#include <functional>
#include <cstdlib>
#include <cbl/stopwatch.hpp>                // in your project: a copy of `stopwatch.hpp`

using std::cout, std::vector, std::thread, std::mutex, std::lock_guard, std::scoped_lock, std::function;

/*
 * The trapezoidal rule of unit 0x09, as it was: the area below `f` in [a, b], with `n` steps - the border values
 * count half, the inner ones `f(a + i*h)`, i = 1 ... n-1, count fully.
 */
double integrate(const function<double(double)>& f, const double a, const double b, const int n) {
    const double h{(b - a) / n};
    double sum{(f(a) + f(b)) / 2.0};
    for (int i{1}; i < n; ++i) {
        sum += f(a + i * h);
    }
    return sum * h;
}

// The sum of the inner values, for all threads - and the mutex that protects it.
mutex sum_mutex;
double sum{0.0};

// (A) Every step locks. `f` is computed before the lock - what needs no protection stays outside: the lock is held
// only for the `+=`.
void add_each_step(const function<double(double)>& f, const double a, const double h, const int first, const int last) {
    for (int i{first}; i < last; ++i) {
        const double y{f(a + i * h)};
        const lock_guard lock{sum_mutex};
        sum += y;
    }
}

// (B) A local sum, nothing shared - and one lock at the end. `scoped_lock` (C++17) is `lock_guard` for any number of
// mutexes at once; for one, they are the same.
void add_once(const function<double(double)>& f, const double a, const double h, const int first, const int last) {
    double mine{0.0};
    for (int i{first}; i < last; ++i) {
        mine += f(a + i * h);
    }
    const scoped_lock lock{sum_mutex};
    sum += mine;
}

using worker = void (*)(const function<double(double)>&, double, double, int, int);

// The inner steps 1 ... n-1, split into `k` parts of (almost) equal size, one thread per part. The border values and
// the `* h` are done by `main`'s thread, after `join`.
double integrate_in_parallel(const worker w, const function<double(double)>& f, const double a, const double b,
                             const int n, const int k) {
    const double h{(b - a) / n};
    sum = 0.0;
    vector<thread> threads;
    for (int t{0}; t < k; ++t) {
        const int first{1 + static_cast<int>(static_cast<long long>(n - 1) * t / k)};
        const int last{1 + static_cast<int>(static_cast<long long>(n - 1) * (t + 1) / k)};
        threads.emplace_back(w, std::cref(f), a, h, first, last);
    }
    for (thread& t : threads) {
        t.join();
    }
    return (sum + (f(a) + f(b)) / 2.0) * h;     // after `join`: no other thread touches `sum` any more
}

int main() {
    cout << "hardware threads: " << thread::hardware_concurrency() << '\n' << std::setprecision(15);
    const function<double(double)> cube{[](const double x) { return x * x * x; }};

    for (const int n : {1'000, 10'000'000}) {
        stopwatch watch{};
        const double sequential{integrate(cube, 0.0, 1.0, n)};
        cout << n << " steps\n  sequential:      " << sequential << ", " << watch.elapsed_ms() << " ms\n";
        for (const int k : {1, 2, 4, 8}) {
            watch.reset();
            const double each_step{integrate_in_parallel(add_each_step, cube, 0.0, 1.0, n, k)};
            const double each_step_ms{watch.elapsed_ms()};
            watch.reset();
            const double once{integrate_in_parallel(add_once, cube, 0.0, 1.0, n, k)};
            const double once_ms{watch.elapsed_ms()};
            cout << "  k=" << k << " (A) each step: " << each_step << ", " << each_step_ms << " ms\n"
                 << "      (B) once:      " << once << ", " << once_ms << " ms\n";
        }
    }

    // Our runs, Release, gcc 11 on ARM64 Linux (a VM on an Apple M chip, 4 cores) - and gcc 13 and clang 18 on x86-64
    // Linux (2 cores), with the same story:
    // - 1,000 steps: sequential about 5 us, every parallel version 40 us or more. Starting the threads costs more than
    //   the whole integral - and the more threads, the more it costs.
    // - 10 million steps: sequential 7.5 ms. (B) 4 ms with two threads, 2.2 ms with four - more than three times
    //   faster; with eight, slower again: four cores, and threads that wait for one. (x86-64, two cores: from 27 ms
    //   down to 13 to 17 ms.)
    // - (A) is a disaster: six times slower already with one thread - lock and unlock, 10 million times, with nobody
    //   waiting - and 40 times slower with two or more threads, 300 to 370 ms: they fight for the mutex and for the
    //   cache line of `sum`, and a thread that finds the mutex taken goes to sleep (a futex) and must be woken. And the
    //   `+=` runs one thread at a time anyway.
    // - The numbers: the exact area is 0.25, and for x^3 the trapezoidal rule is off by exactly h^2/4 - 2.5e-7 with
    //   1,000 steps. With 10 million steps that is 2.5e-15, smaller than what rounding does. (A) gives other last
    //   digits in every run: the values are added in another order each time, and floating-point addition is not
    //   associative. (B) gave the same digits for the same `k` in all our runs - `k` partial sums, each computed in a
    //   fixed order - but not the same as the sequential sum, nor for another `k`. With more than two partial sums,
    //   the order in which they arrive could change the last digit, too.

    return EXIT_SUCCESS;
}
