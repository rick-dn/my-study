// =====================================================================
// TASK C5: std::future and std::async: stop sharing, return a result
// =====================================================================
//
// Drill format: everything is written except ONE line per station.
// Five stations, starting with the include.
//
// CONCEPT
//   Every exercise so far shared one variable between threads, and then
//   spent its effort defending that variable:
//
//     concurrency_2   shared an int, no protection   -> lost updates
//     concurrency_3   shared an int, with a mutex    -> correct, 80x slower
//     concurrency_4   shared two things, two locks   -> deadlock
//
//   The problem was never the counter. It was the SHARING. Take that
//   away and every one of those bugs becomes unwritable.
//
//   std::async runs a function on another thread and hands you a
//   std::future<T>: a receipt for a value that does not exist yet.
//
//       std::future<int> f = std::async(std::launch::async, work, 1000);
//       int result = f.get();     // blocks until ready, then yields it
//
//   Each thread now computes its OWN total and returns it. Nothing is
//   shared, so there is nothing to protect: no std::ref, no mutex, no
//   lock ordering, no lost updates. The only synchronisation left is
//   get(), and it replaces join().
//
// WHAT get() DOES
//   - blocks the calling thread until the task has finished
//   - returns the value the task returned
//   - CAN ONLY BE CALLED ONCE. The value is MOVED out of the future;
//     a second get() throws. A future is move-only, like unique_ptr.
//   - if the task threw an exception, get() RETHROWS it here, on your
//     thread. This is a large deal: an exception that escapes a plain
//     std::thread calls std::terminate and kills the process. A future
//     carries it across the thread boundary and hands it to you.
//
// TOOLBOX
//   #include <future>
//   auto f = std::async(std::launch::async, func, args...);
//   T value = f.get();                  wait, then take the result
//
// THE LAUNCH POLICY, AND WHY IT IS NOT OPTIONAL
//   std::async(func, args...) without a policy lets the library CHOOSE
//   between running it on a new thread and running it lazily on your
//   thread inside get(). "Lazily" means no concurrency at all. See
//   EXPERIMENT 1. Always pass std::launch::async when you mean it.
//
// EXPERIMENT 1: delete `std::launch::async,` from both of your calls
//               and compare the PART A timing. On libstdc++ it will
//               probably still run async -- but it is allowed not to,
//               and code that relies on the default is broken by
//               definition. Note what the timing does either way.
// EXPERIMENT 2: call .get() a second time on the same future. Read the
//               exception you get.
// EXPERIMENT 3: PART C throws inside the task. Comment out the
//               try/catch around your station 5 and watch what happens
//               to the whole program.
//
// QUESTION: PART A has no mutex and no atomic, yet the total is exactly
//           200000 every single run. Two threads still incremented a
//           counter 100000 times each. Why can this one not lose counts?
//
// Build: cmake --build build --target concurrency_5
//        ./build/concurrency_5
// =====================================================================

// ---- STATION 1 -------------------------------------------------------
// Requirement: the header that declares std::async and std::future.
// (Rule of thumb: the header is named after the FEATURE, not the type.
// std::thread lives in <thread>, std::mutex and std::lock_guard in
// <mutex>, and futures in the one you need here. cppreference lists it
// at the top of every page, under "Defined in header".)
// TODO (1 line)
#include <future>

// For the parts written for you: timing (chrono), printing (iostream),
// PART B's shared-counter version (mutex, thread), and the exception
// type PART C throws (stdexcept).
#include <chrono>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <thread>

constexpr int kLoops = 100000;

// No reference parameter. No mutex. It owns its counter and returns it.
int countFixes(int n)
{
    int count = 0;
    for (int i = 0; i < n; ++i)
    {
        ++count;
    }
    return count;
}

// PART B, written for you: the concurrency_3 approach, for timing.
void countShared(int& count, std::mutex& m, int n)
{
    for (int i = 0; i < n; ++i)
    {
        std::lock_guard<std::mutex> lock(m);
        ++count;
    }
}

// PART C, written for you: a task that fails.
int readSensor(bool unplugged)
{
    if (unplugged)
    {
        throw std::runtime_error("sensor unplugged");
    }
    return 42;
}

int main()
{
    std::cout << "PART A: two tasks, each returning its own total\n";

    const auto t0 = std::chrono::steady_clock::now();

    // ---- STATION 2 ---------------------------------------------------
    // Requirement: start countFixes(kLoops) on another thread, now, and
    // keep the receipt in `fa`.
    // TODO (1 line)
    auto fa = std::async(std::launch::async, countFixes, kLoops);


    // ---- STATION 3 ---------------------------------------------------
    // Requirement: the same again, as `fb`.
    // TODO (1 line)
    auto fb = std::async(std::launch::async, countFixes, kLoops);


    // ---- STATION 4 ---------------------------------------------------
    // Requirement: wait for both results and add them into `total`.
    // TODO (1 line)
    auto total = fa.get() + fb.get();

    const auto t1 = std::chrono::steady_clock::now();
    const auto async_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

    std::cout << "  total: " << total << "\n";          // expect: exactly 200000
    std::cout << "  time:  " << async_us << " us\n";

    // ---- PART B: nothing to write. The shared-counter version. --------
    int shared = 0;
    std::mutex m;
    const auto t2 = std::chrono::steady_clock::now();
    {
        std::thread a(countShared, std::ref(shared), std::ref(m), kLoops);
        std::thread b(countShared, std::ref(shared), std::ref(m), kLoops);
        a.join();
        b.join();
    }
    const auto t3 = std::chrono::steady_clock::now();
    const auto mutex_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();

    std::cout << "\nPART B: the same work, shared counter + mutex\n";
    std::cout << "  total: " << shared << "\n";
    std::cout << "  time:  " << mutex_us << " us\n";

    if (mutex_us > 0)
    {
        std::cout << "\nnot sharing was " << (mutex_us / (async_us ? async_us : 1))
                  << "x faster\n";
    }

    // ---- PART C: an exception crossing the thread boundary ------------
    std::cout << "\nPART C: the task throws\n";
    auto fc = std::async(std::launch::async, readSensor, true);

    try
    {
        // ---- STATION 5 -----------------------------------------------
        // Requirement: take the result out of fc. It will not arrive --
        // the task threw -- so this line is where the exception
        // reappears, on THIS thread.
        // TODO (1 line)
        auto value = fc.get();

        std::cout << "  got " << value << "\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "  caught on main thread: " << e.what() << "\n";
    }

    std::cout << "\nend of main\n";
    return 0;
}

// ANSWER:
