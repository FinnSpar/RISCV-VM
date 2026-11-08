#pragma once

#include "fetch.hpp"

struct executeStage{
    private:
        Instruction current;
        Instruction next;

        predictionMetadata currentPrediction;
        predictionMetadata nextPrediction;

    
    public:
        void rising_edge(const Instruction& I);
        void falling_edge();

        const Instruction& getCurrentExecute() const;
};
