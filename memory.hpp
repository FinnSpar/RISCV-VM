#pragma once
#include <vector>
#include <cstdint>
#include <cstddef>

class Memory {
    public:
        Memory(size_t size) : memory(size) {}
        uint32_t read(uint32_t address, uint32_t size);
        void write(uint32_t address, uint8_t val);
        
    private:
        std::vector<uint8_t> memory;
        
};