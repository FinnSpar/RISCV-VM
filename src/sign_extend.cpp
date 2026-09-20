
#include "sign_extend.hpp"
#include <cstdint>


//This is the sign extend function, that takes a uint32_t and fills the rest of the number
//with the value of the signed bit.
uint32_t signExtend(uint32_t value, uint8_t signBit){

    //isolates the sign bit.
    uint32_t v = value >> signBit;
    v &= 0x1;

    //makes a mask with the sign bit that will either be all 0s or 1s.
    uint32_t fullMask = 0u - v;
    
    //shifts the mask over to the left of the sign bit position.
    fullMask <<= (signBit);

    //or the mask to the original value to preform the sign extend.
    uint32_t output = value | fullMask;

    return output;
}   