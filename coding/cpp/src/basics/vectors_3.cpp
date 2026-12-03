// =====================================================================
// TASK 3: Looping over a vector of structs by const reference
// =====================================================================
//
// CONCEPT: when you loop over a vector of structs, `for (auto x : v)`
// copies every element. `for (const auto& x : v)` reads them in place,
// with no copy and no way to modify them by accident.
//
// YOUR JOB (2-3 lines): fill in the loop in printFixes() so it prints
// each fix's lat, lon and satellite count, using a const reference.
//
// QUESTION: what compiler error do you get if you try `f.sats = 0;`
//           inside your loop? Why?
//
// Build: g++ -std=c++17 -Wall -Wextra task3_vectors.cpp -o task3
// =====================================================================

#include <iostream>
#include <vector>

// A simple GPS fix. A struct is a class whose members are public by default.
struct GpsFix
{
    double lat;
    double lon;
    int sats;
};

void printFixes(const std::vector<GpsFix>& fixes)
{
    // TODO (2-3 lines): range-based for loop over `fixes` by const
    // reference; print lat, lon and sats for each fix.
    for (const auto& x : fixes){
        std::cout << x.lat << x.lon << x.sats << std::endl;
    }

}

int main()
{
    // Brace-initialise three fixes: each {} fills lat, lon, sats in order.
    std::vector<GpsFix> fixes = {
        {51.2654, -1.0872, 12},
        {51.2656, -1.0870, 11},
        {51.2659, -1.0867, 9},
    };

    printFixes(fixes);  // pass the vector by const reference (no copy)

    return 0;
}

// ANSWER: