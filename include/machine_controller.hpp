#pragma once

#include "hart.hpp"
#include "writeback.hpp"
#include <cstdint>
#include <optional>
#include <vector>
#include <functional>
#include <map>

struct writeBackStage;

struct machineController{
    private:
        std::vector<Hart> harts;

        // An optional value if a Hart wants to exit.
        std::optional<uint32_t> exitCode;

        // The results from the writeback stages for each of the harts.
        std::vector<writeBackStage> writebacks;
    public:
        machineController(uint32_t hartCount, bool MMUstate);
        Hart& getHart(uint32_t id);

        // For use in the exit of a Hart
        void requestExit(uint32_t code);
        std::optional<uint32_t> getExitCode() const;
         
        uint32_t startHart(uint32_t targetID, uint32_t entryPC, uint32_t argument);
        int32_t stopHart(uint32_t targetID);

        std::optional<uint32_t> finishTick();


};