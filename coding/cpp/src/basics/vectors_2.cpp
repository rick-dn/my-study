// =====================================================================
// TASK 2: Vector quirks with IMU samples
// =====================================================================
//
// You receive a stream of IMU accelerometer samples (z-axis, m/s^2).
// Some samples are glitches (spikes). Your job:
//
//   1. Build a vector of samples using push_back. Reserve space first.
//   2. Print size() and capacity() before and after reserve + push_back.
//   3. Remove glitches (|accel_z - 9.81| > 2.0) using the erase-remove
//      idiom (std::remove_if + erase). No manual loops with erase.
//   4. Scale every remaining sample by a calibration factor IN PLACE
//      using a range-based for loop. (Quirk: by value vs by reference.)
//   5. Access an element safely with at() and catch the exception when
//      the index is out of range. Compare with operator[] (don't run
//      the [] version out of range - just note in a comment why).
//
// QUESTIONS (answer in comments at the bottom):
//   Q1. What is the difference between size() and capacity()?
//   Q2. Why does remove_if alone NOT shrink the vector?
//   Q3. In step 4, what happens if you write `for (double s : samples)`?
//   Q4. Why might a pointer/reference to samples[0] become invalid
//       after a push_back?
//
// Build: g++ -std=c++17 -Wall -Wextra task2_vectors.cpp -o task2
// =====================================================================

#include <iostream>
#include <vector>
#include <algorithm>  // std::remove_if
#include <cmath>      // std::abs
#include <stdexcept>  // std::out_of_range

void printVector(const std::vector<double>& v, const char* label)
{
    std::cout << label << " [size=" << v.size()
              << ", capacity=" << v.capacity() << "]: ";
    for (const double& s : v) std::cout << s << " ";
    std::cout << "\n";
}

int main()
{
    const double raw[] = {9.80, 9.83, 15.20, 9.79, 9.82,
                          2.10, 9.81, 9.85, 22.00, 9.78};
    const double calibrationFactor = 1.002;

    std::vector<double> samples;

    // --- Step 1 & 2: reserve, then push_back every raw sample ---------
    std::cout << "Before reserve: size=" << samples.size()
              << " capacity=" << samples.capacity() << "\n";

    // TODO: reserve space for 10 samples
    samples.reserve(10);

    // TODO: push_back each value from raw[] (range-based for is fine)
    int i = 0;
    for (i = 0; i < std::size(raw); i++ ) {

        samples.push_back(raw[i]);

    };

    printVector(samples, "Raw");

    // --- Step 3: erase-remove idiom to drop glitches -----------------
    // TODO: use std::remove_if with a lambda, then samples.erase(...)
    auto erased = std::remove_if(samples.begin(), samples.end(), [](double x) {return std::abs(x -9.81) > 2.0;});
    samples.erase(erased, samples.end());

    printVector(samples, "Filtered");

    // --- Step 4: scale in place ---------------------------------------
    // TODO: range-based for loop that MODIFIES each sample
    // `double&` (reference) means `s` IS the element inside the vector.
    // With plain `double s`, `s` would be a copy and the vector wouldn't change.
    for (double& s : samples) {
        s *= calibrationFactor;
    }

    printVector(samples, "Calibrated");

    // --- Step 5: safe access with at() --------------------------------
    // TODO: try samples.at(100), catch std::out_of_range, print e.what()
    try {
        double value = samples.at(100);   // at() checks the index first
        std::cout << "samples.at(100) = " << value << "\n";  // never reached
    } catch (const std::out_of_range& e) {
        std::cout << "Caught out_of_range: " << e.what() << "\n";
    }
    // samples[100] does NOT check the index: reading past the end is
    // undefined behaviour (garbage value, crash, or silent memory corruption),
    // and no exception is thrown - so there would be nothing to catch.

    return 0;
}

// =====================================================================
// ANSWERS
// Q1:
// Q2:
// Q3:
// Q4:
// =====================================================================