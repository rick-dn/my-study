// =====================================================================
// TASK C1: threads: launch, join, and what happens to the ARGUMENTS
// =====================================================================
//
// You have already written launch-and-join once, in
// src/mavlink/day15_thread.cpp. Two differences here:
//   - those threads looped forever, so join() never actually returned.
//     Here the threads finish, and you can see main resume afterwards.
//   - you pass ARGUMENTS to a thread, which has rules of its own.
//
// Drill format: everything is written except ONE line per station.
// Five stations, all of them thread lines. Expected output is in the
// comments; it is the check.
//
// CONCEPT
//   A std::thread starts running the moment it is CONSTRUCTED. There is
//   no separate start() call -- the constructor IS the launch:
//
//       std::thread t(readGps);        // readGps is running NOW
//
//   From that point two call stacks exist and neither waits for the
//   other. join() is how the calling thread waits:
//
//       t.join();                      // blocks until readGps returns
//
//   THE RULE THAT BITES: every thread must be joined or detached before
//   its std::thread object is destroyed. If it isn't, the destructor
//   calls std::terminate() and the process dies -- no exception, no
//   stack unwinding, no message you would recognise. There is no
//   "default behaviour" here on purpose: the library refuses to guess
//   whether you meant to wait or to abandon.
//
// TOOLBOX
//   #include <thread>
//   std::thread t(func);              launch; func() runs on a new thread
//   std::thread t(func, a, b);        launch with arguments
//   t.join();                         wait here until it finishes
//   t.detach();                       let it run unattended (rare)
//   t.joinable();                     true until joined or detached
//   std::this_thread::get_id()        which thread am I?
//   std::this_thread::sleep_for(std::chrono::milliseconds(100));
//
// ARGUMENTS
//   std::thread COPIES every argument into storage the new thread owns,
//   then calls your function with those copies. It has to: the thread
//   may outlive the stack frame that launched it, so anything living on
//   the caller's stack could be gone by the time the thread reads it.
//   PART B shows this happening -- and it is why passing a reference
//   needs std::ref, which is the next exercise.
//
// EXPERIMENT 1: delete your join() on line ~86 and run it. The program
//               aborts. That is std::terminate, not a crash in readGps.
// EXPERIMENT 2: move that same join() to AFTER the logger launch, so
//               both threads run at once. Run it several times and watch
//               the lines interleave differently -- sometimes mid-line.
//
// QUESTION: in PART A, with each thread joined before the next is
//           launched, is the output order guaranteed? And in
//           EXPERIMENT 2, what exactly is it that varies between runs?
//
// Build: cmake --build build --target concurrency_1
//        ./build/concurrency_1
// =====================================================================

#include <chrono>
#include <iostream>
// STATION 1: the header that declares std::thread.
// TODO (1 line)
#include <thread>


void readGps()
{
    for (int i = 0; i < 3; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(80));
        std::cout << "  [gps]    fix " << i << ", 9 sats\n";
    }
}

void logSample(int id, double value)
{
    std::cout << "  [logger] sample " << id << " = " << value << "\n";
}

// PART B uses this one. Note it takes its argument BY VALUE.
void bumpCount(int count)
{
    ++count;
    std::cout << "  [bumper] my copy is now " << count << "\n";
}

int main()
{
    std::cout << "main starts, thread id " << std::this_thread::get_id() << "\n";

    std::cout << "\nPART A: launch, then wait\n";

    // ---- STATION 2 ---------------------------------------------------
    // Requirement: launch a thread called `gps` that runs readGps.
    // TODO (1 line)
    std::thread gps(readGps);


    std::cout << "  main: gps thread launched, now waiting\n";

    // ---- STATION 3 ---------------------------------------------------
    // Requirement: wait here until the gps thread has finished.
    // TODO (1 line)
    // gps.join();


    std::cout << "  main: gps thread has finished\n";

    // ---- STATION 4 ---------------------------------------------------
    // Requirement: launch a thread called `logger` that runs logSample
    // with the id 7 and the value 9.81.
    // TODO (1 line)
    std::thread logger(logSample, 7, 9.81);


    // ---- STATION 5 ---------------------------------------------------
    // Requirement: wait for the logger thread.
    // TODO (1 line)
    gps.join();
    logger.join();


    // ---- PART B: nothing to do here ----------------------------------
    // The argument is copied into the thread. Watch what that means for
    // the variable you passed.
    std::cout << "\nPART B: the thread gets a COPY of the argument\n";

    int samples = 0;
    std::cout << "  main: samples before = " << samples << "\n";   // expect: 0

    std::thread bumper(bumpCount, samples);
    bumper.join();                                                 // expect: my copy is now 1

    std::cout << "  main: samples after  = " << samples << "\n";   // expect: 0, NOT 1

    std::cout << "\nend of main\n";
    return 0;
}

// Expected output of PART A (in this order, every run):
//   main: gps thread launched, now waiting
//   [gps]    fix 0, 9 sats
//   [gps]    fix 1, 9 sats
//   [gps]    fix 2, 9 sats
//   main: gps thread has finished
//   [logger] sample 7 = 9.81
//
// ANSWER:
