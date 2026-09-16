#include "registers.hpp"
#include <stdexcept>
#include <cstdint>


uint32_t Registers::read(uint8_t index) const{
    if(index >= 32){
        throw std::out_of_range("Reaching out of bounds");
    }
    if(index == 0){
        return 0;
    }
    return registers[index];
}

void Registers::write(uint8_t index, uint32_t value){
    if(index >= 32){
        throw std::out_of_range("Reaching out of bounds");
    }
    //Writeup states that the x0 register remains 0.
    //this makes sure you do not write to it.
    if(index == 0){
        return;
    }
    registers[index] = value;
}