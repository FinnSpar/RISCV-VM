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
    pendingCSR = false;
    uint8_t funct3 = (I.inst >> 12) & 0x7;
    uint8_t opcode = I.inst & 0x7F;
    uint32_t source;

    // Running the CSR instruciton. 
    if((opcode == 0x73) && funct3 != 0){ // Check to see if it is a CSR instuction. 
        uint16_t csr = I.inst >> 20;
        uint32_t oldVal = hart.readCSR(csr); // Reading the current value of the CSR

        //picking the source, bit 2 says immidate or register.
        if((funct3 & 0b100) != 0){ 
            source = (I.inst >> 15) &0x1f; // the rs1 feild. csrrwi, csrrsi, csrrci
        }else{
            source = I.left; // csrrw, csrrs, csrrc
        }

        uint32_t newVal;
        //compute the new value, using the ZICSR specs 
        switch (funct3 & 0b11){
        case 0b01:
            newVal = source; // Write
            break;
        case 0b10:
            newVal = oldVal | source; // Set Bits
            break;
        case 0b11:
            newVal = oldVal & ~source; // Clear bits
            break;
        default:
            break;
        }

        next.result = oldVal;
        bool writes = (funct3 == 0b001) || (funct3 == 0b101) || (((I.inst >> 15) & 0x1f) != 0);
        if(writes){
            pendingCSR = true;
            addressCSR = csr;
            valueCSR = newVal;
        }

    }

    nextReady = true;
}

void writeBackStage::falling_edge(){
    // If there is no work to be done yet.
    if(!nextReady){
        return;
    }else{
        nextReady = false;
    }

    //Checks to see if a CSR write is pending, if it is, write it. 
    if(pendingCSR){
        hart.writeCSR(addressCSR, valueCSR);
        pendingCSR = false;
    }

    
    if(next.rd != 0){
        hart.writeRegister(next.rd, next.result);
    }
}  

void writeBackStage::handleEcall(){
    uint32_t syscall = hart.readRegister(17);

    // A fix to make the lib of test codes work, the test codes do not match the writeup, so just in case this converts it to how
    // it should be.
    if (syscall == 1){ syscall = 0x10;}    
    if (syscall == 2){ syscall = 0x11;}    
    if (syscall == 4){ syscall = 0x20;}    
    if (syscall == 5){ syscall = 0x21;}    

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
            uint32_t targetID = hart.readRegister(10);
            uint32_t satp     = hart.readRegister(11);
            uint32_t entryPC  = hart.readRegister(12);
            uint32_t argument = hart.readRegister(13);

            const int32_t status = machine.startHart(targetID, satp, entryPC, argument);
            hart.writeRegister(10, static_cast<uint32_t>(status));
            break;
        }
        case 0x21: { //stop_hart
            uint32_t callerID = hart.getHartID();
            machine.stopHart(callerID);
            break;
        }
        case 0x22:{ // hart_status
            uint32_t targetID = hart.readRegister(10);
            int32_t status   = machine.hartStatus(targetID);
            hart.writeRegister(10, static_cast<uint32_t>(status)); 
            break;
        }
        case 0x3: //debug (used in the test library)
            break;

        default:
            hart.writeRegister(10, 0xDEADBEEF);
            break;
        

    }
    

}