# RISKV-VM
A multithreaded RV32 virtual machine with a five-stage pipeline, ELF loading, registers/CSRs, instruction decoding/execution, memory, hazards/forwarding, branch prediction, caches, virtual memory/TLB, and multiple HARTs.


how to compile and run: 
    cmake --build build
    .\build\ISAProject.exe


Conventions:

class MemoryManager {
public:
    void readMemory();
    uint32_t getValue() const;

private:
    uint32_t memorySize;
    bool enabled;

    cont MAX_SIZE;
};