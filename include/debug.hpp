#pragma once
#include <cstdint>
//for memory
class Memory;
class Config;

void dumpMem(Memory& memory, uint32_t start, uint32_t length);

//for configuration
void printConfig(const Config& config);


void printBits(uint32_t value);


