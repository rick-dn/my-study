// =====================================================================
// TASK 7: std::array (fixed-size container)
// =====================================================================
//
// CONCEPT: std::array<T, N> holds exactly N elements, fixed at compile
// time. It lives on the stack (no heap allocation, no reallocation), so
// it's common in embedded and flight code for things like a 3-axis IMU
// sample. The size N is PART OF THE TYPE: array<double, 3> and
// array<double, 4> are different types.
//
// YOUR JOB (2 lines), in main():
//   1. Declare a std::array<double, 3> called `accel` holding
//      0.02, -0.01, 9.81
//   2. Call printAxes() with it.
//
// EXPERIMENT: change the 3 in your declaration to 4. What error do you
//             get when calling printAxes(), and why?
//
// QUESTION: name one situation in a drone codebase where you'd pick
//           std::array over std::vector, and one where you wouldn't.
//
// Build: g++ -std=c++17 -Wall -Wextra task7_array.cpp -o task7
// =====================================================================

#include <iostream>
#include <array>

// Takes exactly a 3-element array, by const reference.
void printAxes(const std::array<double, 3>& a)
{
    const char* names[] = {"x", "y", "z"};
    for (std::size_t i = 0; i < a.size(); ++i)  // size() works like vector
    {
        std::cout << names[i] << ": " << a[i] << " m/s^2\n";
    }
}

int main()
{
    // TODO (1 line): declare std::array<double, 3> accel with the values
    std::array<double, 3> accel = {0.02, -0.01, 9.81};

    // TODO (1 line): call printAxes with accel
    printAxes(accel);

    return 0;
}

// ANSWER: