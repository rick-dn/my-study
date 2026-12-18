// =====================================================================
// TASK P8: Pointers and arrays: walking a byte buffer
// =====================================================================
//
// CONCEPT: this is where raw pointers are still everywhere: C APIs,
// serial ports, MAVLink packets. They pass a buffer as
//   (const uint8_t* buf, std::size_t len)
// i.e. a pointer to the FIRST byte plus a separate length.
//
// Three facts make this work:
//   1. An array name turns ("decays") into a pointer to its first
//      element:   uint8_t* p = packet;   is the same as   p = &packet[0];
//   2. Pointer arithmetic: p + 1 points at the NEXT element (not the
//      next byte in memory: it steps by sizeof(element)).
//   3. p[i] is just shorthand for *(p + i).
//
// NOTE: uint8_t prints as a character, not a number. Wrap it in
// static_cast<int>(...) when printing.
//
// YOUR JOB (5 lines):
//   1. In main(): declare a const uint8_t* called `p` set to packet.
//   2. Print *p, *(p + 1) and p[2] as numbers (static_cast<int>).
//   3. Finish xorChecksum(): loop i from 0 to len, and XOR each byte
//      into sum using *(buf + i).  (XOR in C++ is ^ , so sum ^= x;)
//   4. In main(): print xorChecksum(packet, sizeof(packet)) as a number.
//
// EXPERIMENT: print p and p + 1 (the addresses). How far apart are
//             they? Now make an int array and do the same. How far
//             apart are those, and why?
//
// QUESTION: inside xorChecksum(), what would sizeof(buf) give, and why
//           does a C-style function need the separate `len` parameter?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_8.cpp -o pointers_8
// =====================================================================

#include <iostream>
#include <cstdint>   // uint8_t
#include <cstddef>   // std::size_t

// XOR of every byte: a (very) simple packet checksum.
uint8_t xorChecksum(const uint8_t* buf, std::size_t len)
{
    uint8_t sum = 0;

    // TODO (2-3 lines): loop over len bytes, sum ^= *(buf + i)
    for (std::size_t i=0; i<len; i++) {
        sum ^= *(buf +i);
    }

    return sum;
}

int main()
{
    // Start of a MAVLink v1 packet: start byte, length, seq, sysid, ...
    const uint8_t packet[] = {0xFE, 0x09, 0x01, 0x01, 0x00, 0x00};

    // TODO 1 (1 line): const uint8_t* p = packet
    const uint8_t * p = packet;

    // TODO 2 (1 line): print *p, *(p + 1), p[2] as ints   (expect 254 9 1)
    std::cout << static_cast<int>(*p) << " " << static_cast<int>(*(p+1)) << " " << static_cast<int>(*(p+2)) << std::endl;

    // TODO 4 (1 line): print xorChecksum(packet, sizeof(packet)) as an int
    //                  (expect 247)
    std::cout << static_cast<int>(xorChecksum(packet, sizeof(packet))) << std::endl;

    return 0;
}

// ANSWER:
