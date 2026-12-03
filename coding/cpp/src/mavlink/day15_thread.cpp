//
// Created by udl on 31/03/2026.
//
#include <iostream>
#include <chrono>
#include <thread>
#include <thread>

void sendheartbeat() {

    while (true) {

    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::cout << "sendheartbeat" << std::endl;
    }
}

void receiveheartbeat() {

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        std::cout << "received heartbeat" << std::endl;
    }

}


int main() {

    std::thread sender(sendheartbeat);
    std::thread receiver(receiveheartbeat);

    sender.join();
    receiver.join();


}