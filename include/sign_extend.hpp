#pragma once
#include "sign_extend.hpp"
#include <cstdint>


//a sign extend function that takes a value and the index of the sign bit
uint32_t signExtend(uint32_t value, uint8_t signBit);