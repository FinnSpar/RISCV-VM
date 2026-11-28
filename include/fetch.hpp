// Fetch stage declarations and the instruction data shared by pipeline stages.
#include "hart.hpp"
#include "memory.hpp"
#include "memorySystem.hpp"

#include <cstdint>
#include <vector>

#pragma once



// Carries one instruction through the pipeline. Fetch sets inst and pc; later
// stages fill in the operands, operation controls, and result.
struct Instruction{
    public:

    uint32_t inst = 0x00000013;  // Raw 32-bit instruction encoding. Default as a NOP to prevet early hart parking
    uint32_t pc = 0;  // Address of this instruction, not the next fetch address.
    uint32_t left = 0;  // Left execution operand.
    uint32_t right = 0;  // Right execution operand, such as a register value or immediate.
    uint32_t result = 0;  // Value produced by execution or a later memory read.
    uint32_t disp_strval = 0;  // Branch/JAL displacement or store/atomic data, depending on the instruction.
    
    uint8_t rd = 0;  // Destination register index.
    uint8_t memop = 0;  // Decoded memory operation control.
    uint8_t aluop = 0;  // Decoded ALU operation control.

    //The instruction carries with it whether it is parked or not and why.
    ParkReason fault = ParkReason::None;
};

// Travels alongside its instruction so execute can compare the prediction
// with the resolved outcome. predictedNextPC includes the fall-through case.
struct predictionMetadata{
    bool predictedTaken = false;
    uint32_t predictedNextPC = 0;
};


// Predictor entry keyed by a branch instruction address. The low two history
// bits hold outcomes: bit 0 is newest, bit 1 is older (1 = taken).
struct BPEntry{
    uint32_t PC = 0;
    uint8_t history = 0;
    bool valid = false;  // Whether this slot contains an assigned branch address.
};



// Prepares fetch output on the rising edge and publishes it on the falling
// edge. Decode reads current while fetch prepares next for the following cycle.
struct fetchStage{
    private:
        // Published output and pending output; predictions use the same timing.
        Instruction current;
        Instruction next;

        predictionMetadata currentPrediction;
        predictionMetadata nextPrediction;

        uint32_t nextPC = 0;  // PC to commit on the falling edge.
        uint8_t bpdDefault;  // Initial history used for branches without an entry.
        uint32_t replacementIndex;  // Next slot to replace when the table is full.
        
        // For use in rising edge if there is a stall.
        bool fetchedThisTick;
        
        // A zero-length table disables prediction and outcome recording.
        std::vector<BPEntry> BPTable;

        // Assign a free slot, or replace a slot in round-robin order.
        void insert(uint32_t PC);
        // Return the matching valid entry, or nullptr if none exists.
        BPEntry* lookup(uint32_t PC);
        // Predict from bit 1 of the history, rather than a saturating counter.
        bool predictTaken(uint8_t history);

    public:

        // Set the table capacity and default branch history.
        fetchStage(uint32_t bpSize, uint8_t bpdDefault);

        
        // Fetch and prepare a prediction without publishing output or changing PC.
        void rising_edge(Hart& h, MemorySystem& msys);
        // Publish the pending instruction/prediction and commit the pending PC.
        void falling_edge(Hart& h);

        
        // Read a prediction; missing entries use the default without insertion.
        bool getPrediction(uint32_t PC);
        // Record an actual resolved outcome, creating an entry if needed.
        void recordBranchOutcome(uint32_t PC, bool taken);

        // Replace pending fetch work with a NOP and prepare a corrected PC.
        // Call after rising-edge work and before falling_edge commits it.
        void redirectNext(uint32_t target);

        // For use in stalling the pipeline.
        void stall(uint32_t pc);
        
        // Read the published instruction and its matching prediction.
        const Instruction& getCurrent() const;
        const predictionMetadata& getCurrentPrediction() const;
};

