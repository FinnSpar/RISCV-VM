#pragma once
#include <cstdint>

//for memory
class Memory;

//for config
class Config;

//function that prints out the values of memory at the given start address 
void dumpMem(Memory& memory, uint32_t start, uint32_t length);

//prints out the current status of the configuration class
void printConfig(const Config& config);

//prints out the bits for uint32_t value
void printBits(uint32_t value);


