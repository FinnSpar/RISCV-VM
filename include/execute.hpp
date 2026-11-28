#pragma once

#include "fetch.hpp"
#include <optional>

struct executeStage{
    private:
        Instruction current;
        Instruction next;

        predictionMetadata currentPrediction;
        predictionMetadata nextPrediction;

    
    public:
        std::optional<uint32_t> rising_edge(const Instruction& I, const Instruction& memWb, const predictionMetadata& prediction);        
        void falling_edge();

        const Instruction& getCurrentExecute() const;

        void squashNext();
};
