#include "registers.hpp"
#include <stdexcept>
#include <cstdint>

//register read funtion that returns the value at the given index.
//if the index is 0, then return 0. if index is greater than 32, throw an error.
uint32_t Registers::read(uint8_t index) const{
    if(index >= 32){
        throw std::out_of_range("Reaching out of bounds");
    }
    if(index == 0){
        return 0;
    }
    return registers[index];
}

//wrapper function that writes the given value to the register. 
// if you attempt to write to 0, nothing happens and silently continue.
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