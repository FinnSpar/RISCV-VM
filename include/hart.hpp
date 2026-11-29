#pragma once

#include "registers.hpp"
#include <cstdint>



enum ParkReason{
    None,
    StopHart,
    AmoStorePageFault,
    LoadPageFault,
    FetchPageFault,
    IllegalInstruction,
    AccessFault
};

/**
 * This is the Hart class that each hart of the program will be working within
 * 
 * There are wrapper functions for the CSR registers, regular registers, and the PC.
 * Instead of making a CSR class, as each hart will only need one at a time, the 
 * deials the CSR would need is just included in the Hart as variables.
 * There is also a bool for mmu enabled for the constructor for the 
 * satp register reading/writing
 */
class Hart{
    public:

        
        Hart(uint32_t hartID, bool mmuEnabled);

        //wrappers for the CSR
        uint32_t readCSR(uint16_t address) const; 
        void writeCSR(uint16_t address, uint32_t value);
        
        //wrappers for the Registers 
        uint32_t readRegister(uint8_t index)const;
        void writeRegister(uint8_t index, uint32_t value);
        
        //sets and recives the program counter
        uint32_t getPC() const;
        void setPC(uint32_t value);

        //used to increment the counter each time an instruction is fetched. 
        //used to get the number for the counter.
        void incrementInstret();
        uint32_t getInstret();

        uint32_t getHartID();

        void setParkStatus(bool i, ParkReason r);
        bool isParked() const { return parked; }
        ParkReason getParkReason() const {return reason;}

        void incrementCycle();

        // Used to see if CSRs exitst and are usable.
        static bool validCSR(uint16_t address);
        static bool readOnlyCSR(uint16_t address);
        
        

    private:
        //each hart gets its own 32 registers
        Registers registers;

        //part of the hart
        uint32_t pc;
        uint32_t hartID;

        //These are part of what would be the CSRs
        uint32_t satp;

        uint64_t cycle;
        uint64_t time;
        uint64_t instret;

        //used for satp reading and writing
        bool mmuEnabled; 

        bool parked = false;
        ParkReason reason = ParkReason::None;
};
