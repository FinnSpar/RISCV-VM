#pragma once
#include <cstdint>
#include <string>

struct ELFHeader{
    uint32_t eEntry;
    uint32_t ePhoff;
    uint16_t ePhentsize;
    uint16_t ePhnum;


};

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

ELFHeader parseELFHeader(const std::string& file);

std::vector<ProgramHeader> parseProgramHeader(const std::string& file, const ELFHeader& h);

void loadELF(const std::string& file, const std::vector<ProgramHeader>& headers, Memory& mem);