#include "fetch.hpp"
#include "memoryStage.hpp"
#include "sign_extend.hpp"

#include <stdexcept>
#include <cstdint>



memoryStage::memoryStage(MemorySystem& m, Hart& h) : hart(h), memSys(m){
    current.inst = 0x00000013;
    next.inst = 0x00000013;
}

void memoryStage::rising_edge(const Instruction& I){ 
    next = I;

    // If there is an instruction that is falted, we do not want that going into memory.
    if(next.fault != ParkReason::None){
        return;
    }

    uint8_t opcode = (next.inst) & 0b1111111;
    bool isAtomic = false;
    if(opcode == 0x2F){
        isAtomic = true;
    }

    ///Pass through instructions. 
    if((next.memop == 0) && (!isAtomic)){
        return;
    }

    if(isAtomic){
        uint32_t funct5 = (next.inst >> 27) & 0x1F;
        MemoryReply reply = memSys.atomic(next.result, funct5, next.disp_strval, hart);
        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        next.result = reply.data;
        return; //We dont want to do the switch that follows this if there was an atomic opperation.
    }

    
    switch (next.memop){
    case 0b101:{ //SB
        MemoryReply reply = memSys.write(next.result, 1, next.disp_strval, hart);
        
        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }

        break;
    }
    case 0b110:{ //SH
        MemoryReply reply = memSys.write(next.result, 2, next.disp_strval, hart);

        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        break;
    }
    case 0b111:{ //SW
        MemoryReply reply = memSys.write(next.result, 4, next.disp_strval, hart);

        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        break;
    }
    case 0b001:{ //LB / LBU
        MemoryReply reply = memSys.read(next.result, 1, hart, AccessKind::Load);
        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        uint32_t data = reply.data;
        uint8_t funct3 = (next.inst >> 12) & 0b111;
        if(funct3 == 0b000){
            next.result = signExtend(data, 7);
        }else if(funct3 == 0b100){
            next.result = data & 0xFF;
        }else{
            throw std::runtime_error("Invalid load encoding in memory stage");
        }
        break;
    } 
    case 0b010:{ //LH / LHU
        MemoryReply reply = memSys.read(next.result, 2, hart, AccessKind::Load);
        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        uint32_t data = reply.data;
        uint8_t funct3 = (next.inst >> 12) & 0b111;
        if(funct3 == 0b001){
            next.result = signExtend(data, 15);
        }else if(funct3 == 0b101){
            next.result = data & 0xFFFF;
        }else{
            throw std::runtime_error("Invalid load encoding in memory stage");
        }
        break;
    }
    case 0b011: { // LW
        MemoryReply reply = memSys.read(next.result, 4, hart, AccessKind::Load);
        if(reply.status != MemoryStatus::Complete){
            next.fault = reply.fault; //This allows the controll step to act on and park the hart
            return;
        }
        next.result = reply.data;
        break;
    }
    default:
        throw std::runtime_error("Invalid memop in memory stage");
    }



}

void memoryStage::falling_edge(){
    current = next;
}

const Instruction& memoryStage::getCurrentMemory() const{
    return current;
}

// Once again, this only ever used by the controll step, to handle mispredictions. 
const Instruction& memoryStage::getNextMemory() const{
    return next;
}

