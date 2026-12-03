// =====================================================================
// TASK P5: const variables and const& parameters
// =====================================================================
//
// CONCEPT: `const` is a promise checked by the compiler: "this won't be
// changed". Break the promise and the code doesn't compile.
//
//   const double x = 1.0;     a value that can never change after init
//
// For function parameters there are three ways to pass a big object:
//   std::vector<double> v          by value:     COPIES the whole vector
//   std::vector<double>& v         by reference: no copy, but the
//                                  function could change your data
//   const std::vector<double>& v   by const ref: no copy AND no changes
// That's why const& is the default for read-only access to big objects.
//
// YOUR JOB (4-5 lines):
//   1. Above countOverLimit(), declare a const double called
//      kMaxAltitude_m with the value 120.0 (a legal height limit).
//   2. Write countOverLimit()'s parameter list: one parameter `alts`,
//      a vector of doubles passed by CONST REFERENCE.
//   3. In the body, count how many altitudes are above kMaxAltitude_m
//      and return the count. A range-based for is fine.
//
// EXPERIMENT: (a) inside countOverLimit(), add alts.push_back(0.0);
//             (b) inside main(), add kMaxAltitude_m = 150.0;
//             Rebuild after each. Read the errors, then remove the lines.
//
// QUESTION: if the parameter were `std::vector<double> alts` (no & and
//           no const), would the program still print the right answer?
//           What would be worse about it?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_5.cpp -o pointers_5
// =====================================================================

#include <iostream>
#include <vector>

// TODO (1 line): const double kMaxAltitude_m = 120.0
const double kMaxAltitude_m = 120.0;

// TODO (1 line): fill in the parameter list
int countOverLimit(const std::vector<double> &v)
{
    int counter = 0;
    // TODO (2-3 lines): count altitudes above kMaxAltitude_m
    for (const double &x: v) {
        if (x > kMaxAltitude_m) {
            counter += 1;
        }
    }

    return counter;
    
}

int main()
{
    std::vector<double> flightLog = {85.0, 110.5, 121.2, 119.9, 130.0, 95.3};

    std::cout << "samples over limit: " << countOverLimit(flightLog)
              << "\n";  // expect 2

    return 0;
}

// ANSWER:
