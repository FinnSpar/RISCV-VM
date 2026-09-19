#include "sign_extend.hpp"
#include "debug.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

void runTest(uint32_t value, uint8_t signBit, uint32_t expected) {
    uint32_t result = signExtend(value, signBit);

    std::cout << "Input:    ";
    printBits(value);

    std::cout << "Result:   ";
    printBits(result);

    std::cout << "Expected: ";
    printBits(expected);

    std::cout << '\n';

    assert(result == expected);
}

int main() {
    std::cout << "Testing sign extension...\n\n";

    // 12-bit positive value:
    // sign bit = bit 11, which is 0
    runTest(
        0x000007FF,
        11,
        0x000007FF
    );

    // 12-bit negative value:
    // 0x800 has bit 11 set
    runTest(
        0x00000800,
        11,
        0xFFFFF800
    );

    // 12-bit representation of -1
    runTest(
        0x00000FFF,
        11,
        0xFFFFFFFF
    );

    // Small 5-bit positive value
    // sign bit = bit 4
    runTest(
        0b00000111,
        4,
        0b00000111
    );

    // Small 5-bit negative value
    // 10000 in 5-bit signed representation
    runTest(
        0b00010000,
        4,
        0xFFFFFFF0
    );

    // 5-bit -1
    runTest(
        0b00011111,
        4,
        0xFFFFFFFF
    );

    std::cout << "All sign extension tests passed!\n";

    return 0;
}