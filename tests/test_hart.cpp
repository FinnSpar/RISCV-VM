#include "hart.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>

int main() {
    std::cout << "Testing Hart...\n";

    // ---------------------------------------------------------
    // Constructor / basic state
    // ---------------------------------------------------------

    Hart hart(2, 1000, true);

    // PC should start at 0
    assert(hart.getPC() == 0);

    // Hart ID should appear through mhartid CSR
    assert(hart.readCSR(0xF14) == 2);

    // Stack pointer x2 should be memory size rounded DOWN
    // to a 16-byte boundary.
    // 1000 -> 992
    assert(hart.readRegister(2) == 992);


    // ---------------------------------------------------------
    // Program counter
    // ---------------------------------------------------------

    hart.setPC(0x12345678);
    assert(hart.getPC() == 0x12345678);


    // ---------------------------------------------------------
    // General-purpose registers
    // ---------------------------------------------------------

    hart.writeRegister(5, 0xDEADBEEF);
    assert(hart.readRegister(5) == 0xDEADBEEF);

    // x0 must always read zero
    assert(hart.readRegister(0) == 0);

    // Writing x0 must do nothing
    hart.writeRegister(0, 12345);
    assert(hart.readRegister(0) == 0);


    // ---------------------------------------------------------
    // Initial counter CSR values
    // ---------------------------------------------------------

    assert(hart.readCSR(0xC00) == 0); // cycle
    assert(hart.readCSR(0xC80) == 0); // cycleh

    assert(hart.readCSR(0xC01) == 0); // time
    assert(hart.readCSR(0xC81) == 0); // timeh

    assert(hart.readCSR(0xC02) == 0); // instret
    assert(hart.readCSR(0xC82) == 0); // instreth


    // ---------------------------------------------------------
    // satp with MMU enabled
    // ---------------------------------------------------------

    hart.writeCSR(0x180, 0xABCDEF01);
    assert(hart.readCSR(0x180) == 0xABCDEF01);


    // ---------------------------------------------------------
    // satp with MMU disabled
    // ---------------------------------------------------------

    Hart noMMU(0, 1024, false);

    assert(noMMU.readCSR(0x180) == 0);

    // Writing satp should have no effect when MMU is disabled
    noMMU.writeCSR(0x180, 0xFFFFFFFF);
    assert(noMMU.readCSR(0x180) == 0);


    // ---------------------------------------------------------
    // Read-only CSR writes should throw
    // ---------------------------------------------------------

    bool threw = false;

    try {
        hart.writeCSR(0xF14, 123); // mhartid
    } catch (const std::runtime_error&) {
        threw = true;
    }

    assert(threw);


    threw = false;

    try {
        hart.writeCSR(0xC00, 123); // cycle
    } catch (const std::runtime_error&) {
        threw = true;
    }

    assert(threw);


    // ---------------------------------------------------------
    // Unsupported CSR read
    // ---------------------------------------------------------

    threw = false;

    try {
        hart.readCSR(0x999);
    } catch (const std::invalid_argument&) {
        threw = true;
    }

    assert(threw);


    // ---------------------------------------------------------
    // Unsupported CSR write
    // ---------------------------------------------------------

    threw = false;

    try {
        hart.writeCSR(0x999, 123);
    } catch (const std::invalid_argument&) {
        threw = true;
    }

    assert(threw);


    std::cout << "All Hart tests passed!\n";
    return 0;
}