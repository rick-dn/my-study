//
// Created by udl on 30/03/2026.
//
#include <iostream>
#include <exception>

// void process() {
//     int* data = new int(99);
//     // imagine something throws an exception here
//     throw std::runtime_error("oops");
//     delete data; // never reached
// }

// raii solution
class IntGuard {
public:
    IntGuard(int val) {data = new int(val);}
    ~IntGuard() {delete data; std::cout << "cleand up" << std::endl;}
private:
    int* data;
};

void process () {
    IntGuard guard(42);
    // can't do the following
    // IntGuard * guard = new IntGuard(42);
    throw std::runtime_error("oops");
}

int main() {
    try {
        process();
    } catch(const std::exception& e) {
        std::cout << e.what() << std::endl;
    }

    return 0;
}