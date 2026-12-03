// =====================================================================
// TASK 4: Non-const reference parameters (modifying the caller's data)
// =====================================================================
//
// CONCEPT: a function parameter declared as `T&` (no const) is an alias
// for the caller's variable. Changes inside the function are visible to
// the caller. A plain `T` parameter is a copy, so changes are lost.
//
// YOUR JOB (2-3 lines):
//   1. Write the parameter list of markDegraded() so it takes a GpsFix
//      by NON-const reference.
//   2. In the body, set `degraded` to true if sats < 6.
//
// EXPERIMENT: afterwards, remove the `&` and rerun. What changes?
//
// QUESTION: could you call markDegraded(GpsFix{51.0, -1.0, 3}) with a
//           temporary? Try it and explain the compiler error.
//
// Build: g++ -std=c++17 -Wall -Wextra task4_references.cpp -o task4
// =====================================================================

#include <iostream>

struct GpsFix
{
    double lat;
    double lon;
    int sats;
    bool degraded = false;  // default member initialiser
};

// TODO: fill in the parameter list (1 line)
void markDegraded(GpsFix &fix)
{
    // TODO (1-2 lines): set degraded when sats < 6
    if (fix.sats < 6) {
        fix.degraded = true;
    }
}

int main()
{
    GpsFix fix{51.2654, -1.0872, 4};  // only 4 satellites

    markDegraded(fix);

    // std::boolalpha prints true/false instead of 1/0
    std::cout << std::boolalpha << "Degraded: " << fix.degraded << "\n";

    return 0;
}

// ANSWER: