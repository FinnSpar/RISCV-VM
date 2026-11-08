#include "execute.hpp"
#include "decode.hpp"
#include <stdint.h>


void executeStage::rising_edge(const Instruction& I){
    next = I;

    bool N = false;
    bool Z = false;
    bool C = false;
    bool V = false;

    int32_t signedLeft ;
    int32_t signedRight;
    uint64_t tempResult;
    switch (static_cast<AluOp>(next.aluop)){
    case AluOp::Add:
        tempResult = static_cast<uint64_t>(next.left) + static_cast<uint64_t>(next.right);
        next.result = static_cast<uint32_t>(tempResult);

        N = (next.result >> 31) & 1;
        Z = (next.result == 0);
        C = ((tempResult >> 32) & 1) != 0;
        V = ((~(next.left ^ next.right) & (next.left ^ next.result)) >> 31) & 1;
        break;
    
    case AluOp::Sub:
        tempResult = static_cast<uint64_t>(next.left) + static_cast<uint64_t>(~next.right) + 1;       
        next.result = static_cast<uint32_t>(tempResult);
        
        N = (next.result >> 31) & 1;
        Z = (next.result == 0);
        C = ((tempResult >> 32) & 1) != 0;
        V = (((next.left ^ next.right) & (next.left ^ next.result)) >> 31) & 1;        
        break;
    

    case AluOp::Mul:
        tempResult = next.left * next.right;
        next.result = static_cast<uint32_t>(tempResult);
        break;

    case AluOp::Div:
        signedLeft = int32_t(next.left);
        signedRight = int32_t(next.right);
        if(signedRight == 0){
            next.result = 0xFFFFFFFF;
            break;
        }else if(signedLeft == INT32_MIN && signedRight == -1){
            next.result = INT32_MIN;
            break;
        }else{
            int64_t r = signedLeft / signedRight;
            next.result = static_cast<uint32_t>(r);
            break;
        }

    case AluOp::DivU:
        if(next.right == 0){
            next.result = 0xFFFFFFFF;
            break;
        }else{
            uint64_t r = next.left / next.right;
            next.result = static_cast<uint32_t>(r);
            break;
        }

    case AluOp::Rem:
        signedLeft = int32_t(next.left);
        signedRight = int32_t(next.right);
        if(signedRight == 0){
            next.result =  next.left;
            break;
        }else if(signedLeft == INT32_MIN && signedRight == -1){
            next.result = 0;
            break;
        }else{
            next.result = signedLeft % signedRight;
            break;  
        }

    case AluOp::RemU:
        if(next.right == 0){
            next.result = next.left;
        }else{
            next.result = next.left % next.right;
        }
        break;

    case AluOp::LeftShift:
        next.result = next.left << (next.right & 0b11111);
        break;
        
    case AluOp::RightShiftL:
        next.result = next.left >> (next.right & 0b11111);
        break;

    case AluOp::RightShiftA:{
        int32_t shift = int32_t(next.left);
        next.result = shift >> (next.right & 0b11111); 
        break;
    }

    case AluOp::Or:
        next.result = next.left | next.right;
        break;

    case AluOp::And:
        next.result = next.left & next.right;
        break;
    
    case AluOp::Xor:
        next.result = next.left ^ next.right;
        break;

    default:
        break;
    }

    uint32_t opcode = next.inst & 0b1111111;
    uint32_t funct3 = (next.inst >> 12) & 0b111;
    bool branchTaken = false;

    if (static_cast<AluOp>(next.aluop) == AluOp::Sub && (opcode == 0b0110011 || opcode == 0b0010011) ){

        if (funct3 == 0b010) {
            next.result = (N != V);
        }

        if (funct3 == 0b011) {
            next.result =  (C == 0);
        }
    }else if(static_cast<AluOp>(next.aluop) == AluOp::Sub && opcode == 0b1100011){
        switch (funct3){
        case 0b000:
            branchTaken = (Z == 1);
            break;
        case 0b001:
            branchTaken = (Z == 0);
            break;
        case 0b100:
            branchTaken = (N != V);
            break;
        case 0b101:
            branchTaken = (N == V);
            break;
        case 0b110:
            branchTaken = (C == 0);
            break;
        case 0b111:
            branchTaken = (C == 1);
            break;
        default:
            break;
        }
    }

    uint32_t actualNextPC = 0;
    if(branchTaken){
        actualNextPC = next.pc +  next.disp_strval;
    }else{
        actualNextPC = next.pc + 4;
    }

}

void executeStage::falling_edge(){
    current = next;
}

const Instruction& executeStage::getCurrentExecute() const{
    return current;
}