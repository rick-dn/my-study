#include <SerialPort.h>
#include <string>
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>

SerialPort::SerialPort(const std::string& port, int baud) {
    this->fd = open(port.c_str(), O_RDWR | O_NOCTTY);
    this->baud = baud;

    struct termios options;
    tcgetattr(fd, &options);
    cfsetspeed(&options, baud);
    tcsetattr(fd, TCSANOW, &options);
}

std::uint8_t SerialPort::readByte() {
    std::uint8_t byte = 0;
    read(fd, &byte, 1);
    return byte;
}

SerialPort::~SerialPort() {
    if (fd >= 0) close(fd);
}
