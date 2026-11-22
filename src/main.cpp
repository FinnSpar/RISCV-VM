#include "writeback.hpp"
#include <cassert>
#include <iostream>

int main() {
    Hart hart(0, false);
    writeBackStage wb(hart);

    hart.writeRegister(5, 7);

    Instruction instruction{};
    instruction.rd = 5;
    instruction.result = 42;

    wb.rising_edge(instruction);
    assert(hart.readRegister(5) == 7);

    wb.falling_edge();
    assert(hart.readRegister(5) == 42);

    std::cout << "Passed: x5 stayed 7 on rising edge and became 42 on falling edge.\n";
}