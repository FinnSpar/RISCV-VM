#include "hart.hpp"
#include <cstdint>
#include <limits>
#include <stdexcept>

Hart::Hart(uint32_t id, uint64_t msize, bool mmu)
    : pc(0),
      hartID(id),
      satp(0),
      cycle(0),
      time(0),
      instret(0),      
      mmuEnabled(mmu)

{
    registers.write(0x2, static_cast<uint32_t>(msize & ~0xFULL));
}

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
        case 0xC01:
            return static_cast<uint32_t>(time);        
        //timeh
        case 0xC81:
            return static_cast<uint32_t>(time >> 32);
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


uint32_t Hart::readRegister(uint8_t index)const{
    return registers.read(index);
}

void Hart::writeRegister(uint8_t index, uint32_t value){
    registers.write(index,value);
}

uint32_t Hart::getPC() const{
    return pc;
}

void Hart::setPC(uint32_t value) {
    pc = value;
}


