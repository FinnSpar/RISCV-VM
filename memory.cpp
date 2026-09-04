#include "memory.hpp"
#include <stdexcept>
#include <cstdint>
#include <cstddef>
#include <memory>


//Function to read from memory. Each time it reads, the function checks to make sure the read will not be out of bounds
uint32_t Memory::read(uint32_t address, uint8_t size){
    //Bounds check **fix later when overall error checking**
    if (address + (uint32_t)size  > max_size){
        throw std::out_of_range("Reaching out of bounds");
    }

    uint32_t val;
    for(uint8_t i = 0; i < size; i+=1){
        uint32_t temp = ((uint32_t)memory[address]) << 8 * i;
        val += temp;
    }
    return val;
}
         
void Memory::write(uint32_t address, uint8_t size, uint32_t val){
    if(address + size > max_size)  {
        throw std::out_of_range("Reaching out of bounds");
    }  
    uint8_t temp = 12;
    memory[address] = temp;
    memory[address + 1] = temp;
    memory[address + 2] = temp;
    memory[address + 3] = temp;
}