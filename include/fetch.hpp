#include "hart.hpp"
#include "memory.hpp"

#include <cstdint>

#pragma once


/**
 * This struct is the main object that will be passed around
 * durring the pipeline stage of the machine. 
 */
struct Instruction{
    public:

    uint32_t inst;
    uint32_t left;
    uint32_t right;
    uint32_t result;
    uint32_t disp_strval;
    
    uint8_t rd;
    uint8_t memop;
    uint8_t aloup;
};

/**
 * This struct is in charge of reading from memory on the rising edge,
 * and writing to the next instruction object on the falling edge. 
 * 
 * It has a current Instructon object that acts as a buffer, and the
 * next instruction will be updated when it is time to write. 
 */
struct FetchStage{
    private:
        Instruction current;
        Instruction next;
        uint32_t nextPC;
    public:

        //the two fucntions that will write to the current and next instruction. 
        void rising_edge(Hart& h, Memory& m);
        void falling_edge();
};

