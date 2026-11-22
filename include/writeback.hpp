#pragma once
#include "fetch.hpp"
#include "memorySystem.hpp"
struct writeBackStage{
    private:
        Instruction current;
        Instruction next;

        Hart& hart;
        //MemorySystem& memSys;

    public:
        writeBackStage(Hart& h);
        void rising_edge(const Instruction& I);
        void falling_edge();

};