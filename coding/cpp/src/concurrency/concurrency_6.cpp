// =====================================================================
// TASK C6: std::atomic, and what "ordering" means
// =====================================================================
//
// Drill format: everything is written except ONE line per station.
// Five stations, starting with the include.
//
// CONCEPT
//   Three ways to fix ++count, and you have now seen two:
//
//     mutex    make the gap EXCLUSIVE   -- one thread in the region
//     atomic   make the gap IMPOSSIBLE  -- the operation is indivisible
//     futures  remove the sharing       -- nothing to protect
//
//   std::atomic<int> makes load/add/store a single uninterruptible
//   machine instruction (on x86: `lock xadd`). No other thread can
//   observe a half-finished increment, so no update can be lost.
//
//   Look closely at what changes in PART A: the loop body is still just
//
//       ++count;
//
//   character for character identical to the broken concurrency_2. Only
//   the TYPE of count changed. That is the whole intervention.
//
//   Like std::mutex, std::atomic is non-copyable -- for the same
//   reason. Two copies of a counter would count separately.
//
// THE SECOND THING ATOMICS DO, WHICH IS THE REAL SUBJECT
//   "Atomic" means indivisible. It does NOT, by itself, mean "happens
//   in the order I wrote". Compilers reorder instructions, and so do
//   CPUs. Both are allowed to, as long as a SINGLE thread cannot tell.
//   Another thread can tell.
//
//   The classic case -- publishing data with a flag:
//
//       // producer                     // consumer
//       data = 42;                      while (!ready) {}
//       ready = true;                   use(data);        // 42? or 0?
//
//   If those two stores can be reordered, the consumer can see
//   ready == true while data is still 0. Making `ready` atomic stops
//   it being torn, but on its own does not stop the REORDERING.
//
//   That is what memory_order is for:
//
//     release (on the store)  nothing written before it may move after
//     acquire (on the load)   nothing read after it may move before
//
//   A release-store paired with an acquire-load of the same variable
//   creates HAPPENS-BEFORE: everything the producer did before the
//   release is guaranteed visible to the consumer after the acquire.
//
//   This is also the answer to the open question from concurrency_5:
//   get() is an acquire. It does not merely wait -- it guarantees you
//   SEE everything the task wrote.
//
//   The default for every atomic operation is memory_order_seq_cst,
//   the strongest and slowest. It is the right default: you reach for
//   a weaker one only with a measurement in hand.
//
// AN HONEST WARNING ABOUT YOUR MACHINE
//   You cannot observe store-store reordering on x86. Intel and AMD
//   CPUs are strongly ordered, so the hardware will not reorder those
//   two stores no matter what you write. A demo of the bug would pass
//   on your laptop and teach you the wrong lesson.
//
//   It is NOT theoretical, though: ARM and RISC-V are weakly ordered
//   and will reorder exactly this. Your flight controller is ARM. Code
//   that relies on x86's accidental strictness is broken code that
//   happens to run. The compiler is also free to reorder on x86 -- that
//   part you could hit at -O2 today.
//
// TOOLBOX
//   #include <atomic>
//   std::atomic<int> count{0};
//   ++count;                            indivisible, seq_cst
//   count.fetch_add(1);                 the same thing, spelled out
//   count.fetch_add(1, std::memory_order_relaxed);   atomic, unordered
//   count.load() / count.store(v)
//
// EXPERIMENT 1: change std::atomic<int> back to plain int in station 2
//               (and station 3) and run it. concurrency_2 returns.
// EXPERIMENT 2: compare PART A's time with PART C's mutex version in
//               the same run, and with the 417 us single-threaded
//               figure from concurrency_3. Atomics are much cheaper
//               than a mutex and much more expensive than nothing.
//
// QUESTION: PART B counts with memory_order_relaxed and still gets
//           exactly 200000. So relaxed is safe for a counter. Why would
//           it NOT be safe for the `ready` flag above?
//
// Build: cmake --build build --target concurrency_6
//        ./build/concurrency_6
// =====================================================================

// ---- STATION 1 -------------------------------------------------------
// Requirement: the header that declares std::atomic.
// TODO (1 line)
#include <atomic>

// For the parts written for you.
#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

constexpr int kLoops = 100000;

// ---- STATION 3 -------------------------------------------------------
// Requirement: countFixes shares ONE counter with every other thread,
// and that counter must be the indivisible kind. Write the first
// parameter: name it count.
// TODO (1 line, inside the parentheses below)
void countFixes(std::atomic<int>& count, int n)
{
    for (int i = 0; i < n; ++i)
    {
        // ++count;            // unchanged from the broken version
        count.fetch_add(1);
    }
}

// PART B, written for you: atomic, but explicitly unordered.
void countRelaxed(std::atomic<int>& count, int n)
{
    for (int i = 0; i < n; ++i)
    {
        count.fetch_add(1, std::memory_order_relaxed);
    }
}

// PART C, written for you: the mutex version, for comparison.
void countLocked(int& count, std::mutex& m, int n)
{
    for (int i = 0; i < n; ++i)
    {
        std::lock_guard<std::mutex> lock(m);
        ++count;
    }
}

template <class F>
long long timeTwoThreads(F&& launchPair)
{
    const auto t0 = std::chrono::steady_clock::now();
    launchPair();
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
}

int main()
{
    // ---- STATION 2 ---------------------------------------------------
    // Requirement: the shared counter, starting at 0, of the type that
    // cannot lose an increment.
    // TODO (1 line)
    std::atomic<int> count{0};

    const auto atomic_us = timeTwoThreads([&] {
        // ---- STATION 4 -----------------------------------------------
        // Requirement: launch thread `a` running countFixes over the
        // shared counter, kLoops times.
        // TODO (1 line)
        std::thread a(countFixes, std::ref(count), kLoops);


        // ---- STATION 5 -----------------------------------------------
        // Requirement: launch thread `b`, the same.
        // TODO (1 line)
        std::thread b(countFixes, std::ref(count), kLoops);

        a.join();
        b.join();
    });

    std::cout << "PART A: atomic counter (default seq_cst)\n";
    std::cout << "  total: " << count << "\n";          // expect: exactly 200000
    std::cout << "  time:  " << atomic_us << " us\n";

    // ---- PART B: nothing to write -------------------------------------
    std::atomic<int> relaxed{0};
    const auto relaxed_us = timeTwoThreads([&] {
        std::thread a(countRelaxed, std::ref(relaxed), kLoops);
        std::thread b(countRelaxed, std::ref(relaxed), kLoops);
        a.join();
        b.join();
    });

    std::cout << "\nPART B: atomic counter, memory_order_relaxed\n";
    std::cout << "  total: " << relaxed << "\n";        // expect: exactly 200000
    std::cout << "  time:  " << relaxed_us << " us\n";

    // ---- PART C: nothing to write -------------------------------------
    int locked = 0;
    std::mutex m;
    const auto locked_us = timeTwoThreads([&] {
        std::thread a(countLocked, std::ref(locked), std::ref(m), kLoops);
        std::thread b(countLocked, std::ref(locked), std::ref(m), kLoops);
        a.join();
        b.join();
    });

    std::cout << "\nPART C: plain int + mutex\n";
    std::cout << "  total: " << locked << "\n";
    std::cout << "  time:  " << locked_us << " us\n";

    std::cout << "\natomic was " << (locked_us / (atomic_us ? atomic_us : 1))
              << "x faster than the mutex\n";

    return 0;
}

// ANSWER:
