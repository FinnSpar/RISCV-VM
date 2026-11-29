#pragma once

#include "writeback.hpp"
#include "hart_pipeline.hpp"

#include <fstream>
#include <ostream>

#include <cstdint>
#include <optional>
#include <vector>
#include <functional>
#include <map>
#include <memory>

struct writeBackStage;

/**
 * The machine controller is essentially the CPU of the machine
 * It is in charge of the pipelines, and runs the clock. 
 */
struct machineController{
    private:

        // The master config object in which the machine refers to.
        Config config;

        // The main memory(RAM) for the machine. 
        Memory memory;

        // The memory seam
        MemorySystem memSys;

        // The output file, only used if it is specified in the config settings.
        std::ofstream outFile;

        // Points at std::cout or at outFile; this is what the stages write to
        std::ostream* out;

        // Mutex for use by the I/O
        std::mutex ioMutex;

        // The buffer for getchar
        std::queue<uint8_t> inputQueue;

        // A vector of all of the hartpipelines. 
        std::vector<std::unique_ptr<HartPipeline>> pipelines;

        // An optional value if a Hart wants to exit.
        std::optional<uint32_t> exitCode;

        //The tick of the clock that calls all of the pipelines to call the rising/falling edge, depending on which is next.
        void tick();

        // This is a small step inbetween the rising and falling edge of the clock that does maintenance 
        void controllStep();

    public:
        machineController(Config config);
        Hart& getHart(uint32_t id);

        // For use in the exit of a Hart
        void requestExit(uint32_t code);
        std::optional<uint32_t> getExitCode() const;

        // This is the controller's "boot" step. It copies the program into RAM and points every HART at its first instruction.
        void loadProgram(const std::string& path);

        uint32_t startHart(uint32_t targetID, uint32_t satp, uint32_t entryPC, uint32_t argument);
        void stopHart(uint32_t targetID);
        int32_t hartStatus(uint32_t targetID);

        // Run is the loop around tick() that, as the name says, runs the clock and therefore the machine.
        std::optional<uint32_t> run();

        // This is now controlled in the writeback loop in each pipeline's falling edge. and its termination chekc now goes in run().
        //std::optional<uint32_t> finishTick();


};