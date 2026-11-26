#include "machine_controller.hpp"
#include "memorySystem.hpp"
#include "config.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        Config configuration = configuration.parseConfig(argc, argv);

        machineController machine(configuration);
        machine.loadProgram(configuration.i);

         
        return machine.run().value();
    }
    catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    catch (...) {
        std::cerr << "error: unknown failure\n";
        return 1;
    }

}