#include <iostream>

#include "memory.hpp"
#include "registers.hpp"
#include "config.hpp"
#include "debug.hpp"
#include "sign_extend.hpp"

int main(int argc, char* argv[]){
    
    Config mainConfiguration;
    mainConfiguration = mainConfiguration.parseConfig(argc, argv);

    printConfig(mainConfiguration);
    
    Memory mem(mainConfiguration.mem);

    //testMem(mem);
    dumpMem(mem, 0, 64);


    return 0;
}