#include "memorySystem.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <algorithm>


MemorySystem::MemorySystem(Memory& memory) : ram(memory){
}

/*
MemorySystem::MemorySystem(Memory& memory, const Config& config): ram(memory), levels(config.cL){
    //This will use the config file
}
*/

// Handles a read request by translating the address, validating
// the access, and retrieving the requested bytes through the
// cache hierarchy or RAM. Returns the data and operation status.
MemoryReply MemorySystem::read(uint32_t address, uint8_t size, Hart& hart, AccessKind kind){
   
    // Translating the address.
    uint64_t physicalAddress = translate(address, hart, kind);

    // The current RAM interface accepts only 32-bit addresses, validating the address 
    if (physicalAddress > std::numeric_limits<uint32_t>::max()) {
        throw std::out_of_range("Physical address exceeds RAM interface range");
    }

    //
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

    if(kind == AccessKind::Atomic){
        // Implement this
    }

    if (mode == 0) {
        return address;
    }

    throw std::runtime_error("SV32 translation!!! need to do that");
}

Cache* MemorySystem::getCache(uint32_t hartID, uint32_t level){
    if(level >= levels){
        return nullptr;
    }else if(level == 0){
        return l1.at(hartID).get();
    }else if(level == 1){
        return l2.at(hartID).get();
    }

    return l3.get();
}

void MemorySystem::checkRange(uint64_t address, std::size_t size){
    uint64_t ramSize = ram.getSize();
    uint64_t addressLimit = uint64_t{std::numeric_limits<uint32_t>::max()} + 1;

    if(address >= ramSize || size > ramSize - address || address >= addressLimit || size > addressLimit - address){
        throw std::out_of_range("Memory access is outside ram!");
    }
    // If you made it this far, the address in the range
}


void MemorySystem::readBytes(uint32_t hartID, uint32_t level, uint64_t address, uint8_t* data, std::size_t size){
    
    // Checks to make sure the address does not go out of memory range. 
    checkRange(address, size);

    // Gets the pointer to the cache that is requested.
    // A getter  
    Cache* cache = getCache(hartID, level);

    if(cache == nullptr){
        for(std::size_t i = 0; i < size; i++){
            data[i] = static_cast<uint8_t>(ram.read(static_cast<uint32_t>(address + i), 1));
        }
        return;
    }

    while(size > 0){
        std::size_t offset = address % cache->getBlockSize();
        std::size_t count  = std::min(size, cache->getBlockSize() - offset);

        CacheLine& line = fetchBlock(hartID, level, address);

        for(std::size_t i = 0; i < count; i++){
            data[i] = line.data[offset + i];
        }

        cache->recordAccess(line);
        address += count;
        data += count;
        size -= count;
    }
}

void MemorySystem::writeBytes(uint32_t hartID, uint32_t level, uint64_t address, const uint8_t* data, std::size_t size){
    checkRange(address, size);
    Cache* cache = getCache(hartID, level);

    if(cache == nullptr){
        for(std::size_t i = 0; i < size; i++){
            ram.write(static_cast<uint32_t>(address + i), 1, data[i]);
        }
        return;
    }

    while(size > 0){
        std::size_t offset = address % cache->getBlockSize();
        std::size_t count = std::min(size, cache->getBlockSize() - offset);
        CacheLine& line = fetchBlock(hartID, level, address);

        for(std::size_t i = 0; i < count; i++){
            line.data[offset + i] = data[i];
        }

        cache->recordAccess(line);
        if(cache->getWritePolicy() == WritePolicy::WriteBack){
            line.dirty = true;
        }else{
            writeBytes(hartID, level + 1, address, data, count);
        }

        address += count;
        data += count;
        size -= count;
    }
}

CacheLine& MemorySystem::fetchBlock(uint32_t hartID, uint32_t level, uint64_t address){
    Cache* cache = getCache(hartID, level);
    
    if(cache != nullptr){
        CacheLine* line = cache->findLine(address);
        if(line != nullptr){
            return *line;
        }else{
            std::size_t blockSize = cache->getBlockSize();
            uint64_t blockStart = address - (address % blockSize);
            uint64_t limit = std::min(ram.getSize(), uint64_t{std::numeric_limits<uint32_t>::max()} + 1);
            
            if(blockStart >= limit){
                throw std::out_of_range("Cache block is outside of Ram");
            }

            std::size_t max = std::min<std::size_t>(blockSize, limit - blockStart);

            std::vector<uint8_t> data(blockSize, 0);

            readBytes(hartID, level + 1, blockStart, data.data(), max);

            CacheEviction install = cache->installBlock(blockStart, data, MESIState::Shared);

            if(install.line.state != MESIState::Invalid && install.line.dirty){
                std::size_t writeSize = static_cast<std::size_t>(std::min<uint64_t>(install.line.data.size(), limit - install.address));

                writeBytes(hartID, level + 1, install.address, install.line.data.data(), writeSize);
            }
                
            return *cache->findLine(address);

        }
    }else{
        throw std::logic_error("There was no cache to be fetched.");
    }

}

/*
std::unique_ptr<Cache> MemorySystem::makeCache(uint32_t capacity, uint32_t blockExponent, const std::string& type, const std::string& replacement, const std::string& write){
 // Need to finish this
}
*/