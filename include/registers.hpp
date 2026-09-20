#pragma once
#include <array>
#include <cstdint>

/**
 * The registers class
 * 
 * a set array of uint32_t registers, as well as a read and write wrapper
 * function pair to access them.
 */
class Registers{
    public:
        uint32_t read(uint8_t index) const;
        void write(uint8_t index, uint32_t value);
    private:
        std::array<uint32_t, 32> registers{0};
};

void dumpReg(Registers& reg);