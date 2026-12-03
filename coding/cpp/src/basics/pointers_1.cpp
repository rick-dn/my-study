// =====================================================================
// TASK P1: Pointer basics: &, * and nullptr
// =====================================================================
//
// CONCEPT: a pointer is a variable that holds an ADDRESS. Two operators:
//   &x   "address of x"       -> gives you a pointer
//   *p   "the thing p points at" (dereference) -> gives you the value
// nullptr is a special pointer value meaning "points at nothing".
//
// Careful: in a DECLARATION, `int* p` means "p is a pointer to int".
// In an EXPRESSION, `*p` means "dereference p". Same symbol, two jobs.
//
// YOUR JOB (4-5 lines), in main():
//   1. Declare an int* called `p` that points at `sats`.
//   2. Print p, &sats and *p on one line. Which two are the same?
//   3. Change sats to 12 THROUGH p (you may not write `sats = ...`).
//   4. Declare an int* called `none` set to nullptr, and print
//      "none points at nothing" only if it is null.
//
// EXPERIMENT: after step 4, add `std::cout << *none;` and run it.
//             What happens? (Then delete that line.)
//
// QUESTION: in `int* p = &sats;` what does the * mean, and what does
//           the & mean?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_1.cpp -o pointers_1
// =====================================================================

#include <iostream>

int main()
{
    int sats = 9;

    // TODO 1: int* p pointing at sats
    int* p = & sats; 

    // TODO 2: print p, &sats and *p
    std::cout << p << " " << &sats << " " << *p << std::endl;

    // TODO 3: set sats to 12 through p
    *p = 12; 

    std::cout << "sats is now: " << sats << "\n";

    // TODO 4: int* none = nullptr; print a message only if it's null
    int * none = nullptr;
    if  (none == nullptr) {

        std::cout << "nullptr" << std::endl;

    }

    return 0;
}

// ANSWER:
