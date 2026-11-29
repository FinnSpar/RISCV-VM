#include "machine_controller.hpp"
#include "instruction_utils.hpp"
#include "hart.hpp"
#include "config.hpp"
#include "elf.hpp"

#include <iostream>
#include <fstream>
#include <cstdint>
#include <thread>
#include <mutex>
machineController::machineController(Config c) : config(c), memory(config.mem), memSys(memory) {
    
    // Correting the output stream, either cout or a file.
    if(config.o == "-"){
        out = &std::cout;
    }else{
        outFile.open(config.o);
        if (!outFile.is_open()) {
            throw std::runtime_error("Could not open output file");
        }
        out = &outFile;
    }

    // Creating the pipelines
    // Note: use for(auto& p : pipelines)) to itterate over the pipelines to itterate by referece, becuse a unique ptr cannot be copied.
    for(uint32_t i = 0; i < config.harts; i++){
        pipelines.push_back(std::make_unique<HartPipeline>(i, config, memSys, *out, ioMutex, inputQueue, *this));
    }

    // A detached thread loop that adds onto the inputQueue 
    std::thread worker([this](){
        char ch;
        while(std::cin.get(ch)){
            if(ch == EOF){
                break;
            }
            uint8_t uc = static_cast<uint8_t>(ch);
            std::lock_guard<std::mutex> lock(ioMutex);
            inputQueue.push(uc);
        }
    });
    worker.detach();

}

// This is the controller's "boot" step. It copies the program into RAM and points every HART at its first instruction.
void machineController::loadProgram(const std::string& path){
    
    // Creating the Program Header Table.
    ELFHeader head = parseELFHeader(path);
    std::vector<ProgramHeader> programHeaderTable = parseProgramHeader(path, head);

    //Writing the program onto machine memory.
    loadELF(path, programHeaderTable, memory);

    // Setting each hart's entry point to e_entry.
    for(auto& p : pipelines){
        setEntryPoint(p->hart, head);
    }
}

void machineController::requestExit(uint32_t code) {
    if (!exitCode.has_value()) {
        exitCode = code;
    }
}

std::optional<uint32_t> machineController::getExitCode() const {
    return exitCode;
}

uint32_t machineController::startHart(uint32_t targetID, uint32_t satp, uint32_t entryPC, uint32_t argument){
    if(targetID >= pipelines.size()){
        return 0; // This would be invalid
    }

    // Checks to see if the hart is running, if it is, return an error
    auto& target = *pipelines.at(targetID);
    if (!target.hart.isParked()) {
        return 0; // Already Running
    }

    target.hart.writeCSR(0x180, satp); // satp, which is ignored if the mmu is off
    target.hart.writeRegister(13, argument); // the target's a3 register.
    target.fetch.redirectNext(entryPC); //set the pc though the fetch.
    target.hart.setParkStatus(false, ParkReason::None); //resetting it and waking it. 

    return 1;
}

void  machineController::stopHart(uint32_t targetID) { // No need to do valid checks, as we know this is a valid hart as it is already running. 
    pipelines.at(targetID)->hart.setParkStatus(true, ParkReason::StopHart);
}

// In the vector of Hart Pipelines, get the requrested hart &.
Hart& machineController::getHart(uint32_t id) {
    return pipelines.at(id)->hart;
}

// Allows the controller or another hart to check how anohter hart is doing, if it is running or not.
int32_t machineController::hartStatus(uint32_t targetID){
    if (targetID >= pipelines.size()){
        return -1; // hart does not exist
    }
    if(!pipelines.at(targetID)->hart.isParked()){
        return 0; // hart is still running
    }else{
        return static_cast<int32_t>(pipelines.at(targetID)->hart.getParkReason());
    }

}

void machineController::tick(){
    // Calling each pipeline's rising edge.
    for(auto& p : pipelines){
        p->rising_edge(); 
    }
    
    // Decisions that need the whole picture.
    // Phase 1: nothing!
    // Phase 2: faults, mispredict redirects (using each pipeline's redirect), load-use stalls, the cycle counter
    // Phase 3: syscalls in HART order, start_hart/stop_hart
    controllStep();

    // Calling each pipeline's falling edge.
    for(auto& p : pipelines){
        p->falling_edge(); 
    }
}

void machineController::controllStep(){
    // Phase 1: nothing!
    // Phase 2: faults, mispredict redirects (using each pipeline's redirect), load-use stalls, the cycle counter
    // Phase 3: syscalls in HART order, start_hart/stop_hart

    for(auto& p : pipelines){
        bool stalled = false;
        
        const Instruction& done = p->memory.getNextMemory();
        if(done.fault != ParkReason::None){ // Fault
            p->hart.setParkStatus(true, done.fault);    // park with the instruction's reason
            p->fetch.redirectNext(done.pc);             // squash fetch, freeze the PC at the faulting instruction
            p->decode.squashNext();                     // squash the second youngest
            p->execute.squashNext();                    // squash the youngest instruciton
            
        }else if(p->redirect.has_value()){ // Redirect
            p->fetch.redirectNext(*p->redirect);
            p->decode.squashNext();
        }else if(isSysInst(p->memory.getCurrentMemory())){ //If current memory instruciton is a SysCall, in Writeback. Refetch
            if(p->memory.getCurrentMemory().inst == 0x00000073){ // If inst is an ecall
                p->writeback.handleEcall();
            }
            p->fetch.redirectNext(p->memory.getCurrentMemory().pc + 4); 
            p->decode.squashNext();
        }else if(isSysInst(p->decode.getCurrentDecode()) || isSysInst(p->execute.getCurrentExecute())){ //If current decode instruction is a syscall, in execute. serialization stall
            stalled = true;
            p->fetch.stall(p->hart.getPC());
            p->decode.squashNext();
        }else if(hasLoadUseHazard(p->decode.getCurrentDecode(), p->fetch.getCurrent())){ // load - use stall
            stalled = true;
            p->fetch.stall(p->hart.getPC());
            p->decode.squashNext();
        }

        // Increment the cycle CSR
        if(!p->hart.isParked() && !stalled){
            p->hart.incrementCycle();
        }
    }    
    
}

std::optional<uint32_t> machineController::run(){
    // Runs the program untill there is an exit code or if all harts are parked
    uint32_t ticks = 0;
    while(true){
        tick();

        if(exitCode.has_value()){
            return exitCode;
        }

        // This sequence checks to see if harts are still running.  
        // It requires for 5 loops of harts not running to stop working. 
        bool allParked = true;
    
        for(auto& p : pipelines){
            if (!p->hart.isParked()) {
                allParked = false;
            }    
        }

        if(allParked){
            ticks += 1;
            if(ticks >= 5){
                return 0;
            }
        }else{
            ticks = 0;
        }

    }
}


/*
std::optional<uint32_t> machineController::finishTick() {
    
    //For each writeback stage in writebacks, call the currrent one wb and call its falling edge.
    for (writeBackStage& wb : writebacks) {
        wb.falling_edge();
    }

    //Already has a value
    if (exitCode.has_value()) {
        return exitCode;
    }

    //At least one hart can run another tick.
    for (const Hart& hart : harts) {
        if (!hart.isParked()) {
            return std::nullopt; 
        }
    }

    //All harts are parked in this case so end the VM with code 0
    return 0u;  
}
*/