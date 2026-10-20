#include "fetch.hpp"
#include "memory.hpp"
#include "hart.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

void testBasicFetch(){
    std::cout << "Test 1: Basic fetch..." << std::endl;

    Memory memory(1024);
    Hart hart(0, false);
    FetchStage fetch(4, 0);

    hart.setPC(100);

    // 0x12345678 stored little-endian in memory
    memory.write(100, 1, 0x78);
    memory.write(101, 1, 0x56);
    memory.write(102, 1, 0x34);
    memory.write(103, 1, 0x12);

    fetch.rising_edge(hart, memory);

    // PC should NOT change until falling edge
    assert(hart.getPC() == 100);

    fetch.falling_edge(hart);

    // Fetch should now be visible to the next stage
    assert(fetch.getCurrent().inst == 0x12345678);

    // PC should advance exactly four bytes
    assert(hart.getPC() == 104);

    std::cout << "PASSED\n" << std::endl;
}


void testMultipleFetches(){
    std::cout << "Test 2: Multiple sequential fetches..." << std::endl;

    Memory memory(1024);
    Hart hart(0, false);
    FetchStage fetch(4, 0);

    hart.setPC(200);

    // First instruction: 0x00000013 (RISC-V NOP)
    memory.write(200, 1, 0x13);
    memory.write(201, 1, 0x00);
    memory.write(202, 1, 0x00);
    memory.write(203, 1, 0x00);

    // Second instruction: 0x12345678
    memory.write(204, 1, 0x78);
    memory.write(205, 1, 0x56);
    memory.write(206, 1, 0x34);
    memory.write(207, 1, 0x12);

    fetch.rising_edge(hart, memory);
    fetch.falling_edge(hart);

    assert(fetch.getCurrent().inst == 0x00000013);
    assert(hart.getPC() == 204);

    fetch.rising_edge(hart, memory);

    // Still 204 during rising edge
    assert(hart.getPC() == 204);

    fetch.falling_edge(hart);

    assert(fetch.getCurrent().inst == 0x12345678);
    assert(hart.getPC() == 208);

    std::cout << "PASSED\n" << std::endl;
}


void testDefaultPredictions(){
    std::cout << "Test 3: Default branch predictions..." << std::endl;

    FetchStage stronglyNotTaken(4, 0);
    FetchStage weaklyNotTaken(4, 1);
    FetchStage weaklyTaken(4, 2);
    FetchStage stronglyTaken(4, 3);

    // None of these PCs have been seen yet, so bpD should be used.
    assert(stronglyNotTaken.getPrediction(0x1000) == false);
    assert(weaklyNotTaken.getPrediction(0x1000) == false);
    assert(weaklyTaken.getPrediction(0x1000) == true);
    assert(stronglyTaken.getPrediction(0x1000) == true);

    std::cout << "PASSED\n" << std::endl;
}


void testShiftRegister(){
    std::cout << "Test 4: 2-bit shift register..." << std::endl;

    FetchStage fetch(4, 0);

    uint32_t branchPC = 0x1000;

    // Default history: 00
    assert(fetch.getPrediction(branchPC) == false);

    // Actual outcome = taken
    // 00 -> 01
    fetch.recordBranchOutcome(branchPC, true);
    assert(fetch.getPrediction(branchPC) == false);

    // Taken again
    // 01 -> 11
    fetch.recordBranchOutcome(branchPC, true);
    assert(fetch.getPrediction(branchPC) == true);

    // Not taken
    // 11 -> 10
    fetch.recordBranchOutcome(branchPC, false);
    assert(fetch.getPrediction(branchPC) == true);

    // Not taken again
    // 10 -> 00
    fetch.recordBranchOutcome(branchPC, false);
    assert(fetch.getPrediction(branchPC) == false);

    std::cout << "PASSED\n" << std::endl;
}


void testIndependentBranchHistories(){
    std::cout << "Test 5: Independent branch histories..." << std::endl;

    FetchStage fetch(4, 0);

    uint32_t branchA = 0x1000;
    uint32_t branchB = 0x2000;

    // Train A toward taken
    fetch.recordBranchOutcome(branchA, true);
    fetch.recordBranchOutcome(branchA, true);

    // B should still use default prediction
    assert(fetch.getPrediction(branchA) == true);
    assert(fetch.getPrediction(branchB) == false);

    // Train B independently
    fetch.recordBranchOutcome(branchB, true);
    fetch.recordBranchOutcome(branchB, true);

    assert(fetch.getPrediction(branchA) == true);
    assert(fetch.getPrediction(branchB) == true);

    std::cout << "PASSED\n" << std::endl;
}


void testPredictorReplacement(){
    std::cout << "Test 6: Predictor replacement..." << std::endl;

    // Only two predictor slots
    FetchStage fetch(2, 0);

    uint32_t branchA = 0x1000;
    uint32_t branchB = 0x2000;
    uint32_t branchC = 0x3000;

    // Make A strongly/recently taken
    fetch.recordBranchOutcome(branchA, true);
    fetch.recordBranchOutcome(branchA, true);

    // Make B strongly/recently taken
    fetch.recordBranchOutcome(branchB, true);
    fetch.recordBranchOutcome(branchB, true);

    assert(fetch.getPrediction(branchA) == true);
    assert(fetch.getPrediction(branchB) == true);

    // Table is full now.
    // C should replace the first replacement slot.
    fetch.recordBranchOutcome(branchC, false);

    // A should now miss and therefore use bpD = 0.
    assert(fetch.getPrediction(branchA) == false);

    // B should still exist.
    assert(fetch.getPrediction(branchB) == true);

    // C was initialized at 00, then shifted in false -> 00.
    assert(fetch.getPrediction(branchC) == false);

    std::cout << "PASSED\n" << std::endl;
}


void testDisabledPredictor(){
    std::cout << "Test 7: -bp 0 disables prediction..." << std::endl;

    FetchStage fetch(0, 3);

    // Even though default is strongly taken, predictor is disabled.
    assert(fetch.getPrediction(0x1000) == false);

    // Must not crash or divide by zero.
    fetch.recordBranchOutcome(0x1000, true);
    fetch.recordBranchOutcome(0x1000, false);

    assert(fetch.getPrediction(0x1000) == false);

    std::cout << "PASSED\n" << std::endl;
}


void testFetchAtNonzeroPC(){
    std::cout << "Test 8: Fetch uses exact PC..." << std::endl;

    Memory memory(1024);
    Hart hart(0, false);
    FetchStage fetch(4, 0);

    // Put different values at nearby addresses to catch accidental
    // offset/address mistakes.
    memory.write(300, 1, 0xEF);
    memory.write(301, 1, 0xBE);
    memory.write(302, 1, 0xAD);
    memory.write(303, 1, 0xDE);

    hart.setPC(300);

    fetch.rising_edge(hart, memory);
    fetch.falling_edge(hart);

    assert(fetch.getCurrent().inst == 0xDEADBEEF);
    assert(hart.getPC() == 304);

    std::cout << "PASSED\n" << std::endl;
}


int main(){
    std::cout << "\n===== FETCH STAGE TESTS =====\n\n";

    testBasicFetch();
    testMultipleFetches();
    testDefaultPredictions();
    testShiftRegister();
    testIndependentBranchHistories();
    testPredictorReplacement();
    testDisabledPredictor();
    testFetchAtNonzeroPC();

    std::cout << "=============================\n";
    std::cout << "ALL FETCH TESTS PASSED!\n";
    std::cout << "=============================\n";

    return 0;
}