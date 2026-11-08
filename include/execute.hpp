#pragma once

#include "fetch.hpp"

struct executeStage{
    private:
        Instruction current;
        Instruction next;
    
    public:
        void rising_edge(Hart& h, const Instruction& I);
        void falling_edge();

        const Instruction& getCurrentExecute() const;
};
