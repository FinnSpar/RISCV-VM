#include <iostream>

#include "memory.hpp"
#include "registers.hpp"

int main()
{
    std::cout << "Hello World!" << std::endl;
    Memory mem(1024); // Create a Memory object with 1024 bytes

    mem.write(0, 4, 0);
    uint32_t test = mem.read(1, 20);
    std::cout << test << std::endl;
    return 0;
}