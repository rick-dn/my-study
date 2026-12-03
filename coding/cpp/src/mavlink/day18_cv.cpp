//
// Created by udl on 01/04/2026.
//
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>

std::condition_variable cv;
std::mutex m;
bool dataReady = false;

void producer() {
    std::this_thread::sleep_for(std::chrono::seconds(2));
    {std::lock_guard<std::mutex> lg(m);
    dataReady = true;
    std::cout << "data produced\n";
    }

    cv.notify_all();
}

void consumer() {

    std::unique_lock<std::mutex> lg(m);
    cv.wait(lg, [] () { return dataReady; });
    // while (!dataReady) {
    //     // spinning, wasting CPU
    // }
    std::cout << "data consumed\n";
}

int main() {
    std::thread t1(producer);
    std::thread t2(consumer);
    t1.join();
    t2.join();
}