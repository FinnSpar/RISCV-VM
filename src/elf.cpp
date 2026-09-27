#include "elf.hpp"
#include "memory.hpp"
#include <fstream>
#include <vector>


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
    }

    //read the entire elf header into a buffer, byte-by-byte
    uint8_t buffer[52];
    ELFFile.read(reinterpret_cast<char*>(buffer), 52);
    
    if (!ELFFile) {
        throw std::runtime_error("ELF header is incomplete or could not be read");
    }

    //checks the first 4 bytes to make sure that it is indeed an ELF file. 
    if(!(buffer[0] == 0x7f && buffer[1] == 0x45 && buffer[2] == 0x4C && buffer[3] == 0x46)){
        throw std::runtime_error("Invalid ELF magic");
    }

    //checks to make sure that file is an ececutable.
    if(!(buffer[16] == 0x02 && buffer[17] == 0x00)){
        throw std::runtime_error("ELF file is not an executable");
    }

    //cheks that the ELF is made specifially for RISC-V
    if(!(buffer[18] == 0xF3 && buffer[19] == 0x00)){
        throw std::runtime_error("ELF file is not RISC-V");
    }    

    //checks if the ELF file is for 32 bit architecture
    if(!(buffer[4] == 0x01)){
        throw std::runtime_error("ELF file is not 32 bit");
    }    

    //chcks to make sure ELF file is little endian
    if(!(buffer[5] == 0x01)){
        throw std::runtime_error("ELF file is not little endian");
    }

    //checks if version == 1
    if(!(buffer[20] == 0x01 && buffer[21] == 0x00 && buffer[22] == 0x00 && buffer[23] == 0x00)){
        throw std::runtime_error("ELF file is not correct version.");        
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
    uint16_t value = 0;
    value |= static_cast<uint16_t>(buffer[42]);
    value |= static_cast<uint16_t>(buffer[43]) << 8;
    head.ePhentsize = value;

    //adding e_phnum
    value = 0;
    value |= static_cast<uint16_t>(buffer[44]);
    value |= static_cast<uint16_t>(buffer[45]) << 8;
    head.ePhnum = value;

    ELFFile.close();
    return head;
}

std::vector<ProgramHeader> parseProgramHeader(const std::string& file, const ELFHeader& h){
    std::ifstream ELFFile(file, std::ios::binary);
    if (!ELFFile.is_open()) {
        throw std::runtime_error("Could not open ELF file");
    }

    if (h.ePhentsize != 32) {
        throw std::runtime_error("Unsupported program header size");
    }   

    std::vector<ProgramHeader> headers;

    ELFFile.seekg(h.ePhoff, std::ios::beg);
    if (!ELFFile) {
        throw std::runtime_error("Could not seek to program header table");
    }

    for(uint32_t i = 0; i < h.ePhnum; i++){
        ProgramHeader header;

        
        uint8_t buffer[32];
        ELFFile.read(reinterpret_cast<char*>(buffer), 32);
    
        if (!ELFFile) {
            throw std::runtime_error("Program header is incomplete or could not be read");
        }

        uint32_t value = 0;

        value |= static_cast<uint32_t>(buffer[0]);
        value |= static_cast<uint32_t>(buffer[1]) << 8;
        value |= static_cast<uint32_t>(buffer[2]) << 16;
        value |= static_cast<uint32_t>(buffer[3]) << 24;
        header.p_type = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[4]);
        value |= static_cast<uint32_t>(buffer[5]) << 8;
        value |= static_cast<uint32_t>(buffer[6]) << 16;
        value |= static_cast<uint32_t>(buffer[7]) << 24;
        header.p_offset = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[8]);
        value |= static_cast<uint32_t>(buffer[9]) << 8;
        value |= static_cast<uint32_t>(buffer[10]) << 16;
        value |= static_cast<uint32_t>(buffer[11]) << 24;
        header.p_vaddr = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[12]);
        value |= static_cast<uint32_t>(buffer[13]) << 8;
        value |= static_cast<uint32_t>(buffer[14]) << 16;
        value |= static_cast<uint32_t>(buffer[15]) << 24;
        header.p_paddr = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[16]);
        value |= static_cast<uint32_t>(buffer[17]) << 8;
        value |= static_cast<uint32_t>(buffer[18]) << 16;
        value |= static_cast<uint32_t>(buffer[19]) << 24;
        header.p_filesz = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[20]);
        value |= static_cast<uint32_t>(buffer[21]) << 8;
        value |= static_cast<uint32_t>(buffer[22]) << 16;
        value |= static_cast<uint32_t>(buffer[23]) << 24;
        header.p_memsz = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[24]);
        value |= static_cast<uint32_t>(buffer[25]) << 8;
        value |= static_cast<uint32_t>(buffer[26]) << 16;
        value |= static_cast<uint32_t>(buffer[27]) << 24;
        header.p_flags = value;

        value = 0;
        value |= static_cast<uint32_t>(buffer[28]);
        value |= static_cast<uint32_t>(buffer[29]) << 8;
        value |= static_cast<uint32_t>(buffer[30]) << 16;
        value |= static_cast<uint32_t>(buffer[31]) << 24;
        header.p_align = value;

        if(header.p_type == 1){
            headers.push_back(header);
        }

    }
    return headers;
}

void loadELF(const std::string& file, const std::vector<ProgramHeader>& headers, Memory& mem){
    std::ifstream ELFFile(file, std::ios::binary);
    if (!ELFFile.is_open()) {
        throw std::runtime_error("Could not open ELF file");
    }

    for(uint32_t i = 0; i < headers.size(); i++){
        if(headers[i].p_memsz < headers[i].p_filesz){
            throw std::runtime_error("ELF segment p_memsz is smaller than p_filesz");
        }
        
        ELFFile.seekg(headers[i].p_offset, std::ios::beg);
        if (!ELFFile) {
            throw std::runtime_error("Could not seek to ELF segment");
        }

        //reading exactly p_filesz bytes, checking to make sure it read correctly.
        std::vector<uint8_t> buffer(headers[i].p_filesz);
        ELFFile.read(reinterpret_cast<char*>(buffer.data()), headers[i].p_filesz);

        if (!ELFFile) {
            throw std::runtime_error("The segment data does not exist");
        }

        if (headers[i].p_vaddr > mem.getSize() || headers[i].p_memsz > mem.getSize() - headers[i].p_vaddr) {
            throw std::out_of_range("ELF segment exceeds machine memory");
        }

        for(uint32_t j = 0; j < buffer.size(); j++){
            mem.write(headers[i].p_vaddr + j, 1, buffer[j]);
        }


        if(headers[i].p_memsz > headers[i].p_filesz){
            for(uint32_t f = headers[i].p_filesz; f < headers[i].p_memsz; f++){
                mem.write(headers[i].p_vaddr + f, 1, 0);
            }  
        }

    }

}