#include <iostream>

#include "memory.hpp"
#include "registers.hpp"

int main()
{
    Memory mem(1024);

    std::cout << "=== Memory Tests ===\n";

    // 1-byte read/write
    mem.write(10, 1, 0xAB);
    std::cout << "1-byte test: "
              << (mem.read(10, 1) == 0xAB ? "PASS" : "FAIL")
              << '\n';

    // 2-byte read/write
    mem.write(20, 2, 0x1234);
    std::cout << "2-byte test: "
              << (mem.read(20, 2) == 0x1234 ? "PASS" : "FAIL")
              << '\n';

    // 4-byte read/write
    mem.write(30, 4, 0x12345678);
    std::cout << "4-byte test: "
              << (mem.read(30, 4) == 0x12345678 ? "PASS" : "FAIL")
              << '\n';

    // Nonzero address
    mem.write(100, 4, 0xDEADBEEF);
    std::cout << "Nonzero address test: "
              << (mem.read(100, 4) == 0xDEADBEEF ? "PASS" : "FAIL")
              << '\n';

    // Overwrite existing data
    mem.write(200, 4, 0xFFFFFFFF);
    mem.write(200, 4, 0x00000000);
    std::cout << "Overwrite test: "
              << (mem.read(200, 4) == 0x00000000 ? "PASS" : "FAIL")
              << '\n';

    // Last valid byte
    mem.write(1023, 1, 0x55);
    std::cout << "Last valid address test: "
              << (mem.read(1023, 1) == 0x55 ? "PASS" : "FAIL")
              << '\n';

    // Out-of-bounds access
    try {
        mem.write(1023, 4, 0x12345678);
        std::cout << "Out-of-bounds test: FAIL\n";
    }
    catch (const std::out_of_range&) {
        std::cout << "Out-of-bounds test: PASS\n";
    }

    // Invalid size
    try {
        mem.read(0, 3);
        std::cout << "Invalid size test: FAIL\n";
    }
    catch (const std::invalid_argument&) {
        std::cout << "Invalid size test: PASS\n";
    }

    std::cout << "=== Tests Complete ===\n";

    dumpMem(mem, 0, 64);

    return 0;
}