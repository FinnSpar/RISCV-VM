#pragma once

#include "fetch.hpp"
#include "hart.hpp"
#include "memorySystem.hpp"

struct memoryStage {
    private:
        Instruction current;
        Instruction next;

        Hart& hart;
        MemorySystem& memSys;

    public:
        memoryStage(MemorySystem& memSys, Hart& hart);
        
        void rising_edge (const Instruction& I);
        void falling_edge();

        const Instruction& getCurrentMemory() const;


};