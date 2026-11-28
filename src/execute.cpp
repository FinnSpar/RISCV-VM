// Execute stage: operand forwarding, ALU operations, and branch/jump resolution.
#include "execute.hpp"
#include "decode.hpp"
#include "instruction_utils.hpp"

#include <stdexcept>


/*
 * Prepares the execution result for the decoded instruction I. First, forwarding
 * replaces stale source operands with results from older instructions in exMem
 * or memWb. The ALU then performs the decoded operation, and comparisons use its
 * subtraction flags to determine a set-less-than result or a branch outcome.
 * Branches and jumps also calculate the actual next instruction address and
 * compare it with the fetch prediction that traveled alongside I.
 *
 * I, exMem, and memWb must describe the stable pipeline state for this cycle.
 * exMem is the newer producer and takes priority over memWb. A consumer of an
 * unavailable exMem result must already have been stalled before reaching here;
 * otherwise, this function throws rather than using an older register value.
 *
 * Results are prepared in next; current stays unchanged until falling_edge().
 * A returned address requests a redirect, while std::nullopt means no recovery
 * is needed. The caller must handle squashing, PC redirection, and predictor
 * updates separately. This function does not write registers or access memory.
 */
std::optional<uint32_t> executeStage::rising_edge(const Instruction& I, const Instruction& memWb, const predictionMetadata& prediction){        
    next = I;

    // Only instructions that write a nonzero destination can supply a value.
    // Some producers, such as loads, do not have a usable result after execute.
    bool exMemWrites = writesRegister(current) && current.rd != 0;
    bool memWbWrites =writesRegister(memWb) && memWb.rd != 0;
    bool exMemReady = resultReadyAfterExecute(current);

    // Forward rs1 only when the instruction uses it. Preserve decoded operands
    // otherwise; they may contain a PC or immediate rather than a register value.
    if (usesRs1(I)) {
        uint8_t rs1 = getRs1(I);

        // x0 always reads as zero. If both older stages write rs1, use exMem
        // because it holds the most recent write in program order.
        if (rs1 == 0) {
            next.left = 0;
        } else if (exMemWrites && current.rd == rs1) {
            if (!exMemReady) {
                throw std::logic_error(
                    "Dependent instruction reached execute before result was ready"
                );
            }

            next.left = current.result;
        } else if (memWbWrites && memWb.rd == rs1) {
            next.left = memWb.result;
        }
    }

    // Apply the same forwarding priority to rs2 when it is a source register.
    if (usesRs2(I)) {
        uint8_t rs2 = getRs2(I);
        uint8_t opcode = I.inst & 0x7F;

        bool isStoreOrAtomic = opcode == 0b0100011 || opcode == 0b0101111;

        // Store/atomic data lives in disp_strval; right must keep its decoded
        // role. Other rs2 users keep their second operand in right.
        uint32_t& operand = isStoreOrAtomic ? next.disp_strval : next.right;

        if (rs2 == 0) {
            operand = 0;
        } else if (exMemWrites && current.rd == rs2) {
            if (!exMemReady) {
                throw std::logic_error("Dependent instruction reached execute before result was ready ()");
            }

            operand = current.result;
        } else if (memWbWrites && memWb.rd == rs2) {
            operand = memWb.result;
        }
    }

    // Temporary flags for this instruction, not persistent architectural flags:
    // N = negative result, Z = zero, C = carry-out, V = signed overflow.
    // For subtraction, C = 1 means no unsigned borrow was needed.
    bool N = false;
    bool Z = false;
    bool C = false;
    bool V = false;

    int32_t signedLeft ;
    int32_t signedRight;
    uint64_t tempResult;
    // Decode selects the ALU operation. ADD also computes load/store addresses;
    // the memory access itself belongs to a later stage.
    switch (static_cast<AluOp>(next.aluop)){
    // Keep bit 32 in the wide sum for carry, but store only the 32-bit result.
    // Signed addition overflows when equal-sign operands give an opposite sign.
    case AluOp::Add:
        tempResult = static_cast<uint64_t>(next.left) + static_cast<uint64_t>(next.right);
        next.result = static_cast<uint32_t>(tempResult);

        N = (next.result >> 31) & 1;
        Z = (next.result == 0);
        C = ((tempResult >> 32) & 1) != 0;
        V = ((~(next.left ^ next.right) & (next.left ^ next.result)) >> 31) & 1;
        break;
    
    // Compute a - b as a + ~b + 1 so the wide sum also supplies the carry flag.
    // Signed subtraction overflows when opposite-sign operands produce a result
    // whose sign differs from the left operand.
    case AluOp::Sub:
        tempResult = static_cast<uint64_t>(next.left) + static_cast<uint64_t>(~next.right) + 1;       
        next.result = static_cast<uint32_t>(tempResult);
        
        N = (next.result >> 31) & 1;
        Z = (next.result == 0);
        C = ((tempResult >> 32) & 1) != 0;
        V = (((next.left ^ next.right) & (next.left ^ next.result)) >> 31) & 1;        
        break;
    

    // MUL keeps the low 32 product bits; this does not compute a high-half result.
    case AluOp::Mul:
        tempResult = next.left * next.right;
        next.result = static_cast<uint32_t>(tempResult);
        break;

    // Handle the ISA-defined special cases before using signed C++ division:
    // division by zero returns all ones; INT32_MIN / -1 returns INT32_MIN.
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

    // Unsigned division also returns all ones when the divisor is zero.
    case AluOp::DivU:
        if(next.right == 0){
            next.result = 0xFFFFFFFF;
            break;
        }else{
            uint64_t r = next.left / next.right;
            next.result = static_cast<uint32_t>(r);
            break;
        }

    // Signed remainder returns the dividend for a zero divisor and zero for
    // INT32_MIN % -1, avoiding the overflowing signed C++ operation.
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

    // Unsigned remainder returns the dividend when the divisor is zero.
    case AluOp::RemU:
        if(next.right == 0){
            next.result = next.left;
        }else{
            next.result = next.left % next.right;
        }
        break;

    // RV32 shifts use only the low five bits of the shift amount (0 through 31).
    case AluOp::LeftShift:
        next.result = next.left << (next.right & 0b11111);
        break;
        
    // Logical right shift fills vacated high bits with zeros.
    case AluOp::RightShiftL:
        next.result = next.left >> (next.right & 0b11111);
        break;

    // Convert to signed for arithmetic right shift, which preserves the sign
    // on the target compiler. The shift amount still uses only five bits.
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

    // Interpret SUB flags for comparisons after the ALU has run. The encoding
    // distinguishes ordinary SUB, set-less-than instructions, and branches.
    uint32_t opcode = next.inst & 0b1111111;
    uint32_t funct3 = (next.inst >> 12) & 0b111;
    bool branchTaken = false;

    // SLT/SLTI use N != V for signed less-than; SLTU/SLTIU use a borrow
    // (C == 0) for unsigned less-than. Replace the subtraction result with 0 or 1.
    if (static_cast<AluOp>(next.aluop) == AluOp::Sub && (opcode == 0b0110011 || opcode == 0b0010011) ){

        if (funct3 == 0b010) {
            next.result = (N != V);
        }else if (funct3 == 0b011) {
            next.result =  (C == 0);
        }
    }else if(static_cast<AluOp>(next.aluop) == AluOp::Sub && opcode == 0b1100011){
        switch (funct3){
        case 0b000:  // BEQ: equal operands produce a zero difference.
            branchTaken = (Z == 1);
            break;
        case 0b001:  // BNE: a nonzero difference means unequal operands.
            branchTaken = (Z == 0);
            break;
        case 0b100:  // BLT: signed less-than accounts for overflow.
            branchTaken = (N != V);
            break;
        case 0b101:  // BGE: complement of signed less-than.
            branchTaken = (N == V);
            break;
        case 0b110:  // BLTU: unsigned less-than requires a borrow.
            branchTaken = (C == 0);
            break;
        case 0b111:  // BGEU: no borrow means unsigned greater-than or equal.
            branchTaken = (C == 1);
            break;
        default:
            break;
        }
    }

    bool isBranch = opcode == 0b1100011;
    bool isJal = opcode == 0b1101111;
    bool isJalr = opcode == 0b1100111;

    // Start with fall-through. A taken branch or jump replaces this address.
    // Branch/JAL displacements were already sign-extended by decode.
    bool actualTaken = false;
    uint32_t actualNextPC = next.pc + 4;

    if (isBranch) {
        actualTaken = branchTaken;

        if (actualTaken) {
            actualNextPC = next.pc + next.disp_strval;
        }
    } else if (isJal) {
        actualTaken = true;
        actualNextPC = next.pc + next.disp_strval;

        // The jump target controls fetching; rd receives the return address.
        next.result = next.pc + 4;
    } else if (isJalr) {
        actualTaken = true;
        actualNextPC = (next.left + next.right) & ~uint32_t{1};  // Forwarded base + immediate; JALR clears target bit 0.
        next.result = next.pc + 4;
    }

    // Check direction and address: even a correctly predicted taken jump can
    // have the wrong target. Returning a redirect still leaves next prepared
    // so the resolving instruction itself can advance normally.
    if (isBranch || isJal || isJalr) {
        bool mispredicted = actualTaken != prediction.predictedTaken || actualNextPC != prediction.predictedNextPC;

        if (mispredicted) {
            return actualNextPC;
        }
    }

    // Ordinary instructions and correctly predicted control flow need no redirect.
    return std::nullopt;

}

/*
 * Publishes the instruction prepared by rising_edge(), including its forwarded
 * operands and execution result. Until this commit, getCurrentExecute() still
 * exposes the previous output. This copies stage state only; it does not write
 * the result into the hart's register file.
 */
void executeStage::falling_edge(){
    current = next;
}

// Return the published execute output for the next stage or forwarding logic.
const Instruction& executeStage::getCurrentExecute() const{
    return current;
}

// There was a mispredction. This creates a NOP.
// This is done here to prevent pre-mature Hart parking.
void executeStage::squashNext(){
    next = Instruction{};
    nextPrediction = predictionMetadata{};
}