#include "decode.hpp"
#include "sign_extend.hpp"

#include <optional>




void decodeStage::rising_edge(Hart& h, const Instruction& I, bool mEnabled, bool aEnabled){
    InstType type = getInstType(I);
        next.pc = I.pc;
        next.inst = I.inst;

        switch (type){
        case InstType::R: {
            next.rd = (I.inst & 0b1111'1000'0000) >> 7;
            
            uint8_t funct3 = (I.inst & 0b111'0000'0000'0000) >> 12;
            uint8_t rs1 = (I.inst & 0b1111'1000'0000'0000'0000) >> 15;
            uint8_t rs2 = (I.inst & 0b1'1111'0000'0000'0000'0000'0000) >> 20;
            uint8_t funct7 = (I.inst & 0b1111111'00000'00000'000'00000'0000000) >> 25;
            
            next.left = h.readRegister(rs1);
            next.right = h.readRegister(rs2);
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
            next.left = h.readRegister(rs1);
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

                case 0b00000:
                    next.aluop = static_cast<uint8_t>(AluOp::Add);
                    switch (funct3){
                    case 0b000:
                        
                        break;
                    
                    default:
                        break;
                    }
                }
            default:
                break;
            }
        
        default:
            break;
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

/*
const Instruction& decodeStage::getCurrentDecode(){
    
}
*/
