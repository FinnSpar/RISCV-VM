#pragma once
#include <cstdint>
#include <cstddef>
#include <memory>


/**
 * This is the memory class (may switch to machine class later)
 * 
 * Allows for the allocation of the ram size in the constructor and the reading
 * and writng of memory in the API. 
 * Each address `N` matches to the `N`th address.
 */
class Memory {
    public:
        Memory(std::size_t size)
            : memory(new uint8_t[size]),
              max_size(size){
        } 

        uint32_t read(uint32_t address, uint8_t size);
        void write(uint32_t address, uint8_t size, uint32_t val);
        
        uint64_t getSize();
        
    private:
        std::unique_ptr<uint8_t[]> memory;
        uint64_t max_size;
        
};
