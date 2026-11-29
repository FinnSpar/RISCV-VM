#include "hart.hpp"
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <chrono>


//Hart constructor that sets all to 0 except the id and the mmu bool.
Hart::Hart(uint32_t id, bool mmu)
    : pc(0),
      hartID(id),
      satp(0),
      cycle(0),
      time(0),
      instret(0),      
      mmuEnabled(mmu)

{
}

//read the csr value based on the csr. all csrs are readable.
uint32_t Hart::readCSR(uint16_t address) const{
    switch(address) {
        //mhartid
        case 0xF14:
            return hartID;
        //satp
        case 0x180:
            if(mmuEnabled){
                return satp;
            }else {
                return 0;
            }
        //time
        case 0xC01:{
            uint64_t now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            return static_cast<uint32_t>(now);        
        }
        //timeh
        case 0xC81:{
            uint64_t now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            return static_cast<uint32_t>(now >> 32);
        }
        //cycle
        case 0xC00:
            return static_cast<uint32_t>(cycle);
        //cycleh
        case 0xC80:
            return static_cast<uint32_t>(cycle >> 32);        
        //instret
        case 0xC02:
            return static_cast<uint32_t>(instret);        
        //instreth
        case 0xC82:
            return static_cast<uint32_t>(instret >> 32);        
        default:
            throw std::invalid_argument("Unsupported CSR address");

    }
}


//Writes to the satp register if the mmu is enabled.
//otherwise this function does nothing.
//most things cannot be written to. 
void Hart::writeCSR(uint16_t address, uint32_t value){
    switch(address) {
        //satp write, mmu needs to be enabled
        case 0x180:
            if(mmuEnabled){
                satp = value;
                break;
            }else{
                break;
            }
        case 0xF14:
        case 0xC01:
        case 0xC81:
        case 0xC00:
        case 0xC80:
        case 0xC02:
        case 0xC82:
            throw std::runtime_error("Attempted write to read-only CSR");
        default:
            throw std::invalid_argument("Unsupported CSR address");
            
    }
}

//wrapper functions that read and write registers
uint32_t Hart::readRegister(uint8_t index)const{
    return registers.read(index);
}

void Hart::writeRegister(uint8_t index, uint32_t value){
    registers.write(index,value);
}

//wrapper functions that read and write registers.
uint32_t Hart::getPC() const{
    return pc;
}

void Hart::setPC(uint32_t value) {
    pc = value;
}



/**
 * Functions to increment the counter and return the counter.
 * There is no function to set is as you will never increase it more than one at a time.
 */
void Hart::incrementInstret(){
    instret++;
}

uint32_t Hart::getInstret(){
    return instret;
}

void Hart::incrementCycle(){
    cycle++;
}

uint32_t Hart::getHartID(){
    return hartID;
}

void Hart::setParkStatus(bool i, ParkReason r){
    parked = i;
    reason = r;
}

bool Hart::validCSR(uint16_t a){
     switch(a) {
        //mhartid
        case 0xF14:
        //satp
        case 0x180:
        //time
        case 0xC01:
        //timeh
        case 0xC81:
        //cycle
        case 0xC00:
        //cycleh
        case 0xC80:
        //instret
        case 0xC02:
        //instreth
        case 0xC82:
            return true;
        default:
            return false;
    }
}

bool Hart::readOnlyCSR(uint16_t a){
     switch(a) {
        //mhartid
        case 0xF14:
        
        //time
        case 0xC01:
        //timeh
        case 0xC81:
        //cycle
        case 0xC00:
        //cycleh
        case 0xC80:
        //instret
        case 0xC02:
        //instreth
        case 0xC82:
            return true;
        //satp
        case 0x180:
        default:
            return false;
    }
}