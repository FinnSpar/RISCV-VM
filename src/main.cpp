#include "decode.hpp"
#include "hart.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

int failures = 0;
int checks = 0;

void expectEq(const std::string& name, uint32_t actual, uint32_t expected) {
    ++checks;
    if (actual != expected) {
        ++failures;
        std::cout << "  FAIL: " << name
                  << " expected 0x" << std::hex << expected
                  << " but got 0x" << actual << std::dec << '\n';
    }
}

void expectEq8(const std::string& name, uint8_t actual, uint8_t expected) {
    expectEq(name, static_cast<uint32_t>(actual), static_cast<uint32_t>(expected));
}

void beginTest(const std::string& name) {
    std::cout << "\n[TEST] " << name << '\n';
}

void endTest(int failuresBefore) {
    if (failures == failuresBefore) {
        std::cout << "  PASS\n";
    }
}

uint32_t encodeR(uint8_t funct7, uint8_t rs2, uint8_t rs1,
                 uint8_t funct3, uint8_t rd, uint8_t opcode = 0x33) {
    return (static_cast<uint32_t>(funct7) << 25)
         | (static_cast<uint32_t>(rs2) << 20)
         | (static_cast<uint32_t>(rs1) << 15)
         | (static_cast<uint32_t>(funct3) << 12)
         | (static_cast<uint32_t>(rd) << 7)
         | opcode;
}

uint32_t encodeI(int32_t imm, uint8_t rs1, uint8_t funct3,
                 uint8_t rd, uint8_t opcode) {
    const uint32_t imm12 = static_cast<uint32_t>(imm) & 0xFFFu;
    return (imm12 << 20)
         | (static_cast<uint32_t>(rs1) << 15)
         | (static_cast<uint32_t>(funct3) << 12)
         | (static_cast<uint32_t>(rd) << 7)
         | opcode;
}

uint32_t encodeS(int32_t imm, uint8_t rs2, uint8_t rs1,
                 uint8_t funct3, uint8_t opcode = 0x23) {
    const uint32_t imm12 = static_cast<uint32_t>(imm) & 0xFFFu;
    return (((imm12 >> 5) & 0x7Fu) << 25)
         | (static_cast<uint32_t>(rs2) << 20)
         | (static_cast<uint32_t>(rs1) << 15)
         | (static_cast<uint32_t>(funct3) << 12)
         | ((imm12 & 0x1Fu) << 7)
         | opcode;
}

uint32_t encodeB(int32_t imm, uint8_t rs2, uint8_t rs1,
                 uint8_t funct3, uint8_t opcode = 0x63) {
    const uint32_t imm13 = static_cast<uint32_t>(imm) & 0x1FFFu;
    return (((imm13 >> 12) & 0x1u) << 31)
         | (((imm13 >> 5) & 0x3Fu) << 25)
         | (static_cast<uint32_t>(rs2) << 20)
         | (static_cast<uint32_t>(rs1) << 15)
         | (static_cast<uint32_t>(funct3) << 12)
         | (((imm13 >> 1) & 0xFu) << 8)
         | (((imm13 >> 11) & 0x1u) << 7)
         | opcode;
}

uint32_t encodeU(uint32_t upper20, uint8_t rd, uint8_t opcode) {
    return ((upper20 & 0xFFFFFu) << 12)
         | (static_cast<uint32_t>(rd) << 7)
         | opcode;
}

uint32_t encodeJ(int32_t imm, uint8_t rd, uint8_t opcode = 0x6F) {
    const uint32_t imm21 = static_cast<uint32_t>(imm) & 0x1FFFFFu;
    return (((imm21 >> 20) & 0x1u) << 31)
         | (((imm21 >> 1) & 0x3FFu) << 21)
         | (((imm21 >> 11) & 0x1u) << 20)
         | (((imm21 >> 12) & 0xFFu) << 12)
         | (static_cast<uint32_t>(rd) << 7)
         | opcode;
}

uint32_t encodeAMO(uint8_t funct5, uint8_t rs2, uint8_t rs1, uint8_t rd,
                   uint8_t aq = 0, uint8_t rl = 0) {
    return (static_cast<uint32_t>(funct5) << 27)
         | (static_cast<uint32_t>(aq & 1u) << 26)
         | (static_cast<uint32_t>(rl & 1u) << 25)
         | (static_cast<uint32_t>(rs2) << 20)
         | (static_cast<uint32_t>(rs1) << 15)
         | (0b010u << 12)
         | (static_cast<uint32_t>(rd) << 7)
         | 0x2Fu;
}

Instruction runDecode(decodeStage& decode, Hart& hart, uint32_t inst,
                      uint32_t pc, bool mEnabled = false, bool aEnabled = false) {
    Instruction input{};
    input.inst = inst;
    input.pc = pc;

    decode.rising_edge(hart, input, mEnabled, aEnabled);
    decode.falling_edge();
    return decode.getCurrentDecode();
}

void testRAdd() {
    beginTest("R-type ADD");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(1, 10);
    hart.writeRegister(2, 20);

    const uint32_t inst = encodeR(0b0000000, 2, 1, 0b000, 5);
    const Instruction out = runDecode(decode, hart, inst, 0x1000);

    expectEq("inst preserved", out.inst, inst);
    expectEq("pc preserved", out.pc, 0x1000);
    expectEq("left = x1", out.left, 10);
    expectEq("right = x2", out.right, 20);
    expectEq8("rd", out.rd, 5);
    expectEq8("memop", out.memop, 0);
    expectEq8("aluop", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testIAddiNegative() {
    beginTest("I-type ADDI with negative immediate");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(3, 0x12345678);

    const uint32_t inst = encodeI(-12, 3, 0b000, 6, 0x13);
    const Instruction out = runDecode(decode, hart, inst, 0x1040);

    expectEq("left = x3", out.left, 0x12345678);
    expectEq("sign-extended immediate", out.right, 0xFFFFFFF4u);
    expectEq8("rd", out.rd, 6);
    expectEq8("memop", out.memop, 0);
    expectEq8("aluop", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testShiftImmediate() {
    beginTest("I-type SRAI shamt extraction");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(4, 0x80000000u);

    const int32_t shiftImmediate = (0b0100000 << 5) | 7;
    const uint32_t inst = encodeI(shiftImmediate, 4, 0b101, 7, 0x13);
    const Instruction out = runDecode(decode, hart, inst, 0x1080);

    expectEq("left = x4", out.left, 0x80000000u);
    expectEq("right = 5-bit shamt", out.right, 7);
    expectEq8("rd", out.rd, 7);
    expectEq8("aluop", out.aluop, static_cast<uint8_t>(AluOp::RightShiftA));

    endTest(before);
}

void testLoad() {
    beginTest("LOAD LW");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(1, 0x2000);

    const uint32_t inst = encodeI(12, 1, 0b010, 9, 0x03);
    const Instruction out = runDecode(decode, hart, inst, 0x10C0);

    expectEq("base register", out.left, 0x2000);
    expectEq("displacement", out.right, 12);
    expectEq8("rd", out.rd, 9);
    expectEq8("memop = load word", out.memop, 0b011);
    expectEq8("aluop = address add", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testStore() {
    beginTest("S-type SW with negative displacement");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(1, 0x3000);
    hart.writeRegister(2, 0xCAFEBABEu);

    const uint32_t inst = encodeS(-16, 2, 1, 0b010);
    const Instruction out = runDecode(decode, hart, inst, 0x1100);

    expectEq("base register", out.left, 0x3000);
    expectEq("sign-extended displacement", out.right, 0xFFFFFFF0u);
    expectEq("store value", out.disp_strval, 0xCAFEBABEu);
    expectEq8("rd forced to zero", out.rd, 0);
    expectEq8("memop = store word", out.memop, 0b111);
    expectEq8("aluop = address add", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testBranch() {
    beginTest("B-type BEQ with negative displacement");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(5, 111);
    hart.writeRegister(6, 222);

    const uint32_t inst = encodeB(-8, 6, 5, 0b000);
    const Instruction out = runDecode(decode, hart, inst, 0x1140);

    expectEq("left = rs1", out.left, 111);
    expectEq("right = rs2", out.right, 222);
    expectEq("branch displacement", out.disp_strval, 0xFFFFFFF8u);
    expectEq8("rd forced to zero", out.rd, 0);
    expectEq8("memop", out.memop, 0);
    expectEq8("aluop = subtract", out.aluop, static_cast<uint8_t>(AluOp::Sub));

    endTest(before);
}

void testLui() {
    beginTest("U-type LUI");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeU(0xABCDE, 10, 0x37);
    const Instruction out = runDecode(decode, hart, inst, 0x1180);

    expectEq("left = zero", out.left, 0);
    expectEq("upper immediate", out.right, 0xABCDE000u);
    expectEq8("rd", out.rd, 10);
    expectEq8("aluop", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testAuipc() {
    beginTest("U-type AUIPC uses instruction PC");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeU(0x12345, 11, 0x17);
    const Instruction out = runDecode(decode, hart, inst, 0x2000);

    expectEq("left = instruction PC", out.left, 0x2000);
    expectEq("upper immediate", out.right, 0x12345000u);
    expectEq("pc preserved", out.pc, 0x2000);
    expectEq8("rd", out.rd, 11);

    endTest(before);
}

void testJal() {
    beginTest("J-type JAL immediate reconstruction");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeJ(-2048, 1);
    const Instruction out = runDecode(decode, hart, inst, 0x2400);

    expectEq("pc preserved", out.pc, 0x2400);
    expectEq("jump displacement", out.disp_strval, 0xFFFFF800u);
    expectEq8("rd", out.rd, 1);
    expectEq8("memop", out.memop, 0);

    endTest(before);
}

void testJalr() {
    beginTest("I-type JALR");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(12, 0x4000);

    const uint32_t inst = encodeI(-4, 12, 0b000, 1, 0x67);
    const Instruction out = runDecode(decode, hart, inst, 0x2800);

    expectEq("left = rs1", out.left, 0x4000);
    expectEq("right = immediate", out.right, 0xFFFFFFFCu);
    expectEq8("rd", out.rd, 1);
    expectEq8("aluop = add", out.aluop, static_cast<uint8_t>(AluOp::Add));

    endTest(before);
}

void testMExtensionEnabled() {
    beginTest("M-extension MUL enabled");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(13, 6);
    hart.writeRegister(14, 7);

    const uint32_t inst = encodeR(0b0000001, 14, 13, 0b000, 15);
    const Instruction out = runDecode(decode, hart, inst, 0x2C00, true, false);

    expectEq("left", out.left, 6);
    expectEq("right", out.right, 7);
    expectEq8("rd", out.rd, 15);
    expectEq8("aluop = mul", out.aluop, static_cast<uint8_t>(AluOp::Mul));

    endTest(before);
}

void testMExtensionDisabledBecomesBubble() {
    beginTest("M-extension disabled becomes illegal bubble");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeR(0b0000001, 2, 1, 0b000, 3);
    const Instruction out = runDecode(decode, hart, inst, 0x3000, false, false);

    expectEq("bubble instruction", out.inst, 0x00000013u);
    expectEq("bubble keeps faulting PC", out.pc, 0x3000);
    expectEq("cleared left", out.left, 0);
    expectEq("cleared right", out.right, 0);
    expectEq8("cleared rd", out.rd, 0);
    expectEq8("cleared memop", out.memop, 0);

    endTest(before);
}

void testAmoEnabled() {
    beginTest("A-extension AMOADD.W enabled");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;
    hart.writeRegister(16, 0x5000);
    hart.writeRegister(17, 0x1234);

    const uint32_t inst = encodeAMO(0b00000, 17, 16, 18);
    const Instruction out = runDecode(decode, hart, inst, 0x3400, false, true);

    expectEq("address register", out.left, 0x5000);
    expectEq("AMO source value", out.disp_strval, 0x1234);
    expectEq8("rd", out.rd, 18);
    expectEq("instruction preserved", out.inst, inst);

    endTest(before);
}

void testAmoDisabledBecomesBubble() {
    beginTest("A-extension disabled becomes illegal bubble");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeAMO(0b00000, 2, 1, 3);
    const Instruction out = runDecode(decode, hart, inst, 0x3800, false, false);

    expectEq("bubble instruction", out.inst, 0x00000013u);
    expectEq("bubble keeps faulting PC", out.pc, 0x3800);
    expectEq8("cleared rd", out.rd, 0);

    endTest(before);
}

void testEcall() {
    beginTest("SYSTEM ECALL accepted");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = 0x00000073u;
    const Instruction out = runDecode(decode, hart, inst, 0x3C00);

    expectEq("ECALL preserved", out.inst, inst);
    expectEq("pc preserved", out.pc, 0x3C00);
    expectEq8("memop", out.memop, 0);

    endTest(before);
}

void testUnknownOpcodeBecomesBubble() {
    beginTest("Unknown opcode becomes illegal bubble");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const Instruction out = runDecode(decode, hart, 0xFFFFFFFFu, 0x4000);

    expectEq("bubble instruction", out.inst, 0x00000013u);
    expectEq("bubble keeps faulting PC", out.pc, 0x4000);
    expectEq("left cleared", out.left, 0);
    expectEq("right cleared", out.right, 0);
    expectEq("disp/store cleared", out.disp_strval, 0);
    expectEq8("rd cleared", out.rd, 0);
    expectEq8("memop cleared", out.memop, 0);

    endTest(before);
}

void testInvalidBranchFunct3BecomesBubble() {
    beginTest("Invalid BRANCH funct3 becomes illegal bubble");
    const int before = failures;

    Hart hart(0, false);
    decodeStage decode;

    const uint32_t inst = encodeB(8, 2, 1, 0b010);
    const Instruction out = runDecode(decode, hart, inst, 0x4400);

    expectEq("bubble instruction", out.inst, 0x00000013u);
    expectEq("bubble keeps PC", out.pc, 0x4400);
    expectEq8("rd cleared", out.rd, 0);

    endTest(before);
}

} // namespace

int main() {
    std::cout << "=====================================\n";
    std::cout << "        DECODE STAGE TESTS\n";
    std::cout << "=====================================\n";

    testRAdd();
    testIAddiNegative();
    testShiftImmediate();
    testLoad();
    testStore();
    testBranch();
    testLui();
    testAuipc();
    testJal();
    testJalr();
    testMExtensionEnabled();
    testMExtensionDisabledBecomesBubble();
    testAmoEnabled();
    testAmoDisabledBecomesBubble();
    testEcall();
    testUnknownOpcodeBecomesBubble();
    testInvalidBranchFunct3BecomesBubble();

    std::cout << "\n=====================================\n";
    std::cout << checks << " checks run, " << failures << " failed.\n";

    if (failures == 0) {
        std::cout << "ALL DECODE TESTS PASSED!\n";
        std::cout << "=====================================\n";
        return 0;
    }

    std::cout << "DECODE TESTS FAILED.\n";
    std::cout << "=====================================\n";
    return 1;
}
