#include <iostream>

#include "memory.hpp"
#include "registers.hpp"

int main()
{
    std::cout << "Hello World!" << std::endl;
    Memory mem(1024); // Create a Memory object with 1024 bytes
    return 0;
}