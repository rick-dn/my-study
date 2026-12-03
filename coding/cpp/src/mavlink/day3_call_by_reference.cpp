//
// Created by udl on 29/03/2026.
//
#include <iostream>

// void addTen(int x) {
//     x += 10;
//     std::cout << x << std::endl;
// }

void addTen(int& x) {
    x += 10;
    std::cout << x << std::endl;
}

int main() {
    int x = 5;
    // addTen(x);
    addTen(x);
    std::cout << x << std::endl;
    return 0;
}
