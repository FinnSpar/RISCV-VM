// Fetch implementation: instruction reads, prediction, and pending redirects.
#include "fetch.hpp"
#include "memorySystem.hpp"
#include "sign_extend.hpp"

#include <cstdint>


// Prepare the next instruction and predicted fetch address. The falling edge
// publishes these together, keeping the prediction matched to its instruction.
void fetchStage::rising_edge(Hart& h, MemorySystem& memsys){
    uint32_t currentPC = h.getPC();
    fetchedThisTick = false;

    //This checks the hart, and if it is parked, this creates a NOP and clears the next prediction
    if(h.isParked()){
        redirectNext(currentPC);
        return;
    }



    next = Instruction{};

    MemoryReply reply =  memsys.read(currentPC, 4, h, AccessKind::Fetch);

    //a fetch fault, the read could not finish
    if(reply.status != MemoryStatus::Complete){
        next.inst = 0x00000013;
        next.pc = current.pc; //the instruction that faulted
        next.fault = reply.fault;
        nextPrediction = predictionMetadata{}; // clearing the prediction
        return;
    }
    
    //if the reply did complete, carry on as normal.
    next.inst = reply.data;


    // Start with fall-through. Only conditional branches consult the table here;
    // JAL and JALR also keep this default prediction.
    nextPrediction = predictionMetadata{};
    nextPrediction.predictedTaken = false;
    nextPrediction.predictedNextPC = currentPC + 4;    
    next.pc = currentPC;

    nextPC = currentPC + 4;

    uint32_t opcode = next.inst & 0x7F;

    if (opcode == 0b1100011) {
        nextPrediction.predictedTaken = getPrediction(currentPC);
        // Reassemble the scattered B-type immediate bits. Bit 0 stays zero
        // because branch offsets are multiples of two bytes.
        uint32_t imm = (((next.inst >> 31) & 1) << 12) | (((next.inst >> 7) & 1) << 11) | (((next.inst >> 25) & 0x3F) << 5) | (((next.inst >> 8) & 0xF) << 1);
        uint32_t displacement = signExtend(imm, 12);  // 12 is the sign-bit index; this also handles backward branches.

        // Follow the same target recorded in the prediction metadata.
        if (nextPrediction.predictedTaken) {
            nextPC = currentPC + displacement;
            nextPrediction.predictedNextPC = nextPC;
        }
    }

    fetchedThisTick = true;
}


// Publish the prepared instruction and prediction, then advance or redirect PC.
void fetchStage::falling_edge(Hart& h){
    current = next;
    currentPrediction = nextPrediction;
    h.setPC(nextPC);

    if(fetchedThisTick == true){
        h.incrementInstret();
    }
}


// Expose the published instruction, not the pending rising-edge work.
const Instruction& fetchStage::getCurrent() const{
    return current;
}

// Assign an entry for a missing branch. The caller checks for an existing entry
// first; new and replacement entries both start with the default history.
void fetchStage::insert(uint32_t PC){
    if(BPTable.size() == 0){
        return;
    }
    // Use an unassigned slot before replacing any recorded branch.
    bool found = false;
    for(std::size_t i = 0; i < BPTable.size(); i++){
        if(BPTable[i].valid == false){
            BPTable[i].valid = true;
            BPTable[i].PC = PC;
            BPTable[i].history = bpdDefault;
            found = true;
            break;
        }
    }
    // Once full, rotate through the table in round-robin order.
    if(!found){
        BPTable[replacementIndex].PC = PC;
        BPTable[replacementIndex].history = bpdDefault;
        BPTable[replacementIndex].valid = true;
        replacementIndex = (replacementIndex + 1) % BPTable.size();
    }   
}


// Search by instruction address; unused slots cannot match, even at PC zero.
BPEntry* fetchStage::lookup(uint32_t PC){
    for(std::size_t i = 0; i < BPTable.size(); i++){
        if(PC == BPTable[i].PC && BPTable[i].valid == true){
            return &BPTable[i];
        }
    }
    return nullptr;
}

// Record a resolved branch outcome. The caller must supply the actual result,
// including when the prediction was correct; fetching alone does not update it.
void fetchStage::recordBranchOutcome(uint32_t PC, bool taken){
    if(BPTable.size() == 0){
        return;
    }

    BPEntry* entry = lookup(PC);

    if(entry == nullptr){
        insert(PC);
        entry = lookup(PC);

    }
    // Move the previous outcome into bit 1 and put the newest in bit 0.
    // Keep only those two bits; this is a shift history, not a counter.
    entry->history = ((entry->history << 1) | taken) & 0b11;
}

// Return not-taken when disabled, the default for an unseen branch, or the
// stored prediction. Looking up a prediction does not allocate an entry.
bool fetchStage::getPrediction(uint32_t PC){
    if(BPTable.size() == 0){
        return false;
    }

    BPEntry* entry = lookup(PC);

    if(entry == nullptr){
        return predictTaken(bpdDefault);
    }
    
    return predictTaken(entry->history);
}

// Use bit 1 (the older of the two stored outcomes) as the prediction.
bool fetchStage::predictTaken(uint8_t history){
    if((history & 0b10) != 0){
        return true;
    }else{
        return false;
    }
}


// Allocate initially invalid predictor entries and start replacement at slot 0.
fetchStage::fetchStage(uint32_t bpSize, uint8_t bpdD){
    BPTable.resize(bpSize);
    bpdDefault = bpdD;
    replacementIndex = 0;
    
}

// Expose the prediction belonging to the published instruction.
const predictionMetadata& fetchStage::getCurrentPrediction() const {
    return currentPrediction;
}

// Discard pending fetch work and stage a corrected PC for the falling edge.
// Call after rising_edge so its work cannot overwrite this redirect. This only
// clears fetch output; the caller must arrange any required decode squash too.
void fetchStage::redirectNext(uint32_t target) {
    next = Instruction{};
    next.inst = 0x00000013;  // NOP: addi x0, x0, 0 has no register effect.  

    nextPrediction = predictionMetadata{};
    nextPC = target;
}

void fetchStage::stall(uint32_t pc){
    next = current;
    nextPrediction = currentPrediction;
    nextPC = pc;
    fetchedThisTick = false;

}