#pragma once

#include <cstdint>
#include "memory.hpp"
#include "hart.hpp"
#include "cache.hpp"
#include "config.hpp"

#include <memory>
#include <vector>
#include <mutex>
#include <string>
enum class AccessKind {
    Fetch,
    Load,
    Store,
    Atomic,
    LoadReserved,
    StoreConditional
};

enum class MemoryStatus {
    Retry,
    Pending,
    Complete,
    Fault
};

struct MemoryRequest {
    AccessKind kind = AccessKind::Load;

    uint32_t address = 0;
    uint32_t value = 0;
    uint8_t size = 0;
};

struct MemoryReply{
    MemoryStatus status;
    uint32_t data = 0;
};

class MemorySystem {
    private:
        Memory& ram;

        // Each hart owns its L1/L2. All harts share L3.
        std::vector<std::unique_ptr<Cache>> l1;
        std::vector<std::unique_ptr<Cache>> l2;
        std::unique_ptr<Cache> l3;

        uint32_t levels = 0;
        std::mutex memoryMutex;

        uint64_t translate(uint32_t address, Hart& hart, AccessKind kind);

        Cache* getCache(uint32_t hartID, uint32_t level);

        void checkRange(uint64_t address, std::size_t size);

        void readBytes(uint32_t hartID, uint32_t level,uint64_t address, uint8_t* data, std::size_t size);
        void writeBytes(uint32_t hartID, uint32_t level, uint64_t address, const uint8_t* data, std::size_t size);

        CacheLine& fetchBlock(uint32_t hartID, uint32_t level, uint64_t address);

        //makes cache from config file info.
        //std::unique_ptr<Cache> makeCache(uint32_t capacity, uint32_t blockExponent, const std::string& type, const std::string& replacement, const std::string& write);

    public:
        // Keeps your existing RAM-only tests working.
        MemorySystem(Memory& m);

        // Uses the settings loaded from the configuration file. Needs to have makeCache completed.
        ///MemorySystem(Memory& m, const Config& config);

        MemoryReply read(uint32_t address, uint8_t size, Hart& hart, AccessKind kind);

        MemoryReply write(uint32_t address, uint8_t size, uint32_t value, Hart& hart);
};