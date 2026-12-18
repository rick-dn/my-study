// =====================================================================
// TASK P2: Pointer parameter vs reference parameter
// =====================================================================
//
// CONCEPT: both let a function change the caller's variable, but they
// look different:
//   - pointer:   the caller passes an ADDRESS (&x); inside, you must
//                dereference (*p) to reach the value.
//   - reference: the caller passes the variable itself (x); inside, you
//                use the name directly. No & at the call, no * inside.
//
// YOUR JOB (4 lines):
//   1. Body of addOffsetPtr(): add `offset` to the value alt points at.
//   2. Body of addOffsetRef(): add `offset` to alt.
//   3. In main(), call addOffsetPtr() on baroAlt with offset 1.5.
//   4. In main(), call addOffsetRef() on baroAlt with offset 1.5.
//
// EXPERIMENT: in addOffsetPtr(), leave out the * (write alt += offset).
//             Does it compile? What would it actually change?
//
// QUESTION: which of the two functions could be called with nullptr?
//           Which one would you choose by default, and why?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_2.cpp -o pointers_2
// =====================================================================

#include <iostream>

void addOffsetPtr(double* alt, double offset)
{
    // TODO (1 line)
    *alt += offset;
}

void addOffsetRef(double& alt, double offset)
{
    // TODO (1 line)
    alt += offset; 
}

int main()
{
    double baroAlt = 100.0;
    double offset = 1.5;

    // TODO (1 line): call addOffsetPtr on baroAlt with 1.5
    addOffsetPtr(&baroAlt, offset); 

    std::cout << "after pointer version:   " << baroAlt << "\n";  // expect 101.5

    // TODO (1 line): call addOffsetRef on baroAlt with 1.5
    addOffsetRef(baroAlt, offset);
    std::cout << "after reference version: " << baroAlt << "\n";  // expect 103

    return 0;
}

// ANSWER:
