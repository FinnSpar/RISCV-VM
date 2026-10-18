#include "fetch.hpp"
#include "memory.hpp"

#include <cstdint>

/* This is the rising edge of the clock cycle. It goes to the program counter 
 * and reads four byes. It then increases the program counter by four. this is done
 * once per clock cycle. It also increments the Instret counter. 
*/
void FetchStage::rising_edge(Hart& h, Memory& m){
    next.inst = m.read(h.getPC(), 4);
    nextPC = h.getPC() + 4;

    h.incrementInstret();
}

/* Called durring the falling edge. Writes/ updates the instruction object
 * for the next stage of the pipeline. 
*/
void FetchStage::falling_edge(Hart& h){
    current = next;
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
    for(size_t i = 0; i < BPTable.size(); i++){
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
    for(size_t i = 0; i < BPTable.size(); i++){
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

void FetchStage::getPrediction(uint32_t PC){
    
}

/* A constructor for the fetch stage object that determines the size of the 
*/
FetchStage::FetchStage(uint32_t bpSize, uint32_t bpdD){
    BPTable.resize(bpSize);
    bpdDefault = bpdD;
    replacementIndex = 0;
}

