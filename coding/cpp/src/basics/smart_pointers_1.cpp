// =====================================================================
// TASK S1: shared_ptr basics: shared ownership and the use count
// =====================================================================
//
// THE PROBLEM: with raw `new`, someone must call `delete` exactly once.
// Forget it -> memory leak. Do it twice, or use the object after
// delete -> crash. When several parts of the code use the same object
// (navigation AND the logger both use the GPS), who deletes it?
//
// THE ANSWER: std::shared_ptr. It's a pointer that keeps a COUNT of
// how many shared_ptrs own the object ("use count"):
//   - copy a shared_ptr          -> count goes up   (one more owner)
//   - a shared_ptr is destroyed  -> count goes down (one less owner)
//   - count reaches 0            -> the object is deleted automatically
// "Last one out turns off the lights." You never write delete.
//
// Create one with std::make_shared<Type>(constructor args), and use it
// like a normal pointer: ptr->member, *ptr.
//
// YOUR JOB (5 lines), in main():
//   1. Create a shared_ptr<Gps> called `nav` with std::make_shared.
//   2. Print nav->sats and nav.use_count().
//   3. Inside the { } block: make a second shared_ptr<Gps> called
//      `logger` as a COPY of nav.
//   4. Inside the block: print logger.use_count().
//   5. After the block: print nav.use_count() again.
//
// Watch WHEN "Gps created" and "Gps destroyed" appear in the output.
//
// EXPERIMENT: add nav.reset(); just before "end of main". Where does
//             "Gps destroyed" move to now, and why?
//
// QUESTION: without the experiment, why is "Gps destroyed" printed
//           AFTER "end of main" and not when logger goes away?
//
// Build: g++ -std=c++17 -Wall -Wextra smart_pointers_1.cpp -o smart_pointers_1
// =====================================================================

#include <iostream>
#include <memory>   // std::shared_ptr, std::make_shared

struct Gps
{
    Gps()  { std::cout << "  Gps created\n"; }     // constructor
    ~Gps() { std::cout << "  Gps destroyed\n"; }   // destructor: runs on delete
    int sats = 12;
};

int main()
{
    std::cout << "start of main\n";

    // TODO 1 (1 line): create nav with std::make_shared<Gps>()
    std::shared_ptr<Gps> nav = std::make_shared<Gps>();

    // // TODO 2 (1 line): print nav->sats and nav.use_count()   (expect 12, 1)
    std::cout << nav->sats  << " " << nav.use_count() << std::endl;

    {
        // TODO 3 (1 line): shared_ptr<Gps> logger, a copy of nav
        std::shared_ptr<Gps> logger = nav;

        // TODO 4 (1 line): print logger.use_count()           (expect 2)
        std::cout << nav.use_count() << std::endl;

        std::cout << "logger going out of scope\n";

    }

    // TODO 5 (1 line): print nav.use_count()                  (expect 1)
    std::cout << nav.use_count() << std::endl;

    std::cout << "end of main\n";
    return 0;
}

// ANSWER:
