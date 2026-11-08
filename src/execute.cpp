#include "execute.hpp"
#include "decode.hpp"
#include <stdint.h>


void executeStage::rising_edge(Hart& h, const Instruction& I){
    next = I;
    int32_t signedLeft ;
    int32_t signedRight;
    switch (static_cast<AluOp>(next.aluop)){
    case AluOp::Add:
        next.result = next.left + next.right;
        break;
    
    case AluOp::Sub:
        next.result = next.left - next.right;
        break;
    

    case AluOp::Mul:
        next.result = next.left * next.right;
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
            uint64_t r = signedLeft / signedRight;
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

    default:
        break;

    }
}

void executeStage::falling_edge(){
    current = next;
}

const Instruction& executeStage::getCurrentExecute() const{
    return current;
}