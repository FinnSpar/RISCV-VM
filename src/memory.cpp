#include "memory.hpp"
#include <stdexcept>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <iostream>
#include <iomanip>


//Function to read from memory. Each time it reads, the function checks to make sure the read will not be out of bounds
//reads in little endian
uint32_t Memory::read(uint32_t address, uint8_t size){
    //Bounds check and size check
    if(!(size == 1 || size == 2 || size == 4)){
       throw std::invalid_argument("Invalid memory access size");
    }
        if (address  > max_size - size){
        throw std::out_of_range("Reaching out of bounds");
    }

        //the  code is taking size individual bytes from memory and combining
        //them into one uint32_t value in little-endian order.
        uint32_t val = 0;
        for(uint8_t i = 0; i < size; i+=1){
            uint32_t temp = ((uint32_t)memory[address + i]) << 8 * i;
            val |= temp;
        }
    return val;
}


/*
 * allows for the writing to memmory.
 *
 * checks to make sure the block size is either 1, 2, or 4.
 * then writes the value to the given address in little endian order
 */
void Memory::write(uint32_t address, uint8_t size, uint32_t val){
    //checks for size and range
    if(!(size == 1 || size == 2 || size == 4)){
       throw std::invalid_argument("Invalid memory access size");
    }
    if(address > max_size - size)  {
        throw std::out_of_range("Reaching out of bounds");
    }  
    

    //actually writing to memory in little endian.
    for(uint8_t i = 0; i < size; i +=1){
        uint32_t shifted = val >> 8 * i;
        uint8_t lower = shifted & 0xFF;
        memory[address + i] = lower;
    }

}

uint64_t Memory::getSize(){
    return max_size;
}
