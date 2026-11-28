#pragma once

#include "fetch.hpp"
#include <optional>
enum class InstType {
    R,
    I,
    S,
    B,
    U,
    J,
    AMO,
    Illegal
};

enum AluOp {
    Add,         // Signed addition
    Sub,         // Signed subtraction (or comparison for BRANCH)
    Mul,         // Signed multiplication
    Div,         // Signed division
    DivU,        // Unsigned division
    Rem,         // Signed remainder
    RemU,        // Unsigned remainder (modulo)
    LeftShift,   // Logical left shift
    RightShiftA, // Arithmetic right shift
    RightShiftL, // Logical right shift
    Or,          // Bitwise inclusive OR
    Xor,         // Bitwise exclusive OR
    And,         // Bitwise AND
};

struct decodeStage{
    private:
        Instruction current;
        Instruction next;

        predictionMetadata currentPrediction;
        predictionMetadata nextPrediction;


        InstType getInstType(const Instruction& I);
        std::optional<AluOp> getRAluType(uint8_t funct3, uint8_t funct7, bool mmuEnabled);

    public:

        /// @brief 
        /// @param h 
        /// @param I 
        /// @param mEnabled 
        /// @param aEnabled 
        /// @param prediction 
        /// @param memWb for use in decode bypass
        void rising_edge(Hart& h, const Instruction& I, bool mEnabled, bool aEnabled, const predictionMetadata& prediction, const Instruction& memWb);
        void falling_edge();

        
        const predictionMetadata& getCurrentPrediction() const;
        const Instruction& getCurrentDecode() const;

        //Used if the machine has a misprediction, and this creates nops in the decode and execute stages. 
        void squashNext();

        uint32_t decodeBypass(Hart& hart, uint32_t registerNumber, const Instruction& memWb);
};
