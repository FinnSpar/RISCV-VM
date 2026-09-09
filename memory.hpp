#pragma once
#include <cstdint>
#include <cstddef>
#include <memory>

class Memory {
    public:
        Memory(std::size_t size)
            : memory(new uint8_t[size]),
              max_size(size){
        } 
        uint32_t read(uint32_t address, uint8_t size);
        void write(uint32_t address, uint8_t size, uint32_t val);
        
    private:
        std::unique_ptr<uint8_t[]> memory;
        uint64_t max_size;
        
};

//Dev function to print out the current state of the RAM
void dumpMem(Memory& mem, uint32_t start, uint32_t length);
void testMem(Memory& mem);
