#include "decode.hpp"
#include "sign_extend.hpp"
#include "instruction_utils.hpp"
#include <optional>
#include <stdint.h>




void decodeStage::rising_edge(Hart& h, const Instruction& I, bool mEnabled, bool aEnabled, const predictionMetadata& prediction, const Instruction& memWb){
    Instruction clean;
    next = clean;
    InstType type = getInstType(I);
    next.pc = I.pc;
    next.inst = I.inst;
    next.fault = I.fault;

    nextPrediction = prediction;

    switch (type){
        case InstType::R: {
            next.rd = (I.inst & 0b1111'1000'0000) >> 7;
            
            uint8_t funct3 = (I.inst & 0b111'0000'0000'0000) >> 12;
            uint8_t rs1 = (I.inst & 0b1111'1000'0000'0000'0000) >> 15;
            uint8_t rs2 = (I.inst & 0b1'1111'0000'0000'0000'0000'0000) >> 20;
            uint8_t funct7 = (I.inst & 0b1111111'00000'00000'000'00000'0000000) >> 25;
            
            // New helper functions to make sure that writeback is not about to edit the read instruction. 
            next.left = decodeBypass(h, rs1, memWb);
            next.right = decodeBypass(h, rs2, memWb);
            auto alu = getRAluType(funct3, funct7, mEnabled);
            if(alu.has_value()){
                next.aluop = static_cast<uint8_t>(alu.value());
            }else{
                type = InstType::Illegal;
            }

            next.memop = 0;
            break;
        }
        case InstType::I: {
            uint8_t opcode = (I.inst & 0b111'1111);
            next.rd = (I.inst & 0b1111'1000'0000) >> 7;

            uint8_t funct3 = (I.inst & 0b111'0000'0000'0000) >> 12;
            uint8_t rs1 = (I.inst & 0b1111'1000'0000'0000'0000) >> 15;

            uint32_t i = (I.inst & 0b1111'1111'1111'0000'0000'0000'0000'0000) >> 20;
            uint32_t imm = signExtend(i, 11);
            next.left = decodeBypass(h, rs1, memWb);
            next.right = imm;
            uint8_t upper = i >> 5;

            switch (opcode){
                case 0b0010011:
                    next.memop = 0;

                    switch (funct3){
                        case 0b000:
                            next.aluop = static_cast<uint8_t>(AluOp::Add);
                            break;
                        case 0b010:
                            next.aluop = static_cast<uint8_t>(AluOp::Sub);
                            break;
                        case 0b011:
                            next.aluop = static_cast<uint8_t>(AluOp::Sub);
                            break;
                        case 0b100:
                            next.aluop = static_cast<uint8_t>(AluOp::Xor);
                            break;
                        case 0b110:
                            next.aluop = static_cast<uint8_t>(AluOp::Or);
                            break;
                        case 0b111:
                            next.aluop = static_cast<uint8_t>(AluOp::And);   
                            break;             
                        case 0b001:  
                            if((i & 0b111111100000) == 0){
                                next.aluop = static_cast<uint8_t>(AluOp::LeftShift);
                                next.right = i & 0b11111; 
                            }else{
                                type = InstType::Illegal;
                            }
                            break;
                        case 0b101:
                            if(upper == 0b0000000){
                                next.aluop = static_cast<uint8_t>(AluOp::RightShiftL);
                                next.right = i & 0b11111;
                            }else if(upper == 0b0100000){
                                next.aluop = static_cast<uint8_t>(AluOp::RightShiftA);
                                next.right = i & 0b11111;
                            }else{
                                type = InstType::Illegal;
                            }
                            break;
                        default:
                            type = InstType::Illegal;
                            break;
                    }
                    break;
                case 0b0000011:
                    next.aluop = static_cast<uint8_t>(AluOp::Add);

                    switch (funct3){
                        case 0b000:
                            next.memop = 0b001;
                            break;
                        case 0b001:
                            next.memop = 0b010;
                            break;
                        case 0b010:
                            next.memop = 0b011;
                            break;
                        case 0b100:
                            next.memop = 0b001;
                            break;
                        case 0b101:
                            next.memop = 0b010;
                            break;
                        default:
                            type = InstType::Illegal;
                            break;
                    }
                    break;

                case 0b1100111:

                    if(funct3 != 0b000){
                        type = InstType::Illegal;
                    }else{
                        next.aluop = static_cast<uint8_t>(AluOp::Add);
                        next.memop = 0;
                    }
                    break;

                case 0b1110011: // The SYSTEM Case
                    if(funct3 == 0){
                        if((funct3 == 0b000) && (rs1 == 0) && (next.rd ==0) && (i == 0)){ // Accepts ecall
                            next.memop = 0;
                        }else if (I.inst == 0x10500073){ //WFI
                            next.inst = 0x00000013; 
                            next.rd = 0;
                        }else if((I.inst >> 25) == 0b001001 && next.rd == 0){ // sfence.vma
                            next.memop = 0;
                        }else {
                            type = InstType::Illegal;
                        }
                    }else if(funct3 == 0b100){ // Reserved
                        type = InstType::Illegal;

                    }else{ // A CSR instruction
                        bool writes = (funct3 == 0b001 || funct3 == 0b101) || (rs1 != 0); //This checks, "will this instruction change the CSR"
                        if(!Hart::validCSR(i)){
                            type = InstType::Illegal;
                        }else if(writes && Hart::readOnlyCSR(i)){
                            type = InstType::Illegal;
                        }else{
                            next.memop = 0;
                        }
                    }
                    break;

                default:
                    type = InstType::Illegal;
            }
            break;
        }
        case InstType::S: {
            uint8_t rs1 = (I.inst & 0b1111'1000'0000'0000'0000) >> 15;
            uint8_t rs2 = (I.inst & 0b1'1111'0000'0000'0000'0000'0000) >> 20;
            uint8_t funct3 = (I.inst & 0b111'0000'0000'0000) >> 12;

            uint8_t upper = (I.inst >> 25) & 0b1111111;
            uint8_t lower = (I.inst >> 7)  & 0b11111;
            uint32_t imm = (upper << 5) | lower;

            uint32_t imm32 = signExtend(imm, 11);

            next.left = decodeBypass(h, rs1, memWb);
            next.right = imm32;
            next.disp_strval = decodeBypass(h, rs2, memWb);
            next.rd = 0;
            next.aluop = static_cast<uint8_t>(AluOp::Add);

            switch (funct3){
                case 0b000:
                    next.memop = 0b101;
                    break;
                case 0b001:
                    next.memop = 0b110;
                    break;
                case 0b010:
                    next.memop = 0b111;
                    break;
                default:
                    type = InstType::Illegal;
                    break;      
            }
            break;
        }
        case InstType::U: {
            uint8_t opcode = (I.inst & 0b1111111);
            uint8_t rd = (I.inst & 0b111110000000) >> 7;

            uint32_t imm = (I.inst & 0xFFFFF000);
            
            next.rd = rd;
            

            switch (opcode){
            case 0b0110111:
                next.left = 0;
                next.right = imm;
                next.memop = 0;
                next.aluop = static_cast<uint8_t>(AluOp::Add);
                break;

            case 0b0010111:
                next.left = I.pc;
                next.right = imm;
                next.memop = 0;
                next.aluop = static_cast<uint8_t>(AluOp::Add);
                break;

            default:
                type = InstType::Illegal;
                break;
            }

            break;
        }
        case InstType::B: {
            uint8_t rs1 = (I.inst & 0b1111'1000'0000'0000'0000) >> 15;
            uint8_t rs2 = (I.inst & 0b1'1111'0000'0000'0000'0000'0000) >> 20;
            uint8_t funct3 = (I.inst & 0b111'0000'0000'0000) >> 12;

            uint8_t bit12   = (I.inst >> 31) & 0b1;
            uint8_t bit11   = (I.inst >> 7)  & 0b1;
            uint8_t bits10_5 = (I.inst >> 25) & 0b111111;
            uint8_t bits4_1  = (I.inst >> 8)  & 0b1111;

            uint32_t imm =
                (bit12 << 12)
            | (bit11 << 11)
            | (bits10_5 << 5)
            | (bits4_1 << 1);

            uint32_t imm32 = signExtend(imm, 12);

            next.left = decodeBypass(h, rs1, memWb);
            next.right = decodeBypass(h, rs2, memWb);
            next.disp_strval = imm32;
            next.rd = 0;
            next.memop = 0;
            next.aluop = static_cast<uint8_t>(AluOp::Sub);

            switch (funct3){
                case 0b000:
                case 0b001:
                case 0b100:
                case 0b101:
                case 0b110:
                case 0b111:
                    break;
                default:
                    type = InstType::Illegal;
            }

            break;
        }
        case InstType::J: {
            uint8_t rd = (I.inst & 0b1111'1000'0000) >> 7;
            uint8_t opcode = (I.inst & 0b111'1111);
            uint8_t bit20   = (I.inst >> 31) & 0b1;
            uint16_t bits10_1   = (I.inst >> 21)  & 0b1111111111;
            uint8_t bit11 = (I.inst >> 20) & 0b1;
            uint8_t bits19_12  = (I.inst >> 12)  & 0b11111111;

            uint32_t imm =
                (bit20 << 20)
            | (bits19_12 << 12)
            | (bit11 << 11)
            | (bits10_1 << 1);

            uint32_t imm32 = signExtend(imm, 20);

            next.rd = rd;
            next.memop = 0;

            next.pc =  I.pc;

            switch (opcode){
                case 0b1101111:
                    next.disp_strval = imm32;
                    break;
            
                default:
                    type = InstType::Illegal;
                    break;                    
            }
            break;
        }
        case InstType::AMO: {
            if(!aEnabled){
                type = InstType::Illegal;
                break;
            }

            uint8_t funct5 = (I.inst >> 27) & 0b11111;
            //uint8_t aq = (I.inst >> 26) & 0b1;
            //uint8_t rl = (I.inst >> 25) & 0b1;
            uint8_t rs2 = (I.inst >> 20) & 0b11111;
            uint8_t rs1 = (I.inst >> 15) & 0b11111;
            uint8_t funct3 = (I.inst >> 12) & 0b111;
            uint8_t rd = (I.inst >> 7)  & 0b11111;
        
            if(funct3 != 0b010){
                type = InstType::Illegal;
                break;
            }
            next.rd = rd;
            next.left = decodeBypass(h, rs1, memWb);
            next.disp_strval = decodeBypass(h, rs2, memWb);

            switch(funct5){
                case 0b00010:
                    if(rs2 != 0){
                        type = InstType::Illegal;
                        break;
                    }
                    break;
                case 0b00011:  
                case 0b00001:
                case 0b00000:
                case 0b00100:
                case 0b01100:
                case 0b01000:
                case 0b10000:
                case 0b10100:
                case 0b11000:
                case 0b11100:
                    break;
                default:
                    type = InstType::Illegal;
            }
            break;
        }
        default:
            type = InstType::Illegal;
    }

    
    if(type == InstType::Illegal){
        next = clean;
        next.inst = 0x00000013;
        next.fault = IllegalInstruction;
        next.pc = I.pc;
    }

}





InstType decodeStage::getInstType(const Instruction& I){
    uint32_t opcode = I.inst & 0b111'1111;
    switch(opcode){
        //Load Type
        case 0b00'000'11:
        //JALR Type
        case 0b11'001'11:
        //OP-IMM Type
        case 0b00'100'11:
        //SYSTEM Type
        case 0b11'100'11:
            return InstType::I;
        //Store Type
        case 0b01'000'11:
            return InstType::S;
        //BRANCH Type
        case 0b11'000'11:
            return InstType::B;
        //JAL Type
        case 0b11'011'11:
            return InstType::J;
        //OP Type
        case 0b01'100'11:
            return InstType::R;
        //AUIPC Type
        case 0b00'101'11:
        //LUI Type
        case 0b01'101'11:
            return InstType::U;
        //AMO Case
        case 0b01'011'11:
            return InstType::AMO;
        default:
            return InstType::Illegal;
    }
}

std::optional<AluOp> decodeStage::getRAluType(uint8_t funct3, uint8_t funct7, bool mEnabled){
    switch (funct3){
        case 0b000:
            switch (funct7){
                case 0b0000000:
                    return AluOp::Add;
                case 0b0100000:
                    return AluOp::Sub;
                case 0b0000001:
                    if(mEnabled){
                        return AluOp::Mul;
                    }else{
                        return std::nullopt;
                    }
                default:
                    return std::nullopt;
            }
        case 0b001:
            if(funct7 == 0b0000000){
                return AluOp::LeftShift;
            }else{
                return std::nullopt;
            }
        case 0b010:
        case 0b011:
            if(funct7 == 0b0000000){
                return AluOp::Sub;
            }else{
                return std::nullopt;
            }
        case 0b100:
            switch (funct7){
                case 0b0000000:
                    return AluOp::Xor;
                case 0b0000001:
                    if(mEnabled){
                        return AluOp::Div;
                    }else{
                        return std::nullopt;
                    }
                default:
                    return std::nullopt;
            }
        case 0b101:
            switch (funct7){
                case 0b0000000:
                    return AluOp::RightShiftL;
                case 0b0100000:
                    return AluOp::RightShiftA;
                case 0b0000001:
                    if(mEnabled){
                        return AluOp::DivU;
                    }else{
                        return std::nullopt;
                    }
                default:
                    return std::nullopt;
            }
        case 0b110:
            switch (funct7){
                case 0b0000000:
                    return AluOp::Or;
                case 0b0000001:
                    if(mEnabled){
                        return AluOp::Rem;
                    }else{
                        return std::nullopt;
                    }
                default:
                    return std::nullopt;
            }
        case 0b111:
            switch (funct7){
                case 0b0000000:
                    return AluOp::And;
                case 0b0000001:
                    if(mEnabled){
                        return AluOp::RemU;
                    }else{
                        return std::nullopt;
                    }
                default:
                    return std::nullopt;
            }
        default:
            return std::nullopt;
    }

}

void decodeStage::falling_edge(){
    current = next;
    currentPrediction = nextPrediction;
}

const Instruction& decodeStage::getCurrentDecode() const{
    return current;
}

const predictionMetadata& decodeStage::getCurrentPrediction() const {
    return currentPrediction;
}

//Creating a bubble in the next instruction. This is due to a misprediction. 
void decodeStage::squashNext(){
    Instruction temp;
    temp.inst = 0x00000013;
    next = temp;
}

// Reads register index the way the program expects it to read, accounting for one write that's still in flight
// closes the gap where a producer three instructions ahead writes the register file on the same tick decode reads it. 
// Execute's two forwarding paths can't cover this, because by the time the consumer reaches execute, the producer has left the pipeline.
uint32_t decodeStage::decodeBypass(Hart& hart, uint32_t registerNumber, const Instruction& memWb){
    // writesRegister(memWb): stores and branches have an rd field that isn't a real destination. 
    // rd != 0: x0 is always zero. An instruction "writing" x0 (like a NOP) must never supply a value.
    // rd == index: it only matters if the in-flight write is to the register being read.
    if(writesRegister(memWb) && memWb.rd != 0 && memWb.rd == registerNumber){
        return memWb.result;
    }else{
        return hart.readRegister(registerNumber);
    }
}
