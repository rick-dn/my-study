// =====================================================================
// TASK P3: "Maybe there is one": nullptr checks and ->
// =====================================================================
//
// CONCEPT: a drone may or may not have a rangefinder fitted. A pointer
// can say "none" with nullptr; a reference can't (it must always refer
// to a real object). So code that takes an optional device takes a
// pointer and CHECKS it before use.
//
// To reach a struct member through a pointer, use ->
//   rf->distance_m   is shorthand for   (*rf).distance_m
//
// YOUR JOB (3-4 lines):
//   1. In printHeight(): if rf is nullptr, print "no rangefinder fitted";
//      otherwise print its distance_m using ->.
//   2. In main(), call printHeight() with the address of lidar.
//   3. In main(), call printHeight() with nullptr.
//
// EXPERIMENT: remove the null check and run again. What happens on the
//             nullptr call?
//
// QUESTION: why couldn't printHeight() take a `const Rangefinder&`
//           and still handle the "no rangefinder" case?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_3.cpp -o pointers_3
// =====================================================================

#include <iostream>

struct Rangefinder
{
    double distance_m;
};

// `const Rangefinder*` = pointer to a Rangefinder we promise not to change
void printHeight(const Rangefinder* rf)
{
    // TODO (2 lines): null check, then print rf->distance_m
    if (rf != nullptr) {
        std::cout << rf->distance_m << std::endl;
    }
    else {
        std::cout << "No sensor fitted" << std::endl;
    }
}

int main()
{
    Rangefinder lidar{3.42};

    // TODO (1 line): call printHeight with the address of lidar
    printHeight(&lidar);

    // TODO (1 line): call printHeight with nullptr
    printHeight(nullptr);

    return 0;
}

// ANSWER:
