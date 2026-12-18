// =====================================================================
// TASK C2: sharing one variable between threads, and losing counts
// =====================================================================
//
// Drill format: everything is written except ONE line per station.
// Four stations, all of them thread lines.
//
// DO NOT FIX THE BUG IN THIS FILE. The whole point is to see it. The
// fix is concurrency_3.
//
// CONCEPT
//   In concurrency_1 every argument was COPIED into the thread, so
//   bumpCount incremented its own private int and main's variable never
//   changed. That is safe, and useless when you want two threads to
//   work on the SAME data.
//
//   std::ref is how you say "share this one, don't copy it":
//
//       void worker(int& count);               // takes a reference
//       std::thread t(worker, std::ref(total));
//
//   std::ref wraps the variable in a std::reference_wrapper, which the
//   thread copies cheaply and then unwraps back into int& when it calls
//   your function. The reference survives; the int is not duplicated.
//
//   You are now responsible for that variable's lifetime: `total` must
//   outlive both threads. Here it does, because main joins before
//   returning -- which is the other reason join() matters.
//
// THE BUG YOU ARE ABOUT TO SEE
//   ++count looks like one operation. It is three:
//
//       load   count from memory into a register
//       add    1
//       store  the register back to memory
//
//   Nothing stops the other thread running between any two of those
//   steps. Both threads load 41, both add 1, both store 42. Two
//   increments happened; the counter advanced by one. The lost one is
//   gone silently -- no crash, no corruption, no invalid pointer. Just
//   a number that is too small.
//
// TOOLBOX
//   std::ref(x)                       pass x by reference to a thread
//   std::thread t(func, std::ref(x), n);
//   t.join();
//
// EXPERIMENT 1: run it five or six times. The total is different each
//               run, and it is never ABOVE kLoops * 2. Why never above?
// EXPERIMENT 2: set kLoops to 1000 and run it ten times. It will almost
//               certainly print the correct total every single time.
//               The bug has not gone anywhere. Find the smallest kLoops
//               at which you can still see a loss on your machine.
// EXPERIMENT 3: build the same file with optimisation on:
//                 g++ -std=c++17 -O2 -pthread \
//                     src/concurrency/concurrency_2.cpp -o /tmp/c2_opt
//                 /tmp/c2_opt
//               The numbers change character completely. With -O2 the
//               compiler may hold count in a REGISTER for the whole
//               loop and write it back once, so a thread can lose not
//               one increment but nearly all of them. Same source code,
//               same bug, wildly different symptom per build type.
//
// PART B at the bottom is a line that does not compile. Uncomment it
// once, read the error, then comment it out again.
//
// QUESTION: both threads finish, and every single ++count really did
//           execute. So where did the missing increments GO?
//
// Build: cmake --build build --target concurrency_2
//        ./build/concurrency_2
// =====================================================================

#include <iostream>
#include <thread>
#include <functional>

constexpr int kLoops = 1000;

// Takes the counter BY REFERENCE: every caller shares one int.
void countFixes(int& count, int n)
{
    for (int i = 0; i < n; ++i)
    {
        ++count;
    }
}

int main()
{
    int total = 0;

    std::cout << "two threads, " << kLoops << " increments each\n";
    std::cout << "expected total: " << kLoops * 2 << "\n";

    // ---- STATION 1 ---------------------------------------------------
    // Requirement: launch a thread `a` running countFixes, sharing the
    // variable `total` (not a copy of it), doing kLoops increments.
    // TODO (1 line)
    std::thread a(countFixes, std::ref(total), kLoops);


    // ---- STATION 2 ---------------------------------------------------
    // Requirement: launch a second thread `b`, exactly the same.
    // TODO (1 line)
    std::thread b(countFixes, std::ref(total), kLoops);


    // ---- STATION 3 ---------------------------------------------------
    // Requirement: wait for thread a.
    // TODO (1 line)
    a.join();


    // ---- STATION 4 ---------------------------------------------------
    // Requirement: wait for thread b.
    // TODO (1 line)
    b.join();


    std::cout << "actual total:   " << total << "\n";

    if (total == kLoops * 2) { std::cout << "...correct THIS time.\n"; }
    else { std::cout << "...lost " << (kLoops * 2 - total) << " increments.\n"; }

    // ---- PART B: nothing to write -------------------------------------
    // Uncomment the next line, build it, and read the error. This is
    // what forgetting std::ref looks like: the library refuses to bind
    // int& to a copy it would have to make. The message is long and
    // ends in a static_assert about arguments being invocable after
    // conversion to rvalues -- worth recognising once.
    //
    // std::thread c(countFixes, total, kLoops);

    return 0;
}

// ANSWER:
