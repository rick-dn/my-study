#pragma once
#include <string>
#include <cstdint>

class SerialPort {
    public:
        SerialPort(const std::string& port, int baud);
        std::uint8_t readByte();
        ~SerialPort();
        SerialPort(const SerialPort&) = delete;
        SerialPort& operator = (const SerialPort&) =delete;
    private:
        int fd;
        int baud;
};

