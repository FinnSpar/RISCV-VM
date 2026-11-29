#include "instruction_utils.hpp"

uint8_t getRs1(const Instruction & I) {
    return (I.inst >> 15) & 0x1F;
}

uint8_t getRs2(const Instruction& I) {
    return (I.inst >> 20) & 0x1F;
}


bool usesRs1(const Instruction& I) {
    uint8_t opcode = I.inst & 0x7F;

    switch (opcode) {
        case 0b0110011:  // Register arithmetic
        case 0b0010011:  // Immediate arithmetic
        case 0b0000011:  // Load
        case 0b0100011:  // Store
        case 0b1100011:  // Branch
        case 0b1100111:  // JALR
        case 0b0101111:  // Atomic instructions
            return true;

        case 0b1110011: {  // SYSTEM register-source CSR instructions
            uint8_t funct3 = (I.inst >> 12) & 0x7;

            return funct3 == 0b001 ||  // CSRRW
                   funct3 == 0b010 ||  // CSRRS
                   funct3 == 0b011;    // CSRRC
        }

        default:
            return false;
    }
}

bool usesRs2(const Instruction& I) {
    uint8_t opcode = I.inst & 0x7F;

    switch (opcode) {
        case 0b0110011:  // Register arithmetic
        case 0b0100011:  // Store
        case 0b1100011:  // Branch
            return true;

        case 0b0101111: {  // Atomic instructions
            uint8_t funct5 = (I.inst >> 27) & 0x1F;

            return funct5 != 0b00010;  // LR does not read rs2
        }

        default:
            return false;
    }
}

bool writesRegister(const Instruction& I) {
    uint8_t opcode = I.inst & 0x7F;

    switch (opcode) {
        case 0b0110011:  // Register arithmetic
        case 0b0010011:  // Immediate arithmetic
        case 0b0000011:  // Load
        case 0b0110111:  // LUI
        case 0b0010111:  // AUIPC
        case 0b1101111:  // JAL
        case 0b1100111:  // JALR
        case 0b0101111:  // Atomic instructions
            return true;

        case 0b1110011: {  // CSR instructions
            uint8_t funct3 = (I.inst >> 12) & 0x7;

            return funct3 == 0b001 ||  // CSRRW
                   funct3 == 0b010 ||  // CSRRS
                   funct3 == 0b011 ||  // CSRRC
                   funct3 == 0b101 ||  // CSRRWI
                   funct3 == 0b110 ||  // CSRRSI
                   funct3 == 0b111;    // CSRRCI
        }

        default:
            return false;
    }
}

//This helper checks to see of the instruction is a system instruciton, if it is, it needs to hold the pipeline.
bool isSysInst(const Instruction& I){
    // Checks to see if it is a system call, if not, then return false.
    if((I.inst & 0x7F) == 0x73){
        return true;
    }else{
        return false;
    }
}

bool resultReadyAfterExecute(const Instruction& I) {
    uint8_t opcode = I.inst & 0x7F;

    switch (opcode) {
        case 0b0110011:  // Register arithmetic
        case 0b0010011:  // Immediate arithmetic
        case 0b0110111:  // LUI
        case 0b0010111:  // AUIPC
        case 0b1101111:  // JAL
        case 0b1100111:  // JALR
            return true;

        default:
            return false;
    }
}

bool hasLoadUseHazard(const Instruction& executing, const Instruction& decoding) {
    bool isLoad = (executing.memop >= 0b001 && executing.memop <= 0b011) || (executing.inst & 0x7f) == 0x2f;

    if (!isLoad || !writesRegister(executing) || executing.rd == 0) {
        return false;
    }

    bool rs1Match = usesRs1(decoding) && getRs1(decoding) == executing.rd;
    bool rs2Match = usesRs2(decoding) && getRs2(decoding) == executing.rd;

    return rs1Match || rs2Match;
}