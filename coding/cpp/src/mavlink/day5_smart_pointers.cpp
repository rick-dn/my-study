//
// Created by udl on 29/03/2026.
//
#include <iostream>
#include <memory>

// replace this
// int main() {
//     int* x = new int(42);
//     std::cout << *x << std::endl;
//     delete x;
//     return 0;
// }

// Can't compile
// int main() {
//     std::unique_ptr<int> x = std::make_unique<int>(42);
//     std::cout << *x << std::endl;
//
//
//     // doesn't compile
//     // auto y = x;
// }

// with auto
int main() {
    auto x = std::make_unique<int>(42);
    std::cout << *x << std::endl;


    // doesn't compile
    // auto y = x;

    //but moves
    auto y = std::move(x);
    std::cout << *y << std::endl;

    // results in error
    // std::cout << *x << std::endl;

    return 0;
}