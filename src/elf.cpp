#include "elf.hpp"
#include <fstream>


/**
 * This funciton will take in the name of the ELF file from the configuration
 * and parse through the header of the file. 
 * It will both check all of the functions of the file to make sure that it is
 * for the correct type of architecture as well as store the important information
 * in the ELFHeader class for later use.
 */
ELFHeader parseELFHeader(const std::string& file){
    //open the elf file
    std::ifstream ELFFile(file, std::ios::binary);
    if (!ELFFile.is_open()) {
        throw std::runtime_error("Could not open ELF file");
        return;
    }

    //read the entire elf header into a buffer, byte-by-byte
    uint8_t buffer[52];
    ELFFile.read(reinterpret_cast<char*>(buffer), 52);     

    //checks the first 4 bytes to make sure that it is indeed an ELF file. 
    if(!(buffer[0] == 0x7f && buffer[1] == 0x45 && buffer[2] == 0x4C && buffer[3] == 0x46)){
        throw std::runtime_error("Invalid ELF magic");
    }

    //checks to make sure that file is an ececutable.
    if(!(buffer[16] == 0x02 && buffer[17] == 0x00)){
        throw std::runtime_error("ELF file is not an executable");
    }

    //cheks that the ELF is made specifially for RISK-V
    if(!(buffer[18] == 0xF3 && buffer[19] == 0x00)){
        throw std::runtime_error("ELF file is not RISK-V");
    }    

    //checks if the ELF file is for 32 bit architecture
    if(!(buffer[4] == 0x02)){
        throw std::runtime_error("ELF file is not 32 bit");
    }    
    
    //if all the checks passed, then
    ELFHeader head;

    //adding e_entry 
    uint32_t address = 0;

    address |= static_cast<uint32_t>(buffer[24]);
    address |= static_cast<uint32_t>(buffer[25]) << 8;
    address |= static_cast<uint32_t>(buffer[26]) << 16;
    address |= static_cast<uint32_t>(buffer[27]) << 24;
    head.eEntry = address;

    //adding e_phoff
    address = 0;

    address |= static_cast<uint32_t>(buffer[28]);
    address |= static_cast<uint32_t>(buffer[29]) << 8;
    address |= static_cast<uint32_t>(buffer[30]) << 16;
    address |= static_cast<uint32_t>(buffer[31]) << 24;
    head.ePhoff = address;

    //adding e_phentsize
    uint8_t value = 0;
    value |= static_cast<uint32_t>(buffer[42]);
    value |= static_cast<uint32_t>(buffer[43]) << 8;
    head.ePhentsize = value;

    //adding e_phnum
    value = 0;
    value |= static_cast<uint32_t>(buffer[44]);
    value |= static_cast<uint32_t>(buffer[45]) << 8;
    head.ePhnum = value;

}