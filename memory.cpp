#include "memory.hpp"
#include <stdexcept>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <iostream>
#include <iomanip>


//Function to read from memory. Each time it reads, the function checks to make sure the read will not be out of bounds
uint32_t Memory::read(uint32_t address, uint8_t size){
    //Bounds check and size check
    if(!(size == 1 || size == 2 || size == 4)){
       throw std::invalid_argument("Invalid memory access size");
    }
        if (address  > max_size - size){
        throw std::out_of_range("Reaching out of bounds");
    }

    uint32_t val = 0;
    for(uint8_t i = 0; i < size; i+=1){
        uint32_t temp = ((uint32_t)memory[address + i]) << 8 * i;
        val |= temp;
    }
    return val;
}
         
void Memory::write(uint32_t address, uint8_t size, uint32_t val){
    //checks for size and range
    if(!(size == 1 || size == 2 || size == 4)){
       throw std::invalid_argument("Invalid memory access size");
    }
    if(address > max_size - size)  {
        throw std::out_of_range("Reaching out of bounds");
    }  
    

    for(uint8_t i = 0; i < size; i +=1){
        uint32_t shifted = val >> 8 * i;
        uint8_t lower = shifted & 0xFF;
        memory[address + i] = lower;
    }


}

void dumpMem(Memory& mem, uint32_t start, uint32_t length){
    for (uint32_t i = 0; i < length; i++) {

        if (i % 16 == 0) {
            std::cout << '\n'
                      << std::hex
                      << std::setw(8)
                      << std::setfill('0')
                      << start + i
                      << ": ";
        }

        uint32_t byte = mem.read(start + i, 1);

        std::cout << std::setw(2)
                  << std::setfill('0')
                  << byte
                  << ' ';
    }

    std::cout << std::dec << '\n';
}

void testMem(Memory& mem){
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

}