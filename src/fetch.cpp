#include "fetch.hpp"
#include "memory.hpp"
#include "sign_extend.hpp"

#include <cstdint>

/* This is the rising edge of the clock cycle. It goes to the program counter 
 * and reads four byes. It then increases the program counter by four. this is done
 * once per clock cycle. It also increments the Instret counter. 
*/
void FetchStage::rising_edge(Hart& h, Memory& m){
    uint32_t currentPC = h.getPC();

    next.inst = m.read(currentPC, 4);

    nextPrediction = predictionMetadata{};
    nextPrediction.predictedTaken = false;
    nextPrediction.predictedNextPC = currentPC + 4;    
    next.pc = currentPC;

    nextPC = currentPC + 4;

    uint32_t opcode = next.inst & 0x7F;

    if (opcode == 0b1100011) {
        nextPrediction.predictedTaken = getPrediction(currentPC);
        uint32_t imm = (((next.inst >> 31) & 1) << 12) | (((next.inst >> 7) & 1) << 11) | (((next.inst >> 25) & 0x3F) << 5) | (((next.inst >> 8) & 0xF) << 1);
        uint32_t displacement = signExtend(imm, 12);

        if (nextPrediction.predictedTaken) {
            nextPC = currentPC + displacement;
            nextPrediction.predictedNextPC = nextPC;
        }
    }

    h.incrementInstret();
}

/* Called durring the falling edge. Writes/ updates the instruction object
 * for the next stage of the pipeline. 
*/
void FetchStage::falling_edge(Hart& h){
    current = next;
    currentPrediction = nextPrediction;
    h.setPC(nextPC);
}

//Returns the current Instruction Object.
const Instruction& FetchStage::getCurrent() const{
    return current;
}

void FetchStage::insert(uint32_t PC){
    if(BPTable.size() == 0){
        return;
    }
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
    if(!found){
        BPTable[replacementIndex].PC = PC;
        BPTable[replacementIndex].history = bpdDefault;
        BPTable[replacementIndex].valid = true;
        replacementIndex = (replacementIndex + 1) % BPTable.size();
    }   
}


BPEntry* FetchStage::lookup(uint32_t PC){
    for(std::size_t i = 0; i < BPTable.size(); i++){
        if(PC == BPTable[i].PC && BPTable[i].valid == true){
            return &BPTable[i];
        }
    }
    return nullptr;
}

void FetchStage::recordBranchOutcome(uint32_t PC, bool taken){
    if(BPTable.size() == 0){
        return;
    }

    BPEntry* entry = lookup(PC);

    if(entry == nullptr){
        insert(PC);
        entry = lookup(PC);

    }
    entry->history = ((entry->history << 1) | taken) & 0b11;
}

bool FetchStage::getPrediction(uint32_t PC){
    if(BPTable.size() == 0){
        return false;
    }

    BPEntry* entry = lookup(PC);

    if(entry == nullptr){
        return predictTaken(bpdDefault);
    }
    
    return predictTaken(entry->history);
}

bool FetchStage::predictTaken(uint8_t history){
    if((history & 0b10) != 0){
        return true;
    }else{
        return false;
    }
}

/* A constructor for the fetch stage object that determines the size of the 
*/
FetchStage::FetchStage(uint32_t bpSize, uint8_t bpdD){
    BPTable.resize(bpSize);
    bpdDefault = bpdD;
    replacementIndex = 0;
    
}

const predictionMetadata& FetchStage::getCurrentPrediction() const {
    return currentPrediction;
}

void FetchStage::redirectNext(uint32_t target) {
    next = Instruction{};
    next.inst = 0x00000013;  // NOP: addi x0, x0, 0

    nextPrediction = predictionMetadata{};
    nextPC = target;
}