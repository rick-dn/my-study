// =====================================================================
// TASK C4: deadlock, and std::scoped_lock
// =====================================================================
//
// Drill format: PART A is written for you -- it is the broken version
// and you only run it. Your four stations are in PART B.
//
// RUN PART A DELIBERATELY:
//     ./build/concurrency_4 deadlock
// It will PRINT TWO LINES AND THEN HANG FOREVER. Kill it with Ctrl-C.
// Running with no argument skips it and runs your PART B.
//
// CONCEPT
//   One mutex cannot deadlock. Two can.
//
//   Here there are two shared things, each with its own lock: a store of
//   altitudes (m_fix) and a log (m_log). Some work needs BOTH. If one
//   thread takes them in the order fix -> log, and another takes them
//   log -> fix, this happens:
//
//       thread A: holds m_fix, waiting for m_log
//       thread B: holds m_log, waiting for m_fix
//
//   Neither will ever let go, because neither can reach its own
//   unlock. Both sleep in the kernel. The process sits at 0% CPU.
//
//   A DEADLOCK IS NOT A CRASH. No signal, no core dump, no message,
//   no exit code. The program simply stops existing as far as output
//   is concerned, and it will stay that way for as long as you let it.
//   That is a new failure mode: everything you have debugged so far
//   announced itself.
//
//   Four conditions must hold at once for a deadlock. The only one you
//   can realistically design away is CIRCULAR WAIT -- the cycle in
//   "who is waiting for whom". Break the cycle and deadlock becomes
//   impossible, not merely unlikely.
//
//   Two ways to break it:
//     1. LOCK ORDERING. Agree that every thread in the whole program
//        takes m_fix before m_log, always. No cycle can form. This is
//        a convention held up by discipline: nothing checks it.
//     2. std::scoped_lock, which takes several mutexes AT ONCE. It
//        never holds one while blocking on another -- it acquires what
//        it can, backs off and releases if it cannot get the rest, then
//        retries. No hold-and-wait, so no cycle.
//
// TOOLBOX
//   std::scoped_lock lock(m1, m2);     lock both, unlock both at scope end
//   std::lock_guard  lock(m);          the one-mutex special case
//
//   Since C++17 scoped_lock is the default choice; lock_guard is what
//   you use when there is exactly one mutex.
//
// THE SHARP BIT
//   In PART B you will write scoped_lock(m_fix, m_log) in one function
//   and scoped_lock(m_log, m_fix) -- the OPPOSITE order -- in the
//   other. That is still safe. Work out why before you run it: what is
//   scoped_lock doing that two lock_guards in those orders would not?
//
// EXPERIMENT 1: in PART A, delete the sleep_for between the two locks
//               and run it repeatedly. It may now complete sometimes.
//               The sleep did not cause the bug; it only widened the
//               window, exactly like kLoops in concurrency_2.
// EXPERIMENT 2: replace your station 2 with two ordered lock_guards
//               (m_fix first, then m_log, matching station 1). Also
//               correct -- that is fix number 1, by convention instead
//               of by algorithm.
//
// QUESTION: PART A hangs with no output and no CPU use. With no crash
//           and no core dump, how would you even find out WHERE it is
//           stuck?
//
// Build: cmake --build build --target concurrency_4
//        ./build/concurrency_4            (your PART B)
//        ./build/concurrency_4 deadlock   (the hang; Ctrl-C to kill)
// =====================================================================

#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// The two shared resources, each with its own lock. File scope keeps the
// thread launches short; in real code these would be members.
std::vector<double> g_alts;
std::vector<std::string> g_log;
std::mutex m_fix;
std::mutex m_log;

// ---------------------------------------------------------------------
// PART A: the deadlock. NOTHING TO WRITE. Note the lock ORDER in each.
// ---------------------------------------------------------------------
void recordFixBroken()
{
    std::lock_guard<std::mutex> first(m_fix);          // fix, then log
    std::cout << "  [record] holds m_fix, wants m_log\n";

    // Without this sleep the two threads might not overlap. It does not
    // cause the deadlock -- it makes it reliable. See EXPERIMENT 1.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    std::lock_guard<std::mutex> second(m_log);
    g_alts.push_back(120.5);
    g_log.push_back("fix recorded");
    std::cout << "  [record] done\n";
}

void summariseBroken()
{
    std::lock_guard<std::mutex> first(m_log);          // log, then fix
    std::cout << "  [summary] holds m_log, wants m_fix\n";

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    std::lock_guard<std::mutex> second(m_fix);
    std::cout << "  [summary] " << g_alts.size() << " fixes, "
              << g_log.size() << " log lines\n";
}

// ---------------------------------------------------------------------
// PART B: your four stations. Same two functions, made safe.
// ---------------------------------------------------------------------
void recordFixSafe()
{
    for (int i = 0; i < 1000; ++i)
    {
        // ---- STATION 1 -----------------------------------------------
        // Requirement: hold BOTH m_fix and m_log for this iteration,
        // taking them in that order, and release both at the end of it.
        // TODO (1 line)
        std::scoped_lock lock(m_fix, m_log);

        g_alts.push_back(120.5);
        g_log.push_back("fix recorded");
    }
}

void summariseSafe()
{
    for (int i = 0; i < 1000; ++i)
    {
        // ---- STATION 2 -----------------------------------------------
        // Requirement: the same, but name the two mutexes in the
        // OPPOSITE order: m_log first. This is deliberate -- it is the
        // order that deadlocked in PART A.
        // TODO (1 line)
        std::scoped_lock lock(m_log, m_fix);

        const std::size_t fixes = g_alts.size();
        const std::size_t lines = g_log.size();
        (void)fixes;
        (void)lines;
    }
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::string(argv[1]) == "deadlock")
    {
        std::cout << "PART A: opposite lock orders. This will HANG.\n";
        std::cout << "Kill it with Ctrl-C.\n\n";

        std::thread a(recordFixBroken);
        std::thread b(summariseBroken);
        a.join();                       // never returns
        b.join();

        std::cout << "if you ever see this line, the deadlock lost\n";
        return 0;
    }

    std::cout << "PART B: both locks taken at once, 1000 rounds each\n";

    // ---- STATION 3 ---------------------------------------------------
    // Requirement: launch a thread `a` running recordFixSafe.
    // TODO (1 line)
    std::thread a(recordFixSafe);


    // ---- STATION 4 ---------------------------------------------------
    // Requirement: launch a thread `b` running summariseSafe.
    // TODO (1 line)
    std::thread b(summariseSafe);

    a.join();
    b.join();

    std::cout << "  completed. fixes: " << g_alts.size()
              << ", log lines: " << g_log.size() << "\n";   // expect: 1000, 1000
    std::cout << "\nno deadlock, in either order\n";

    return 0;
}

// ANSWER:
