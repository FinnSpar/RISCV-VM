#include "memorySystem.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

MemorySystem::MemorySystem(Memory& memory) : ram(memory) {
}

MemoryReply MemorySystem::read(uint32_t address, uint8_t size, Hart& hart, AccessKind kind){
    uint64_t physicalAddress = translate(address, hart, kind);

    // The current RAM interface accepts only 32-bit addresses.
    if (physicalAddress > std::numeric_limits<uint32_t>::max()) {
        throw std::out_of_range("Physical address exceeds RAM interface range");
    }

    uint32_t data = ram.read(static_cast<uint32_t>(physicalAddress), size);
    return MemoryReply{MemoryStatus::Complete, data};
}

MemoryReply MemorySystem::write(uint32_t address, uint8_t size, uint32_t value, Hart& hart){
    uint64_t physicalAddress = translate(address, hart, AccessKind::Store);

    if (physicalAddress > std::numeric_limits<uint32_t>::max()) {
        throw std::out_of_range("Physical address exceeds RAM interface range");
    }

    ram.write(static_cast<uint32_t>(physicalAddress), size, value);

    // Stores return completion status; the data field is unused.
    return MemoryReply{MemoryStatus::Complete, 0};
}

uint64_t MemorySystem::translate(uint32_t address, Hart& hart, AccessKind kind){
    uint32_t satp = hart.readCSR(0x180);
    uint32_t mode = satp >> 31;

    if (mode == 0) {
        return address;
    }

    throw std::runtime_error("SV32 translation!!! need to do that");
}