//
// Created by udl on 30/03/2026.
//
#include <iostream>
#include <fcntl.h>
#include <unistd.h>

// no checks that file opened successfully, never closed.
// int main() {
//     int fd = open("file.txt", O_RDONLY);
//     char buffer[1024];
//     read(fd, buffer, 1024);
//     std::cout << "file contents: " << buffer << std::endl;
//     // close(fd);
//     return 0;
// }

int main() {
    int fd = open("../data/file.txt", O_RDONLY);
    char buffer[1024];
    if (fd == -1) {
        return 1;
    }
    read(fd, buffer, 1024);
    std::cout << "file contents: " << buffer << std::endl;
    close(fd);
    return 0;
}
