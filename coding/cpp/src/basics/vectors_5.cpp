// =====================================================================
// TASK 5: emplace_back vs push_back
// =====================================================================
//
// CONCEPT: push_back takes an already-built object and copies (or moves)
// it into the vector. emplace_back takes the CONSTRUCTOR ARGUMENTS and
// builds the object directly inside the vector, so no temporary is made.
//
// YOUR JOB (2 lines), in main():
//   1. Add a fix with push_back, building it as GpsFix(51.26, -1.08, 12)
//   2. Add a fix with emplace_back, passing just 51.27, -1.09, 11
//
// Then run it and compare the printed messages for each line.
//
// QUESTION: why does push_back print an extra "copied"/"moved" line
//           while emplace_back doesn't?
//
// Build: g++ -std=c++17 -Wall -Wextra task5_emplace.cpp -o task5
// =====================================================================

#include <iostream>
#include <vector>

struct GpsFix
{
    double lat;
    double lon;
    int sats;

    // Constructor: runs when a GpsFix is built from three values.
    GpsFix(double la, double lo, int s) : lat(la), lon(lo), sats(s)
    {
        std::cout << "  constructed\n";
    }

    // Copy constructor: runs when a GpsFix is copied from another.
    GpsFix(const GpsFix& other) : lat(other.lat), lon(other.lon), sats(other.sats)
    {
        std::cout << "  copied\n";
    }

    // Move constructor: runs when a GpsFix is moved from a temporary.
    // (Move semantics get their own task later.)
    GpsFix(GpsFix&& other) noexcept : lat(other.lat), lon(other.lon), sats(other.sats)
    {
        std::cout << "  moved\n";
    }
};

int main()
{
    std::vector<GpsFix> fixes;
    fixes.reserve(2);  // pre-allocate so resizing doesn't add extra copies

    std::cout << "push_back:\n";
    fixes.push_back(GpsFix(51.26, -1.08, 12));
    // TODO (1 line): push_back a GpsFix(51.26, -1.08, 12)

    std::cout << "emplace_back:\n";
    fixes.emplace_back(51.27, -1.09, 11);
    // TODO (1 line): emplace_back with 51.27, -1.09, 11

    return 0;
}

// ANSWER: