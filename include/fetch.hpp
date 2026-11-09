#include "hart.hpp"
#include "memory.hpp"

#include <cstdint>
#include <vector>

#pragma once


/**
 * This struct is the main object that will be passed around
 * durring the pipeline stage of the machine. 
 */
struct Instruction{
    public:

    uint32_t inst = 0;
    uint32_t pc = 0;
    uint32_t left = 0;
    uint32_t right = 0;
    uint32_t result = 0;
    uint32_t disp_strval = 0;
    
    uint8_t rd = 0;
    uint8_t memop = 0;
    uint8_t aluop = 0;
};

struct predictionMetadata{
    bool predictedTaken = false;
    uint32_t predictedNextPC = 0;
};

/* This is a simple struct that essentially makes a tuple for both the 
 * program counter and the histroy for that PC for each Branch Predictor
 * entry.
*/
struct BPEntry{
    uint32_t PC = 0;
    uint8_t history = 0;
    bool valid = false;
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

        predictionMetadata currentPrediction;
        predictionMetadata nextPrediction;

        uint32_t nextPC = 0;
        uint8_t bpdDefault;
        uint32_t replacementIndex;
        
        //The Branch Predictor Table.
        std::vector<BPEntry> BPTable;

        void insert(uint32_t PC);
        BPEntry* lookup(uint32_t PC);
        bool predictTaken(uint8_t history);

    public:

        FetchStage(uint32_t bpSize, uint8_t bpdDefault);

        //the two fucntions that will write to the current and next instruction. 
        void rising_edge(Hart& h, Memory& m);
        void falling_edge(Hart& h);

        //These functions are for the branch predictor table
        bool getPrediction(uint32_t PC);
        void recordBranchOutcome(uint32_t PC, bool taken);

        void redirectNext(uint32_t target);
        
        const Instruction& getCurrent() const;
        const predictionMetadata& getCurrentPrediction() const;
};

