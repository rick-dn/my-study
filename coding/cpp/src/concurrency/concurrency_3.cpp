// =====================================================================
// TASK C3: the mutex: making the gap uninterruptible
// =====================================================================
//
// Drill format: everything is written except ONE line per station.
// Five stations. The joins are written for you this time -- you have
// done those twice.
//
// CONCEPT
//   concurrency_2 lost increments because ++count is load / add / store
//   and the other thread could act in between. A MUTEX (mutual
//   exclusion) closes that gap: only one thread at a time may hold it,
//   and the others WAIT at the lock until it is free.
//
//       std::mutex m;                      // the lock itself
//       {
//           std::lock_guard<std::mutex> lock(m);   // locks here
//           ++count;                               // only one thread
//       }                                          // unlocks here
//
//   Note what is NOT happening: the counter is not "made safe". A
//   mutex protects a REGION OF CODE, and it only works because every
//   thread agrees to take the same lock before touching the data.
//   Nothing in the language enforces that agreement -- one thread that
//   forgets, and the protection is gone.
//
// WHY lock_guard AND NOT m.lock() / m.unlock()
//   This is RAII, exactly as in unique_ptr: the constructor locks, the
//   destructor unlocks, and the destructor runs however the scope is
//   left -- early return, break, or a thrown exception. A missed
//   unlock() is worse than a leaked pointer: every other thread blocks
//   on it forever and the program simply stops.
//
//   The mutex is also NON-COPYABLE, on purpose. Two copies of a lock
//   would protect nothing, so the library makes that impossible to
//   write. This is why station 2 can only have one answer.
//
// TOOLBOX
//   #include <mutex>
//   std::mutex m;
//   std::lock_guard<std::mutex> lock(m);   lock now, unlock at scope end
//   std::ref(m)                            share the mutex with a thread
//
// EXPERIMENT 1: comment out your lock_guard line and run it. The losses
//               from concurrency_2 come straight back. One line.
// EXPERIMENT 2: move the lock_guard OUT of the for loop, so it is taken
//               once per thread instead of once per increment. The
//               total stays correct -- look at the TIME instead. Each
//               thread now holds the lock for its whole loop, so the
//               second thread waits for the first to finish entirely.
//               You are paying for two threads and running sequentially.
// EXPERIMENT 3: compare both of those times with PART B, which does the
//               same number of increments on ONE thread with no lock.
//               The locked two-thread version is often SLOWER. Work out
//               why before reading on: you are taking and releasing a
//               lock 200,000 times to protect an operation that takes
//               about a nanosecond.
//
// QUESTION: the mutex protects the counter -- but from WHAT, exactly?
//           Both threads still execute ++count the same 100,000 times
//           each, in the same order, on the same variable.
//
// Build: cmake --build build --target concurrency_3
//        ./build/concurrency_3
// =====================================================================

#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

constexpr int kLoops = 100000;

// ---- STATION 2 -------------------------------------------------------
// Requirement: countFixes needs access to the SAME mutex as every other
// thread. Write the second parameter: name it m.
// TODO (1 line, inside the parentheses below)
void countFixes(int& count, std::mutex& m, int n)
{
    for (int i = 0; i < n; ++i)
    {
        // ---- STATION 3 -----------------------------------------------
        // Requirement: hold the lock for this one increment, and release
        // it again at the end of this iteration.
        // TODO (1 line)
        std::lock_guard<std::mutex> lock(m);
        ++count;
    }
}

// PART B: nothing to do. One thread, no lock, same amount of work.
void countAlone(int& count, int n)
{
    for (int i = 0; i < n; ++i)
    {
        ++count;
    }
}

int main()
{
    int total = 0;

    // ---- STATION 1 ---------------------------------------------------
    // Requirement: the lock that both threads will share.
    // TODO (1 line)
    std::mutex m;

    const auto t0 = std::chrono::steady_clock::now();

    // ---- STATION 4 ---------------------------------------------------
    // Requirement: launch thread `a` running countFixes, sharing `total`
    // and the mutex, doing kLoops increments.
    // TODO (1 line)
    std::thread a(countFixes, std::ref(total), std::ref(m), kLoops);


    // ---- STATION 5 ---------------------------------------------------
    // Requirement: launch thread `b`, exactly the same.
    // TODO (1 line)
    std::thread b(countFixes, std::ref(total), std::ref(m), kLoops);

    a.join();
    b.join();

    const auto t1 = std::chrono::steady_clock::now();
    const auto locked_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

    std::cout << "PART A: two threads, mutex per increment\n";
    std::cout << "  expected: " << kLoops * 2 << "\n";
    std::cout << "  actual:   " << total << "\n";       // expect: exactly 200000
    std::cout << "  time:     " << locked_us << " us\n";

    // ---- PART B: nothing to write -------------------------------------
    int solo = 0;
    const auto t2 = std::chrono::steady_clock::now();
    countAlone(solo, kLoops * 2);
    const auto t3 = std::chrono::steady_clock::now();
    const auto solo_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();

    std::cout << "\nPART B: one thread, no mutex\n";
    std::cout << "  actual:   " << solo << "\n";        // expect: exactly 200000
    std::cout << "  time:     " << solo_us << " us\n";

    std::cout << "\nthe two-thread version is "
              << (locked_us > solo_us ? "SLOWER" : "faster")
              << " than doing it all on one thread\n";

    return 0;
}

// ANSWER:
