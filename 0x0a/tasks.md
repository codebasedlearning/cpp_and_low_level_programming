[© A.Voß, FH Aachen, codebasedlearning.dev](mailto:info@codebasedlearning.dev)

# Unit 0x0a - Tasks

## How to work on the tasks

- Work in a project of your own, outside this repository, as before - one `add_executable` per task. For threads, add
  `find_package(Threads REQUIRED)` and `link_libraries(Threads::Threads)` before the `add_executable`s, as in this
  unit's `CMakeLists.txt`.
- Programs with threads give different results in different runs. Run everything several times, as Debug and as
  Release - and do not trust a run that looks right.
- Measure as Release, with `stopwatch` - copy `stopwatch.hpp` from `utils/cbl` into your project where a task needs it.
  Your numbers depend on the number of cores: print `std::thread::hardware_concurrency()`.
- When you are done, compare your solution with the one in `iv_solutions` (once available), and ask an LLM of your
  choice (ChatGPT, Claude, ...) to review it - paste the task and your code. What does it criticize, and is it right?
  Check its claims before you believe them. If asked, post on Slido what you have learned.

<hr>

### 👉 Task 'Westwheat'

Two threads, one `vector`:

- Start two threads. Each appends `n` numbers to one global `std::vector<int>` with `push_back`, without any protection.
- Start with a small `n`, say 3. Does it work? Then increase `n` - 1,000, 100,000 - until the program loses elements,
  crashes, or hangs. Run each `n` several times, as Debug and as Release.
- What happens in the machine? `push_back` reads the size and the capacity, maybe allocates a bigger block, moves the
  elements there and frees the old block, writes the new element, and increases the size. Describe one way in which the
  two threads lose an element, and one way in which they crash the program.
- Protect the `vector` with a `std::mutex` and a `std::lock_guard`. Does it work now - every time?

<hr>

### 👉 Task 'Coldwall'

A sum, in parallel. Fill a `std::vector<int>` with 50 million random digits (0 to 9), and add them up:

- Split the vector into `k` parts of equal size; `k` threads add up one part each, into a `std::vector<long long> sums`
  with one element per thread; `main` adds up `sums` after `join`.
- Measure it for `k` = 1, 2, 3, ... up to twice `std::thread::hardware_concurrency()`, as Release. From how many threads
  on does it not get faster any more - and why there?
- Write the thread's function in two ways: (A) it adds every digit directly to its `sums[i]`; (B) it adds up in a local
  variable, and writes `sums[i]` once, at the end. Measure both with `k = 2` and `k = 4` - as Debug and as Release.
  Explain what you see, with the session in mind - and with what the optimizer may do with `sums[i]`.

Extension:

- A third way: one `std::atomic<long long>` for all threads, and every digit added to it with `+=`. How slow is it?

<hr>

### 👉 Task 'Granite Falls'

Implement the __trapezoidal rule__ from Unit 0x09 in a parallel fashion - the area of `x^3` in `[0,1.0]`, as there:

- `k` threads, each takes a part of the steps `1` to `n-1`. All of them add to one global `double sum`, protected by a
  `std::mutex`; `main` adds the two border values and multiplies by `h` after `join`.
- Lock in two ways: (A) each step adds its value to `sum` under a `std::lock_guard`; (B) each thread adds its values up
  in a local variable, and locks once, at the end.
- Measure both against the sequential version of unit 0x09, as Release, with 1,000 steps and with 10 million, and `k` =
  1, 2, 4, 8. When do the threads pay off? What does (A) cost - with one thread, and with more?

<hr>

### 👉 Task 'Otter Bay' 

**Work in progress.**

A producer and two consumers:

- A `std::queue<int>`, protected by a `std::mutex`, and a `std::condition_variable` that says "not empty".
- The producer puts the numbers 1 to 10,000 into the queue, then two times -1 - one for each consumer.
- Each consumer waits until the queue is not empty, takes a number, and adds it to its own sum - until it takes a -1.
- Print both sums and the total (it must be 50,005,000), and how the numbers were split between the consumers. Count for
  each consumer how often it found the queue empty.

Extension:

- A bounded queue: at most 10 numbers. The producer waits while the queue is full - a second condition variable, "not
  full". Count how often the producer waits, and the consumers.
- Replace `notify_one` by `notify_all`. Still correct? Count the wakeups.

<hr>

### 👉 Task 'Juniper Gate'

**Work in progress.**

A needle in a haystack, searched by `k` threads - and the first one that finds it keeps a `std::promise`:

- Fill a `std::vector<int>` with 50 million random numbers from 0 to 999,999,999. The needle is 1,234,567,890 - it is
  only where you put it: at 90 % of the vector.
- Split the vector into `k` parts, and start one `std::jthread` per part. The thread that finds the needle calls
  `set_value` with the index on one shared `std::promise<std::size_t>`. `main` waits at the `future`, and prints the
  index as soon as it is there - while the other threads are still searching.
- Stop the others, as in the session: the function takes a `std::stop_token` and looks at it every few thousand
  elements; the destructor of a `jthread` asks it to stop.
- Two needles, each near the beginning of another part: what happens when the second thread calls `set_value`, too?
  Catch it, and print the message. Do you see it in every run?
- No needle: who tells `main` that there is nothing to find? Hand the promise to the threads in a `std::shared_ptr`,
  and let `main` drop its own. What does `get()` do when the last thread is done - and what happens if `main` keeps
  its `shared_ptr`?
- Measure against one `std::find` over the whole vector, as Release, with `k` = 1, 2, 4, 8. Why can it be more than
  `k` times faster? Where would the needle have to be for the threads to gain nothing?

Extension:

- Without a promise: one `std::async` per part, each returns the index, or -1. Measure it, too. What does `main` have
  to wait for now - and what does a promise give you that the futures of `std::async` do not?

<hr>

### 👉 Task 'AI' - Two Opinions

Two answers to the question "Is this `transfer` thread-safe, when several threads move money between the same
accounts?", as an LLM might write them:

```cpp
class account {
public:
    int balance() const { const std::lock_guard lock{m_}; return balance_; }
    void deposit(const int amount) { const std::lock_guard lock{m_}; balance_ += amount; }
    void withdraw(const int amount) { const std::lock_guard lock{m_}; balance_ -= amount; }
private:
    mutable std::mutex m_;
    int balance_{0};
};

void transfer(account& from, account& to, const int amount) {
    if (from.balance() >= amount) {
        from.withdraw(amount);
        to.deposit(amount);
    }
}
```

> **Answer A:** Yes. Every member function of `account` locks the mutex, so a balance is never read and written at the
> same time - there is no data race. And a program without data races has no race conditions, so `transfer` is
> thread-safe. The mutex must be `mutable`, because `balance()` is `const` - and it is.

> **Answer B:** No. Between `balance()` and `withdraw()`, another thread may withdraw from the same account - the check
> is out of date when the money is taken, and the balance can drop below zero. Lock both mutexes for the whole
> transfer, first the one of `from`, then the one of `to`, and do the check and both changes inside. That cannot
> deadlock: a deadlock needs a thread that locks a mutex it already holds. And on a machine with a single core, both
> versions are safe anyway - the threads take turns.

- Go through both answers statement by statement: which ones are right, which are wrong?
- Check them: two accounts with 100 each, and two threads, each with a million transfers of 1 to 50 in a random
  direction. Count how often `from` is below zero after a transfer, and print the total at the end. Then B's version -
  a member function, so that it reaches both mutexes - and then one with `std::scoped_lock`. Run each several times,
  and on a single core, too: `taskset -c 0 ./program` (Linux; macOS cannot pin a program to a core).
- What does `transfer(a, a, 10)` do in B's version - and with `std::scoped_lock`?
- If you have an LLM at hand, ask it the same question. Does it make one of these mistakes?

Our results: [answers](../docs/answers.md#ai-0x0a).

<hr>

### 👉 Task 'Couch Potato' - Recurring homework

- If you have not completed the tasks in the exercise, complete them at home.
- Work through the required study: all `study_*` files in `iii_follow_up`.
- If you are curious: the `tinker_*` files there.

<hr>

## Comprehension Check

Answers: [comprehension check 0x0a](../docs/answers.md#check-0x0a).

- I can say what a thread has of its own and what it shares with the others.
- I can explain `thread_local`, and how the machine finds a thread's variable.
- I can start threads with functions and lambdas, pass arguments and references, and join them.
- I can explain what a `std::thread` is.
- I can explain why `++counter` loses updates with two threads - in the machine, on x86-64 and on ARM64.
- I can explain why a data race is undefined behavior.
- I can use `std::atomic`.
- I can protect data with a mutex.
- I can explain a deadlock.
- I can wait with a condition variable and a predicate - and say why the predicate is needed. (follows)
- I can get a result or an exception from another thread with `std::async` and `std::future`, or with a `std::promise`.
