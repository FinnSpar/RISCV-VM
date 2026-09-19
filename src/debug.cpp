#include "debug.hpp"
#include "memory.hpp"
#include "config.hpp"

#include <iomanip>
#include <iostream>
#include <cstdint>


void dumpMem(Memory& mem, uint32_t start, uint32_t length){
    for (uint32_t i = 0; i < length; i++) {

        if (i % 16 == 0) {
            std::cout << '\n'
                      << std::hex
                      << std::setw(8)
                      << std::setfill('0')
                      << start + i
                      << ": ";
        }

        uint32_t byte = mem.read(start + i, 1);

        std::cout << std::setw(2)
                  << std::setfill('0')
                  << byte
                  << ' ';
    }

    std::cout << std::dec << '\n';
}

void printBits(uint32_t value) {
    for (int i = 31; i >= 0; --i) {
        std::cout << ((value >> i) & 1);

        if (i % 4 == 0 && i != 0) {
            std::cout << ' ';
        }
    }

    std::cout << '\n';
}


void printConfig(const Config& config){
    std::cout << std::boolalpha;
    std::cout << "===== CONFIG =====\n";

    std::cout << "f:     " << config.f << '\n';
    std::cout << "i:     " << config.i << '\n';
    std::cout << "o:     " << config.o << '\n';

    std::cout << "m:     " << config.m << '\n';
    std::cout << "a:     " << config.a << '\n';

    std::cout << "mem:   " << config.mem << '\n';
    std::cout << "harts: " << config.harts << '\n';
    std::cout << "hz:    " << config.hz << '\n';

    std::cout << "cL:    " << config.cL << '\n';

    std::cout << "c1:    " << config.c1 << '\n';
    std::cout << "c2:    " << config.c2 << '\n';
    std::cout << "c3:    " << config.c3 << '\n';

    std::cout << "cS1:   " << config.cS1 << '\n';
    std::cout << "cS2:   " << config.cS2 << '\n';
    std::cout << "cS3:   " << config.cS3 << '\n';

    std::cout << "cB1:   " << config.cB1 << '\n';
    std::cout << "cB2:   " << config.cB2 << '\n';
    std::cout << "cB3:   " << config.cB3 << '\n';

    std::cout << "cW1:   " << config.cW1 << '\n';
    std::cout << "cW2:   " << config.cW2 << '\n';
    std::cout << "cW3:   " << config.cW3 << '\n';

    std::cout << "cE1:   " << config.cE1 << '\n';
    std::cout << "cE2:   " << config.cE2 << '\n';
    std::cout << "cE3:   " << config.cE3 << '\n';

    std::cout << "cC:    " << config.cC << '\n';

    std::cout << "bp:    " << config.bp << '\n';
    std::cout << "bpD:   " << config.bpD << '\n';

    std::cout << "mmu:   " << config.mmu << '\n';

    std::cout << "tlb:   " << config.tlb << '\n';
    std::cout << "tlbE:  " << config.tlbE << '\n';

    std::cout << "==================\n";
}