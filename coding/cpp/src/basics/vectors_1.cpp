#include <iostream>
#include <vector>
#include <numeric>    // std::accumulate
#include <algorithm>  // std::max_element

double computeMean(const std::vector<double>& altitudes)
{
    if (altitudes.empty()) return 0.0;  // avoid divide by zero
    return std::accumulate(altitudes.begin(), altitudes.end(), 0.0) / altitudes.size();
}

double computeMax(const std::vector<double>& altitudes)
{
    if (altitudes.empty()) return 0.0;  // avoid dereferencing end() (UB)
    return *std::max_element(altitudes.begin(), altitudes.end());
}

int main()
{
    std::vector<double> altitudes = {100.2, 100.5, 99.8, 100.1, 100.7,
                                     99.9, 100.3, 100.0, 100.6, 99.7};

    double mean = computeMean(altitudes);
    double max  = computeMax(altitudes);

    std::cout << "Mean: " << mean << " m\n";
    std::cout << "Max:  " << max  << " m\n";

    return 0;
}