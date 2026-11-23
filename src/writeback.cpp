#include "writeback.hpp"
#include "machine_controller.hpp"
#include <cstdio>
#include <ostream>
#include <mutex>
#include <queue>
#include <optional>

writeBackStage::writeBackStage(Hart& h, std::ostream& o, std::mutex& m, std::queue<uint8_t>& q, machineController& mc) : hart(h), output(o), mux(m), nonBlockQueue(q), machine(mc) {
}

void writeBackStage::rising_edge(const Instruction& I){
    next = I;

    nextReady = true;
}

void writeBackStage::falling_edge(){
    // If there is no work to be done yet.
    if(!nextReady){
        return;
    }else{
        nextReady = false;
    }

    if(next.inst == 0x00000073){
        handleEcall();
    }else if(next.rd != 0){
        hart.writeRegister(next.rd, next.result);
    }
}  

void writeBackStage::handleEcall(){
    uint32_t syscall = hart.readRegister(17);
    
    switch(syscall){
        case 0x10:{ //PutChar
            uint32_t value = hart.readRegister(10);
            uint8_t valChar = static_cast<uint8_t>(value);
            
            std::lock_guard<std::mutex> lock(mux);
            output.put(valChar);
            break;
        }
        case 0x11:{ //getChar
            uint32_t result = 0xFFFFFFFF;

            std::lock_guard<std::mutex> lock(mux);
            if(nonBlockQueue.size() >= 1){
                result = nonBlockQueue.front();
                nonBlockQueue.pop();   
            }

            hart.writeRegister(10, result);
            break;
        }
        case 0x00: { //exit
            machine.requestExit(hart.readRegister(10));
            break;
        }
        case 0x20: { //start_hart
             int32_t targetID = hart.readRegister(10);
            uint32_t entryPC  = hart.readRegister(11);
            uint32_t argument = hart.readRegister(12);

            const int32_t status = machine.startHart(targetID, entryPC, argument);
            hart.writeRegister(10, static_cast<uint32_t>(status));
            break;
        }
        case 0x21: { //stop_hart
            uint32_t callerID = hart.getHartID();
            int32_t status = machine.stopHart(callerID);
            hart.writeRegister(10, static_cast<uint32_t>(status));
            break;
        }

        default:
            hart.writeRegister(10, 0xDEADBEEF);
            break;
        

    }
    

}