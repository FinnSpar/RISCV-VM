#include "memoryStage.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool sameInstruction(const Instruction& a, const Instruction& b) {
    return a.inst == b.inst &&
           a.pc == b.pc &&
           a.left == b.left &&
           a.right == b.right &&
           a.result == b.result &&
           a.disp_strval == b.disp_strval &&
           a.rd == b.rd &&
           a.memop == b.memop &&
           a.aluop == b.aluop;
}

// Run one instruction through both clock edges.
// The published output must stay unchanged during the rising edge.
Instruction run(memoryStage& stage, const Instruction& input) {
    Instruction previous = stage.getCurrentMemory();

    stage.rising_edge(input);

    check(sameInstruction(stage.getCurrentMemory(), previous),
          "Output changed before falling_edge");

    stage.falling_edge();
    return stage.getCurrentMemory();
}

int main() {
    try {
        Memory ram(256);
        Hart hart(0, false); // MMU disabled: use physical addresses directly.
        MemorySystem system(ram);
        memoryStage stage(system, hart);

        // RAM is initially uninitialized, so initialize every test byte.
        for (uint32_t address = 0; address < 256; ++address) {
            ram.write(address, 1, 0xAA);
        }

        const Instruction initial = stage.getCurrentMemory();
        check(initial.inst == 0x00000013 &&
              initial.rd == 0 && initial.memop == 0,
              "Initial output is not a bubble");

        // Test SB, SH, and SW.
        for (uint8_t width = 0; width < 3; ++width) {
            uint8_t size = static_cast<uint8_t>(1u << width);
            uint32_t address = 32 + width * 16;

            Instruction store{};
            // Encode sb/sh/sw x2, 0(x1).
            store.inst = 0x23u | (uint32_t(width) << 12) |
                         (1u << 15) | (2u << 20);
            store.memop = static_cast<uint8_t>(0b101 + width);
            store.result = address;
            store.disp_strval = 0x12345678;

            Instruction output = run(stage, store);

            check(sameInstruction(output, store),
                  "Store changed its instruction packet");

            for (uint8_t byte = 0; byte < size; ++byte) {
                uint32_t expected =
                    (store.disp_strval >> (8 * byte)) & 0xFF;

                check(ram.read(address + byte, 1) == expected,
                      "Store wrote an incorrect byte");
            }

            check(ram.read(address - 1, 1) == 0xAA,
                  "Store changed the preceding byte");
            check(ram.read(address + size, 1) == 0xAA,
                  "Store wrote beyond its requested size");
        }

        // Prepare data independently of the stage's store implementation.
        ram.write(96, 1, 0x80);
        ram.write(112, 2, 0x8000);
        ram.write(128, 4, 0x12345678);

        struct LoadTest {
            uint8_t memop;
            uint8_t funct3;
            uint32_t address;
            uint32_t expected;
        };

        const LoadTest loads[] = {
            {0b001, 0b000, 96,  0xFFFFFF80}, // LB
            {0b001, 0b100, 96,  0x00000080}, // LBU
            {0b010, 0b001, 112, 0xFFFF8000}, // LH
            {0b010, 0b101, 112, 0x00008000}, // LHU
            {0b011, 0b010, 128, 0x12345678}  // LW
        };

        for (const LoadTest& test : loads) {
            Instruction load{};
            // Encode a load into x5 from 0(x1).
            load.inst = 0x03u | (5u << 7) |
                        (uint32_t(test.funct3) << 12) | (1u << 15);
            load.rd = 5;
            load.memop = test.memop;
            load.result = test.address;

            Instruction output = run(stage, load);
            Instruction expected = load;
            expected.result = test.expected;

            check(sameInstruction(output, expected),
                  "Load returned incorrect data or changed another field");
        }

        check(hart.readRegister(5) == 0,
              "Memory stage wrote directly to the register file");

        // An arithmetic result outside RAM must still pass through.
        Instruction add{};
        add.inst = 0x002082B3; // add x5, x1, x2
        add.pc = 20;
        add.left = 300;
        add.right = 400;
        add.result = 700;
        add.rd = 5;
        add.memop = 0;

        check(sameInstruction(run(stage, add), add),
              "Non-memory instruction did not pass through unchanged");

        std::cout << "All basic memory-stage tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << '\n';
        return 1;
    }
}