// =====================================================================
// TASK 6: Reference invalidation after push_back
// =====================================================================
//
// CONCEPT: a vector stores its elements in one contiguous block. When
// push_back needs more room than capacity() allows, it allocates a NEW
// block, moves everything across and frees the old one. Any reference,
// pointer or iterator into the old block now "dangles": it points to
// freed memory. Reading through it is undefined behaviour.
//
// YOUR JOB (2 lines), in main():
//   1. Before the push_backs: take a reference to the first element
//      (a double& called `first` bound to altitudes[0]).
//   2. After the push_backs: print the address of `first` and the
//      address of altitudes[0] (use the & operator on each).
//
// Run it. Do the two addresses match?
//
// QUESTION: how would calling altitudes.reserve(100) at the start
//           change the result? Try it.
//
// Build: g++ -std=c++17 -Wall -Wextra task6_invalidation.cpp -o task6
// =====================================================================

#include <iostream>
#include <vector>

int main()
{
    std::vector<double> altitudes = {100.2};  // size 1, capacity 1
    altitudes.reserve(100);

    // TODO (1 line): reference `first` to altitudes[0]
    double& first = altitudes[0];

     std::cout << &first << " " << &altitudes[0] << std::endl;

    // Push enough values to force at least one reallocation.
    for (int i = 0; i < 10; ++i)
    {
        altitudes.push_back(100.0 + i);
    }
    std::cout << "capacity now: " << altitudes.capacity() << "\n";

    // TODO (1 line): print &first and &altitudes[0]
    std::cout << &first << " " << &altitudes[0] << std::endl;

    // Don't READ `first` here: after reallocation that's undefined
    // behaviour. Printing its address alone is enough to see the problem.

    return 0;
}

// ANSWER: