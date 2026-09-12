#include <iostream>

#include "memory.hpp"
#include "registers.hpp"
#include "config.hpp"

int main(int argc, char* argv[]){
    
    Config config;
    config = config.Config::parseConfig(argc, argv);

    
    Memory mem(1024);

    testMem(mem);
    dumpMem(mem, 0, 64);


    return 0;
}