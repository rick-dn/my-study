// =====================================================================
// TASK P4: Re-pointing: switching to the backup GPS
// =====================================================================
//
// CONCEPT: a pointer can be changed to point at a DIFFERENT object later.
// That's how flight code switches between sensors at runtime: one
// pointer called `active`, aimed at whichever GPS is currently trusted.
//
// A reference can't do this. Once bound, it refers to the same object
// for its whole life. Assigning to a reference doesn't re-bind it; it
// assigns to the object it already refers to.
//
// YOUR JOB (3 lines), in main():
//   1. If the active GPS has fewer than 6 sats, re-point `active` to
//      `backup`. Use -> to read the sats count.
//   2. Print the address in `active` and the address of `backup`, to
//      prove `active` now points at backup.
//
// EXPERIMENT: below your code, try the same with a reference:
//       Gps& activeRef = primary;
//       activeRef = backup;
//       std::cout << primary.name << "\n";
//   What does primary.name print now? Did activeRef "switch"?
//
// QUESTION: in the experiment, what did `activeRef = backup;` actually
//           do? Why is that dangerous in sensor code?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_4.cpp -o pointers_4
// =====================================================================

#include <iostream>

struct Gps
{
    const char* name;
    int sats;
};

int main()
{
    Gps primary{"u-blox", 4};     // poor fix: only 4 satellites
    Gps backup{"DroneCAN", 14};   // good fix

    Gps* active = &primary;
    std::cout << "using " << active->name << "\n";

    // TODO (2 lines): if active has < 6 sats, re-point active to backup
    if (active->sats < 6) {
        active = &backup;
    }

    std::cout << "using " << active->name
              << " (" << active->sats << " sats)\n";

    // TODO (1 line): print the address in active and the address of backup
    std::cout << active << " " << &backup << std::endl;

    return 0;
}

// ANSWER:
