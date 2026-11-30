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
#include <unordered_map>

// This Enum class identifies what time of memory operation the CPU is requesting
// For something like Sv32, translate() needs to know why the processor is accessing that memory
// MemorySystem can apply the correct permissions and operation-specific behavior
// 
// AccessKind describes what kind of access is being requested, while memop describes 
/// the specific memory operation decoded from an instruction.
enum class AccessKind {
    Fetch,
    Load,
    Store,
    Atomic,
    LoadReserved,
    StoreConditional
};


// Enum class that tells the pipeline what happened to a memory request.
// AccessKind describes what the processor wants to do, MemoryStatus describes what happened when it tried.
enum class MemoryStatus {
    Retry,
    Pending,
    Complete,
    Fault
};

// Packages all of the info needed to request a memory operation.
// Currently, Read()  has just parameters, so this is left unused for now
struct MemoryRequest {
    AccessKind kind = AccessKind::Load; // What type is requested

    uint32_t address = 0;   // Memory being accessed
    uint32_t value = 0;     // The data being written to, may not be used
    uint8_t size = 0;       // Number of bytes being accessed   
};

// Struct that returns the result of a memory operation back to the memory stage.
//
struct MemoryReply{
    MemoryStatus status; //Tells the stage how the memory operation went. 
    uint32_t data = 0; // This contains the data retrieved from the operation, when applicable. 
    ParkReason fault = ParkReason::None; // This is for page table walking and address translation.
};


/**
 * MemorySystem is the coordinator and the one in charge for memory accesses between the CPU, Cache tiers, and RAM.
 * It manages each hart's private (l1 and l2) caches and also the shared l3 cache. 
 * It is MemorySystem's job to handle cache hits and misses, block fills from memory, and stores/evictions. 
 * 
 * It also (will) provides virtual-to-physical address translation and access validation. 
 * This allows the pipeline to read and write memory without needing to manage the underlying memory.
 * 
 * There is one memory system for the whole program. As harts are spun up, they have their own l1 and l2
 * cache, corresponding to their index in the vector. 
 */
class MemorySystem {
    private:
        Memory& ram; //access to the machine memory

        // Each hart owns its L1/L2. All harts share L3.
        std::vector<std::unique_ptr<Cache>> l1;
        std::vector<std::unique_ptr<Cache>> l2;
        std::unique_ptr<Cache> l3;

        //This tracks how many cache levels the MemorySystem is configured to use.
        // 0	No caches; access RAM directly
        // 1	L1 enabled
        // 2	L1 and L2 enabled
        // 3	L1, L2, and L3 enabled
        uint32_t levels = 0;

        // Protects shared memory-system state from concurrent
        // accesses by multiple host threads.
        std::mutex memoryMutex;

        // Reservations for each hart. Mapped from HartId to the word's physical address. 
        std::unordered_map<uint32_t, uint32_t> reserves;

        // Translates a virtual address into a physical address using the hart's memory configuration. 
        // Uses the access type to determine the required permissions for the requested operation.
        // Returns the physical address and whether it faultled
        ParkReason translate(uint32_t address, Hart& hart, AccessKind kind, uint64_t& physAddress);

        // Returns the cache associated with the specified hart and level.
        // L1 and L2 are private to each hart, while L3 is shared.
        // Returns nullptr when the requested cache level is disabled.
        Cache* getCache(uint32_t hartID, uint32_t level);

        // This is used to check if the requested physical address fits within 
        // the available RAM space. This prevents out of bound memory access
        void checkRange(uint64_t address, std::size_t size);

        // This function reads the reqested bytes though the cache higherarchy, starting at the specified level.
        // Also handles cache misses by accessing lower levels of cache or RAM if nessisary. 
        void readBytes(uint32_t hartID, uint32_t level,uint64_t address, uint8_t* data, std::size_t size);

        // Writes the requested bytes though the cache higherarchy, starting at the specified level. 
        // Coordinates cache updates and propigation to lower memory levels according to the write policy.
        void writeBytes(uint32_t hartID, uint32_t level, uint64_t address, const uint8_t* data, std::size_t size);
        
        //Ensures the block containing the given address is present in the specified cache. 
        // It will also do fetching and installing if it is necessary.
        CacheLine& fetchBlock(uint32_t hartID, uint32_t level, uint64_t address);

        //makes cache from config file info.
        //std::unique_ptr<Cache> makeCache(uint32_t capacity, uint32_t blockExponent, const std::string& type, const std::string& replacement, const std::string& write);

        // The caller needs to already hold the memory mutex, these cannot lock themselves.
        // If you did not have these, two public functions would try to write and stall out. 
        MemoryReply lockedRead(uint32_t address, uint8_t size, Hart& hart, AccessKind kind);
        MemoryReply lockedWrite(uint32_t address, uint8_t size, uint32_t value, Hart& hart);

    public:
        // Keeps your existing RAM-only tests working.
        MemorySystem(Memory& m);

        // Uses the settings loaded from the configuration file. Needs to have makeCache completed.
        ///MemorySystem(Memory& m, const Config& config);

        // Handles a read request by translating the address, validating
        // the access, and retrieving the requested bytes through the
        // cache hierarchy or RAM. Returns the data and operation status.
        MemoryReply read(uint32_t address, uint8_t size, Hart& hart, AccessKind kind);

        // Handles a write request by translating the address, validating
        // the access, and writing the value through the cache hierarchy
        // according to its write policies. Returns the operation status.
        MemoryReply write(uint32_t address, uint8_t size, uint32_t value, Hart& hart);

        //Called to actually run the atomic opperation.
        MemoryReply atomic(uint32_t address, uint8_t funct5, uint32_t value, Hart& hart);
};