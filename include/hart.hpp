#pragma once

#include "registers.hpp"
#include <cstdint>


class Hart{
    public:
        Hart(uint32_t hartID, uint64_t memorySize, bool mmuEnabled);

        uint32_t readCSR(uint16_t address) const; 
        void writeCSR(uint16_t address, uint32_t value);
        
        uint32_t readRegister(uint8_t index)const;
        void writeRegister(uint8_t index, uint32_t value);
        
        uint32_t getPC() const;
        void setPC(uint32_t value);

    private:
        Registers registers;

        uint32_t pc;
        uint32_t hartID;

        uint32_t satp;

        uint64_t cycle;
        uint64_t time;
        uint64_t instret;

        bool mmuEnabled; 

};