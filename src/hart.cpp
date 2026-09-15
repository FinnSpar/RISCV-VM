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
    registers.write(0x2, static_cast<uint32_t>(msize & ~0xF));
}

uint32_t Hart::readCSR(uint16_t address){

}

void Hart::writeCSR(uint16_t address, uint32_t value){

}


uint32_t Hart::readRegister(uint8_t index){
    return registers.read(index);
}

void Hart::writeRegister(uint8_t index, uint32_t value){
    registers.write(index,value);
}

uint32_t Hart::getPC(){
    return pc;
}

void Hart::setPC(uint32_t value){
    pc = value;
}


