
#include "sign_extend.hpp"
#include <cstdint>

uint32_t signExtend(uint32_t value, uint8_t signBit){



    uint32_t v = value >> signBit;
    v &= 0x1;

    uint32_t fullMask = 0u - v;
    
    fullMask <<= (signBit + 1);

    uint32_t output = value | fullMask;



    return output;
}   