#pragma once

#include <cstdint>
#include <vector>
#include <cstddef>


enum class ReplacementPolicy {
    FIFO,
    LRU,
    LFU
};

enum class WritePolicy {
    WriteThrough,
    WriteBack
};



enum class MESIState {
    Invalid,
    Shared,
    Exclusive,
    Modified
};

// One cache slot holding a block of bytes and its bookkeeping
struct CacheLine {
    uint64_t tag = 0;
    std::vector<uint8_t> data;

    // Tracks updates that must be written to the next level
    bool dirty = false;

    // A line is valid whenever its state is not Invalid
    MESIState state = MESIState::Invalid;

    // Replacement-policy bookkeeping.
    uint64_t insertedAt = 0; // FIFO: when the block entered this cache
    uint64_t lastUsedAt = 0; // LRU: when the block was last accessed
    uint64_t useCount = 0;   // LFU: how often the block has been accessed
};

// Keeps the data of a line that is evicted so that MemorySystem can decide what to do with it 
struct CacheEviction {
    uint64_t address = 0;
    CacheLine line;
};

class Cache {
    friend class MemorySystem;
    private:
        std::size_t blockSize;
        std::size_t ways;
        std::size_t setCount;
        uint64_t accessCounter = 0;

        ReplacementPolicy replacementPolicy;
        WritePolicy writePolicy;

        // Each outer entry is a set
        std::vector<std::vector<CacheLine>> sets;

        CacheLine* findLine(uint64_t physicalAddress);

        // Find out who to evict
        CacheLine& chooseVictim(std::size_t setIndex);

        void recordAccess(CacheLine& line);

    public:
        Cache(std::size_t capacityBytes, std::size_t blockSizeBytes, std::size_t ways, ReplacementPolicy replacementPolicy, WritePolicy writePolicy);

        // Adds a block to the cache as well as saves the one it is evicting 
        CacheEviction installBlock(uint64_t physicalAddress, const std::vector<uint8_t>& data, MESIState state);

        bool read(uint64_t physicalAddress, uint8_t size, uint32_t& value);
        bool write(uint64_t physicalAddress, uint8_t size, uint32_t value);

        std::size_t getBlockSize() const;
        WritePolicy getWritePolicy() const;
};
