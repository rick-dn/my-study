//
// Created by udl on 29/03/2026.
//
#include <iostream>

void leaky() {
    // heap
    int* x = new int(42);
    std::cout << x << " " << *x << std::endl;
    // delete is mandatory
    delete x;
}

void non_leaky() {
    int x = 42;
    int* ptr = &x;
    std::cout << ptr << " " << *ptr << " " << &x << std::endl;
}

int main() {
    leaky();
    non_leaky();
}