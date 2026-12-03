//
// Created by udl on 29/03/2026.
//

#include <iostream>

// issue
// int main() {
//     int * x = new int(42);
//     delete x;
//     delete x;
//     return 0;
// }

// fix
// int main() {
//     int * x = new int(42);
//     delete x;
//     x = nullptr;
//     delete x;
//     return 0;
// }

// use after delete
int main() {
    int* x = new int(42);
    delete x;
    x = nullptr;
    std::cout << *x << std::endl; // undefined behaviour
    return 0;
}

