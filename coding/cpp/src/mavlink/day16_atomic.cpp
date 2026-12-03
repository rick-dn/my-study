//
// Created by udl on 01/04/2026.
//

#include <atomic>
#include <iostream>
#include <thread>

// int counter = 0;
std::atomic<int> counter = 0;

void increment() {
    for (int i = 0; i < 100000; i++) {
        counter++;
    }
}

int main() {
    std::thread t1(increment);
    std::thread t2(increment);

    t1.join();
    t2.join();

    std::cout << "Final counter: " << counter << std::endl;
}
