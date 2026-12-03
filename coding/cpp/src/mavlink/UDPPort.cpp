//
// Created by udl on 30/03/2026.
//
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main() {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    char buf[1024];
    recvfrom(fd, buf, sizeof(buf), 0, nullptr, nullptr);
    std::cout << buf << std::endl;
    close(fd);
    return 0;
}