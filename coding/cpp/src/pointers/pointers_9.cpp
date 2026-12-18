// =====================================================================
// TASK P9: Dangling references and pointers: lifetime
// =====================================================================
//
// CONCEPT: a pointer or reference is only valid while the object it
// refers to is still alive. Once the object is destroyed, the pointer
// or reference "dangles": it still holds the old address, but nothing
// valid lives there any more. Using it is undefined behaviour.
//
// The classic mistake: returning a reference (or pointer) to a LOCAL
// variable. Locals are destroyed when the function returns, so the
// caller receives a reference to something that no longer exists.
//
//   Fix& makeFixBad() { Fix f{...}; return f; }   // f dies here!
//
// Two safe alternatives:
//   - return BY VALUE: the caller gets its own copy (cheap for small
//     structs, and the compiler usually skips the copy entirely)
//   - return a reference to something that OUTLIVES the call, such as
//     an element of a vector the caller owns
//
// YOUR JOB (4-5 lines):
//   1. Write makeFix()'s body: return a Fix{51.26, -1.08, 12} by value.
//   2. Write bestFix()'s body: return a reference to the fix with the
//      most sats. Keep a `const Fix*` called `best` pointing at the best
//      so far (start at &fixes[0]), re-point it in a loop when you find
//      a better one (like pointers_4), and return *best.
//
// EXPERIMENT: uncomment makeFixBad() and its call in main(). Rebuild and
//             read the WARNING. Then run it. Is the printed value right?
//             (Even if it looks right, it's undefined behaviour. Comment
//             it out again.)
//
// QUESTION: why is it fine for bestFix() to return a reference, but not
//           makeFixBad()? And what could make bestFix()'s returned
//           reference dangle later? (Hint: vectors_6.)
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_9.cpp -o pointers_9
// =====================================================================

#include <iostream>
#include <vector>

struct Fix
{
    double lat;
    double lon;
    int sats;
};

// EXPERIMENT ONLY: returns a reference to a local that is about to die.
// Fix& makeFixBad()
// {
//     Fix f{51.26, -1.08, 12};
//     return f;
// }

// Safe: returns a copy.
Fix makeFix()
{
    // TODO (1 line): return a Fix{51.26, -1.08, 12}
    Fix f{51.26, -1.08, 12};
    Fix& c_f = f;
    return c_f;
}

// Safe: returns a reference into the caller's vector, which outlives
// this call. (Assumes fixes is not empty.)
// const Fix& bestFix(const std::vector<Fix>& fixes)
// {
//     int max = 0;
//     const Fix* best;
//     // TODO (3-4 lines): const Fix* best = &fixes[0]; loop; return *best;
//     for (const Fix& f: fixes) {
//         if (f.sats > max) { 
//             best = &f;
//             max = f.sats;
//         } 
//     }

//     return *best;

// }

#include <algorithm>

const Fix& bestFix(const std::vector<Fix>& fixes)
{
    auto it = std::max_element(fixes.begin(), fixes.end(),
        [](const Fix& a, const Fix& b) { return a.sats < b.sats; });
    return *it;
}

int main()
{
    Fix f = makeFix();
    std::cout << "makeFix: " << f.sats << " sats\n";            // expect 12

    std::vector<Fix> fixes = {
        {51.2654, -1.0872, 9},
        {51.2656, -1.0870, 14},
        {51.2659, -1.0867, 11},
    };
    const Fix& best = bestFix(fixes);
    std::cout << "best fix: " << best.sats << " sats\n";         // expect 14

    // EXPERIMENT ONLY:
    // Fix& bad = makeFixBad();
    // std::cout << "bad: " << bad.sats << " sats\n";

    return 0;
}

// ANSWER:
