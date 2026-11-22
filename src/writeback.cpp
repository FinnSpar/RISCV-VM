#include "writeback.hpp"


writeBackStage::writeBackStage(Hart& h) : hart(h){}

void writeBackStage::rising_edge(const Instruction& I){
    next = I;
}

void writeBackStage::falling_edge(){
    if(next.rd != 0){
        hart.writeRegister(next.rd, next.result);
    }
}  