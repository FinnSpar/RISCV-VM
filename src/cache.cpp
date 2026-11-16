#include "cache.hpp"

#include <stdexcept>

Cache::Cache(std::size_t capacityBytes, std::size_t blockSizeBytes,std::size_t ways, ReplacementPolicy replacementPolicy, WritePolicy writePolicy)
    : blockSize(blockSizeBytes), ways(ways), setCount(0), replacementPolicy(replacementPolicy), writePolicy(writePolicy){

    // Reject zero values before doing division or remainder operations.
    if(capacityBytes == 0 || blockSize == 0 || ways == 0){
        throw std::invalid_argument("Cache capacity, block size, and ways all must be greater than zero, at least one is not");
    }

    // A power of two has exactly one bit set.
    if((blockSize & (blockSize - 1)) != 0){
        throw std::invalid_argument("Cache block size must be a power of two");
    }

    // The cache must hold a whole number of blocks.
    if(capacityBytes % blockSize != 0){
        throw std::invalid_argument("Cache capacity must be divisible by block size");
    }

    std::size_t lineCount = capacityBytes / blockSize;

    // Every set must contain the requested number of ways.
    if(ways > lineCount || lineCount % ways != 0){
        throw std::invalid_argument(
            "Cache line count must be divisible by ways"
        );
    }

    setCount = lineCount / ways;

    // Allocate the sets, their ways, and each line's byte storage.
    sets.resize(setCount);

    for(std::size_t set = 0; set < setCount; set++){
        sets[set].resize(ways);

        for(std::size_t way = 0; way < ways; way++){
            sets[set][way].data.resize(blockSize, 0);
        }
    }
}

CacheLine* Cache::findLine(uint64_t physicalAddress){
    uint64_t num = physicalAddress / blockSize;
    std::size_t setIndex = num % setCount;
    uint64_t tag = num / setCount;

    for(std::size_t way = 0; way < ways; way++){
        CacheLine& line = sets[setIndex][way];

        if(line.state != MESIState::Invalid && line.tag == tag){
            return &line;
        }
    }

    // Uh oh if you end up here
    return nullptr;
}

CacheLine& Cache::chooseVictim(std::size_t setIndex){
    
    // Use an empty slot before replacing a valid block.
    for(std::size_t way = 0; way < ways; way++){
        if(sets[setIndex][way].state == MESIState::Invalid){
            return sets[setIndex][way];
        }
    }

    std::size_t victim = 0;

    for(std::size_t way = 1; way < ways; way++){
        const CacheLine& candidate = sets[setIndex][way];
        const CacheLine& selected = sets[setIndex][victim];

        switch(replacementPolicy){
        case ReplacementPolicy::FIFO:
            if(candidate.insertedAt < selected.insertedAt){
                victim = way;
            }
            break;

        case ReplacementPolicy::LRU:
            if(candidate.lastUsedAt < selected.lastUsedAt){
                victim = way;
            }
            break;

        case ReplacementPolicy::LFU:
            if(candidate.useCount < selected.useCount){
                victim = way;
            }else if(candidate.useCount == selected.useCount && candidate.insertedAt < selected.insertedAt){
                victim = way;
            }
            break;
        }
    }

    return sets[setIndex][victim];
}


CacheEviction Cache::installBlock(uint64_t physicalAddress, const std::vector<uint8_t>& data, MESIState state){

    if(data.size() != blockSize){
        throw std::invalid_argument("Cache fill must contain one full block");
    }else if(state == MESIState::Invalid){
        throw std::invalid_argument("Cannot install a bad/invalid cache block");
    }else if(findLine(physicalAddress) != nullptr){
        // A check to make sure that you do not overwrite an existing copy
        throw std::logic_error("Cache block is already there");
    }

    uint64_t blockNumber = physicalAddress / blockSize;
    std::size_t setIndex = blockNumber % setCount;
    uint64_t tag = blockNumber / setCount;

    CacheLine& victim = chooseVictim(setIndex);
    CacheEviction eviction;

    if(victim.state != MESIState::Invalid){
        // Reconstruct the OLD block's address using its tag and set.
        eviction.address =
            (victim.tag * setCount + setIndex) * blockSize;

        // Copy the old bytes and bookkeeping before overwriting the slot
        eviction.line = victim;
    }

    victim.data = data;
    victim.tag = tag;
    victim.dirty = false;
    victim.state = state;

    accessCounter++;
    victim.insertedAt = accessCounter;
    victim.lastUsedAt = accessCounter;

    // Installation alone is not a processor access.
    victim.useCount = 0;

    return eviction;
}

void Cache::recordAccess(CacheLine& line){
    accessCounter++;
    line.lastUsedAt = accessCounter;
    line.useCount++;
}

bool Cache::read(uint64_t physicalAddress, uint8_t size, uint32_t& value){
    if(size != 1 && size != 2 && size != 4){
        throw std::invalid_argument("Cache read size must be 1, 2, or 4");
    }

    std::size_t offset = physicalAddress % blockSize;

    // MemorySystem splits access that crosses a block boundary
    if(size > blockSize - offset){
        throw std::invalid_argument("Cache read crosses a block boundary");
    }

    CacheLine* line = findLine(physicalAddress);

    if(line == nullptr){
        return false;
    }

    value = 0;

    // Assemble bytes in little-endian order.
    for(uint8_t i = 0; i < size; i++){
        value |= static_cast<uint32_t>(line->data[offset + i]) << (8 * i);
    }

    recordAccess(*line);
    return true;
}

bool Cache::write(uint64_t physicalAddress, uint8_t size, uint32_t value){
    if(size != 1 && size != 2 && size != 4){
        throw std::invalid_argument("Cache write size must be 1, 2, or 4");
    }

    std::size_t offset = physicalAddress % blockSize;

    // MemorySystem splits access that crosses a block boundary
    if(size > blockSize - offset){
        throw std::invalid_argument("Cache write crosses a block boundary!!");
    }

    CacheLine* line = findLine(physicalAddress);

    if(line == nullptr){
        return false;
    }

    // MemorySystem must obtain write permission before calling this.
    for(uint8_t i = 0; i < size; i++){
        line->data[offset + i] = static_cast<uint8_t>((value >> (8 * i)) & 0xFF);
    }

    if(writePolicy == WritePolicy::WriteBack){
        line->dirty = true;
    }

    // Write-through forwarding is handled by MemorySystem
    recordAccess(*line);
    return true;
}

std::size_t Cache::getBlockSize() const{
    return blockSize;
}

WritePolicy Cache::getWritePolicy() const{
    return writePolicy;
}