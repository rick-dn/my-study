//
// Created by udl on 30/03/2026.
//
#include <iostream>
#include <fcntl.h>
#include <unistd.h>


// no termois and baud rate
// int main () {
//     int fd = open("/dev/tty0", O_RDWR | O_NOCTTY);
//     if (fd < 0) {
//         return 0;
//     }
//     char buf[1024];
//     read(fd, buf, sizeof(buf));
//     std::cout << buf << std::endl;
//     close(fd);
// }

#include <termios.h>
int main () {
    int fd = open("/dev/tty0", O_RDWR | O_NOCTTY);

    if (fd < 0) {
        return 0;
    }

    struct termios options;
    tcgetattr(fd, &options);
    cfsetspeed(&options, B57600);
    tcsetattr(fd, TCSANOW, &options);

    char buf[1024];
    read(fd, buf, sizeof(buf));
    std::cout << "port data" << buf << std::endl;
    close(fd);
}