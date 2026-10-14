#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "memory.hpp"
#include "hart.hpp"


/**
 * This is the ELf header struct which only contains the
 * part of the file header that should be saved for later use.
 */
struct ELFHeader{
    uint32_t eEntry;
    uint32_t ePhoff;
    uint16_t ePhentsize;
    uint16_t ePhnum;


};

/** This is the struct for alll usefull Program Header values.
  * All of these will be updated for each header declared.
  */
struct ProgramHeader{
    uint32_t p_type; 
    uint32_t p_offset; 
    uint32_t p_vaddr;
    uint32_t p_filesz;
    uint32_t p_memsz;
    uint32_t p_paddr;
    uint32_t p_flags;
    uint32_t p_align;
};


//function to take in and read the ELF file, and parses the values
//of the ELF header into the struct. 
ELFHeader parseELFHeader(const std::string& file);

//Returns a vector of program header structs that are populated by the ELF file starting
//at the given offset.
std::vector<ProgramHeader> parseProgramHeader(const std::string& file, const ELFHeader& h);


//writes the Program headers into the machine memory. 
void loadELF(const std::string& file, const std::vector<ProgramHeader>& headers, Memory& mem);


//to be called last, sets the program counter to the value given at header.e_entry.
void setEntryPoint(Hart& hart, const ELFHeader& header);