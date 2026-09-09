#include <iostream>

#include "memory.hpp"
#include "registers.hpp"

int main()
{
    Memory mem(1024);

    testMem(mem);
    dumpMem(mem, 0, 64);

    return 0;
}