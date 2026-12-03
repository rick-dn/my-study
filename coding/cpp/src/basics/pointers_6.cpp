// =====================================================================
// TASK P6: Pointer to const vs const pointer
// =====================================================================
//
// CONCEPT: a pointer involves TWO things, and const can lock either:
//   - the VALUE it points at   (can you change *p ?)
//   - the POINTER itself       (can you make p point somewhere else?)
//
// Where you put const decides which one is locked.
// TIP: read the declaration from RIGHT to LEFT, starting at the name:
//   const int* p        "p is a pointer to an int that is const"
//   int* const p        "p is a const pointer to an int"
//   const int* const p  "p is a const pointer to an int that is const"
// (`int const* p` means the same as `const int* p`.)
//
// YOUR JOB (3 lines), in main():
//   1. Declare p1: a pointer to const int, pointing at altA.
//   2. Declare p2: a const pointer to int, pointing at altA.
//   3. Declare p3: a const pointer to const int, pointing at altA.
//
// EXPERIMENT: uncomment the TRY lines ONE AT A TIME and rebuild. For
//             each line, note whether it compiles (OK) or not (ERROR).
//             Fill in the table at the bottom.
//
// QUESTION: a function sendPacket() takes a buffer to transmit and must
//           not change its bytes. Which of the three forms should its
//           parameter use, and why?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_6.cpp -o pointers_6
// =====================================================================

#include <iostream>

int main()
{
    int altA = 100;
    int altB = 200;

    // TODO (1 line): p1 = pointer to const int, pointing at altA
    const int * p1 = & altA;

    // TODO (1 line): p2 = const pointer to int, pointing at altA
    int  *  const p2 = & altA;

    // TODO (1 line): p3 = const pointer to const int, pointing at altA
    const int * const p3 = & altA;

    // TRY: uncomment one at a time, rebuild, note OK or ERROR
    // *p1 = 1;        // change the value through p1
    // p1 = &altB;     // re-point p1
    // *p2 = 2;        // change the value through p2
    // p2 = &altB;     // re-point p2
    // *p3 = 3;        // change the value through p3
    // p3 = &altB;     // re-point p3

    std::cout << *p1 << " " << *p2 << " " << *p3 << "\n";
    (void)altB;  // stops an "unused variable" warning while TRY lines are off

    return 0;
}

// ANSWER:
//
//                     change *p ?    re-point p ?
//   const int* p1        ____           ____
//   int* const p2        ____           ____
//   const int* const p3  ____           ____
//
// QUESTION:
