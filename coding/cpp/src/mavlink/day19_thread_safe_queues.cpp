//
// Created by udl on 07/04/2026.
//
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

std::queue<int> q;
std::mutex m;
std::condition_variable cv;


void producer() {
    for (int i = 0; i < 5; i++) {
        std::lock_guard<std::mutex> lk(m);
        q.push(i);
        cv.notify_all();
        std::cout << "produced: " << i << "\n";
    }
}

void consumer() {
    for (int i = 0; i < 5; i++) {

        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [] { return !q.empty(); });
        int val = q.front();
        q.pop();
        std::cout << "consumed: " << val << "\n";
    }
}

int main() {
    std::thread t1(producer);
    std::thread t2(consumer);
    t1.join();
    t2.join();
}