//
// Created by udl on 01/04/2026.
//
#include <iostream>
#include <mutex>
#include <thread>

std::mutex m;
int counter = 0;

void increment() {
    for (int i = 0; i < 100000; i++) {
        m.lock();
        counter++;
        m.unlock();
    }
}

int main() {
    std::thread t1(increment);
    std::thread t2(increment);

    t1.join();
    t2.join();

    std::cout << "Final counter: " << counter << std::endl;
}