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
    uint32_t pType; 
    uint32_t pOffset; 
    uint32_t pVaddr;
    uint32_t pfilesz;
    uint32_t pMemsz;
    uint32_t p_paddr;
    uint32_t p_flags;
    uint32_t p_align;
};

ELFHeader parseELFHeader(const std::string& file);