#pragma once

#include "hart.hpp"
#include "memorySystem.hpp"

#include "fetch.hpp"
#include "decode.hpp"
#include "execute.hpp"
#include "memoryStage.hpp"
#include "writeback.hpp"

#include <optional>
#include <ostream>
#include <mutex>

struct HartPipeline {
    private:
        friend struct machineController;

        //This pipeline object owns the hart, it acts independently and covers its pipeline stages. 
        Hart hart;

        //config settings that are needed for every tick
        bool mEnabled;
        bool aEnabled;

        MemorySystem& memSys;

        //The hart needs one of each of these members to run them
        fetchStage fetch;
        decodeStage decode;
        executeStage execute;
        memoryStage memory;
        writeBackStage writeback;

        //This is where the rising edge would return so the controll step can act on it.
        std::optional<uint32_t> redirect;

    public:
        HartPipeline(uint32_t hartID, const Config& conf, MemorySystem& ms, std::ostream& stream, std::mutex& mtx, std::queue<uint8_t>& q, machineController& controller);
        
        //Calls all of the rising edges for all of the stages
        void rising_edge();

        //calls all of the falling edges for all of the stages.
        void falling_edge();
};