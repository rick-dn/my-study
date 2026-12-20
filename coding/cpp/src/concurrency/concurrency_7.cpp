// =====================================================================
// TASK C7: condition_variable: waiting for work to exist
// =====================================================================
//
// Drill format: everything is written except ONE line per station.
// Five stations, all five on the cv handshake. No loops to follow:
// the producer runs top to bottom, the consumer runs top to bottom.
//
// CONCEPT
//   Every exercise so far had its work ready and waiting. A consumer
//   usually does not -- the data it wants does not exist yet. The two
//   obvious ways to wait are both bad:
//
//       while (!ready) {}                  burns a whole core
//       while (!ready) sleep_for(10ms);    wastes 10ms, wakes blindly
//
//   A condition_variable lets the thread sleep for free until someone
//   says the state changed:
//
//       std::unique_lock<std::mutex> lock(m);
//       cv.wait(lock, []{ return ready; });     // sleeps until true
//
//   wait() does three things ATOMICALLY: releases the mutex, sleeps,
//   and re-acquires the mutex before returning. That is why it needs
//   the lock handed to it. If "release" and "sleep" were two separate
//   steps, the producer could set the flag and notify in the gap
//   between them -- and the consumer would fall asleep having already
//   missed the news.
//
//   It is also why this needs unique_lock and not lock_guard:
//   lock_guard locks once and unlocks once, with no way to let go in
//   the middle. unique_lock can unlock and relock, which is exactly
//   what wait() does to it.
//
// THE IDEA THAT MAKES THE REST MAKE SENSE
//   A condition_variable CARRIES NO INFORMATION. No value, no stored
//   notifications, no memory. notify_one() with nobody currently
//   waiting does nothing at all -- it is discarded.
//
//   So the cv is never the signal. g_ready is the signal; the cv is
//   only a nudge meaning "go and look again". That is why wait() takes
//   a PREDICATE: on waking it re-checks the flag and goes back to sleep
//   if it is still false. Two things that protects you from:
//
//     SPURIOUS WAKEUP   the standard permits wait() to return for no
//                       reason at all. Allowed, not a bug.
//     LOST WAKEUP       the producer notified before you started
//                       waiting, so there was nothing to wake.
//
// TOOLBOX
//   #include <condition_variable>
//   std::condition_variable cv;
//   std::unique_lock<std::mutex> lock(m);
//   cv.wait(lock, []{ return <the flag is set>; });
//   cv.notify_one();    wake one waiter
//   cv.notify_all();    wake all waiters
//
// EXPERIMENT 1: delete the sleep_for in produce() so the producer
//               finishes BEFORE the consumer starts waiting. It still
//               works -- the predicate sees the flag already set and
//               never sleeps. Now ALSO replace station 4 with the
//               bare cv.wait(lock); and run it again: it hangs forever.
//               That is a lost wakeup, and the predicate is what was
//               preventing it.
//
// QUESTION: wait() gives the mutex back while it sleeps. What would
//           break if it held on to it instead?
//
// Build: cmake --build build --target concurrency_7
//        ./build/concurrency_7
// =====================================================================

// ---- STATION 1 -------------------------------------------------------
// Requirement: the header that declares std::condition_variable.
// TODO (1 line)
#include <condition_variable>

#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>

// The shared state. g_ready is the real signal; g_alt is the payload it
// is vouching for.
double g_alt = 0.0;
bool g_ready = false;
std::mutex g_m;

// ---- STATION 2 -------------------------------------------------------
// Requirement: the condition variable the two threads will use. Name it
// g_cv.
// TODO (1 line)
std::condition_variable cv;


void produce()
{
    std::this_thread::sleep_for(std::chrono::seconds(1));

    {
        std::lock_guard<std::mutex> lock(g_m);
        g_alt = 120.5;
        g_ready = true;
        std::cout << "  [producer] altitude ready\n";
    }

    // ---- STATION 3 ---------------------------------------------------
    // Requirement: wake the waiting thread.
    // TODO (1 line)
    cv.notify_one();


}

void consume()
{
    std::cout << "  [consumer] waiting (not spinning: 0% CPU)\n";

    // ---- STATION 4 -------------------------------------------------
    // Requirement: take the mutex, in the form wait() can release and
    // retake. Name it lock.
    // TODO (1 line)
    std::unique_lock<std::mutex> lock(g_m);

    // ---- STATION 5 -------------------------------------------------
    // Requirement: sleep until g_ready is true. Pass the predicate.
    // TODO (1 line)
    cv.wait(lock, []{return g_ready;});


    std::cout << "  [consumer] got altitude " << g_alt << "\n";
}

int main()
{
    std::thread p(produce);
    std::thread c(consume);

    p.join();
    c.join();

    std::cout << "end of main\n";   // expect: consumer got altitude 120.5

    return 0;
}

// ANSWER:
