#pragma once
#include "fetch.hpp"
#include "memorySystem.hpp"
#include <ostream>
#include <mutex>
#include <queue>
#include <optional>

struct machineController;

struct writeBackStage{
    private:
        Instruction current;
        Instruction next;

        Hart& hart;
        std::ostream& output;
        std::mutex& mux;

        // This is used as the non-blocking input source. 
        std::queue<uint8_t>& nonBlockQueue;

        machineController& machine;

        //a check to see if the instruction that a rising edge gave me is done. 
        bool nextReady = false;

        //MemorySystem& memSys;


        // Is a CSR Write pending, the CSR's address, the value to write
        bool pendingCSR = false;
        uint16_t addressCSR;
        uint32_t valueCSR;

    public:
        writeBackStage(Hart& h, std::ostream& o, std::mutex& m, std::queue<uint8_t>& q, machineController& mc);
        void rising_edge(const Instruction& I);
        void falling_edge();
        
        void handleEcall();

};