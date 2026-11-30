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
MemoryReply MemorySystem::lockedRead(uint32_t address, uint8_t size, Hart& hart, AccessKind kind){
   
    // Translating the address.
    uint64_t physicalAddress;
    ParkReason result = translate(address, hart, kind, physicalAddress);
    if(result != ParkReason::None){
        return {MemoryStatus::Fault, 0, result}; // if the translate failed, park the hart
    }
    if(physicalAddress + 4 > ram.getSize()){
        return{MemoryStatus::Fault, 0, ParkReason::AccessFault}; //the address reaches outside of memory
    }

    uint32_t data = ram.read(static_cast<uint32_t>(physicalAddress), size);
    return MemoryReply{MemoryStatus::Complete, data};
}

MemoryReply MemorySystem::lockedWrite(uint32_t address, uint8_t size, uint32_t value, Hart& hart){
    uint64_t physicalAddress;
    ParkReason result = translate(address, hart, AccessKind::Store, physicalAddress);

    if(result != ParkReason::None){
        return {MemoryStatus::Fault, 0, result}; // if the translate failed, park the hart
    }
    if(physicalAddress + 4 > ram.getSize()){
        return{MemoryStatus::Fault, 0, ParkReason::AccessFault}; //the address reaches outside of memory
    }

    ram.write(static_cast<uint32_t>(physicalAddress), size, value);

    uint32_t word = physicalAddress & ~0x3u; // Just written
    uint32_t writer = hart.getHartID(); //what hart just wrote it.

    std::erase_if(reserves, [&](const auto& e){
        return (e.first != writer) && (e.second == word);
    });

    // Stores return completion status; the data field is unused.
    return MemoryReply{MemoryStatus::Complete, 0};
}

MemoryReply MemorySystem::read(uint32_t address, uint8_t size, Hart& hart, AccessKind kind){
    std::lock_guard<std::mutex> lock(memoryMutex);
    return lockedRead(address, size, hart, kind);
}

MemoryReply MemorySystem::write(uint32_t address, uint8_t size, uint32_t value, Hart& hart){
    std::lock_guard<std::mutex> lock(memoryMutex);
    return lockedWrite(address, size, value, hart);
}


//Used before the writing of the phyical address in translate to see if it is allowed.
static bool allowed(uint32_t pte, AccessKind kind){
    switch (kind){
        case AccessKind::Fetch: 
            return (pte >> 3) & 1; // needs X
        case AccessKind::Load:
        case AccessKind::LoadReserved:
            return (pte >> 1) & 1; // needs R
        case AccessKind::Store:
        case AccessKind::Atomic:
        case AccessKind::StoreConditional:
            return (pte >> 2) & 1; // needs W
        default:
            return 0;
    }
}

ParkReason MemorySystem::translate(uint32_t address, Hart& hart, AccessKind kind, uint64_t& physAddress){
    uint32_t satp = hart.readCSR(0x180);
    uint32_t mode = satp >> 31;

    //If satp is off, return the phys address
    if (mode == 0) {
        physAddress = address;
        return ParkReason::None;
    }
    
    //Setting the reasn as to why there was a fault.
    ParkReason reason;
    switch (kind){
    case AccessKind::Fetch:
        reason = FetchPageFault;
        break;
    case AccessKind::Load:
    case AccessKind::LoadReserved:
        reason = LoadPageFault;
        break;
    case AccessKind::Store:
    case AccessKind::Atomic:
    case AccessKind::StoreConditional:
        reason = AmoStorePageFault;
        break;
    default:
        break;
    }
    
    //Splitting up the Virtual address
    uint16_t vpn1 = address >> 22; // level 1 table index
    uint16_t vpn0 = (address >> 12) & 0x3FF; // level 0 table index
    uint16_t offset = address & 0xFFF; // position inside the page

    uint64_t root =  (static_cast<uint64_t>(satp) & 0x3FFFFF) * 4096; 

    // Level 1
    uint64_t tempAddress = root + vpn1*4;
    //Check to make sure it is not too big an address
    if(tempAddress + 4 > ram.getSize()){
        return ParkReason::AccessFault;
    }

    uint32_t pte = ram.read(tempAddress, 4);
    uint32_t ppn = pte >> 10;

    bool V = pte & 1;            // valid
    bool R = (pte >> 1) & 1;     // readable
    bool W = (pte >> 2) & 1;    // writable
    bool X = (pte >> 3) & 1;    // executable

    // Checking the valid tag
    if(!V){
        return reason;
    }
    
    if(W && !R){
        return reason;
    }
    // Leaf Check
    if(R || X){ // This is the 4 MiB super-page
        if((ppn & 0x3FF)  != 0){  // The superpage is not 4 Mib aligned.
            return reason;
        }
        if(allowed(pte, kind)){
            physAddress = ((static_cast<uint64_t>(ppn) >> 10) << 22) | (vpn0 << 12) | offset; //Building the address
        }else{
            return reason;
        }
        return ParkReason::None;
    }

    // Level 0
    tempAddress = static_cast<uint64_t>(ppn) * 4096 + vpn0 * 4;
    //Check to make sure it is not too big an address
    if(tempAddress + 4 > ram.getSize()){
        return ParkReason::AccessFault;
    }
    pte = ram.read(tempAddress, 4);
    ppn = pte >> 10;

    V = pte & 1;            // valid
    R = (pte >> 1) & 1;     // readable
    W = (pte >> 2) & 1;    // writable
    X = (pte >> 3) & 1;    // executable

    if(!V || !(R || X)){ // if not valid or not a leaf, 
        return reason;
    }

    if(W && !R){
        return reason;
    }

    if(allowed(pte, kind)){
        physAddress = (static_cast<uint64_t>(ppn) << 12) | offset; 
    }else{
        return reason;
    }
    return None;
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

MemoryReply MemorySystem::atomic(uint32_t address, uint8_t funct5, uint32_t value, Hart& hart){
    // Locking the mutex and finding the physical address
    // Atomic bc it locks at the top and keeps it locked.
    std::lock_guard<std::mutex> lock(memoryMutex);
    uint32_t hartID = hart.getHartID();
    uint64_t w;
    ParkReason result = translate(address, hart, AccessKind::Atomic, w);
    if(result != ParkReason::None){
        return {MemoryStatus::Fault, 0, result}; // if the translate failed, park the hart
    }
    if(w + 4 > ram.getSize()){
        return{MemoryStatus::Fault, 0, ParkReason::AccessFault}; //the address reaches outside of memory
    }
    uint32_t word = static_cast<uint32_t>(w) & ~3u;
    MemoryReply reply;

    if(funct5 == 0b00010){ // LR.W
        reply = lockedRead(address, 4, hart, AccessKind::Atomic);
        reserves[hartID] = word;
        return reply;

    }else if(funct5 == 0b00011){ // SC.W
        auto temp = reserves.find(hartID);
        if(temp != reserves.end() && (temp->second == word)){ //It has to both be in the reserves, and it has to equal word
            reply = lockedWrite(address, 4, value, hart);
            reserves.erase(hartID);
            return {MemoryStatus::Complete, 0}; //a manual memory reply 
        }else{
            reserves.erase(hartID);
            return {MemoryStatus::Complete, 1}; //Same idea, but it failed ad the value was present. 
        }
    }   

    //The rest of the atomic functions are simmilar and opperate on the same data,,
    //So we can do a switch statement.

    uint32_t oldVal = lockedRead(address, 4, hart, AccessKind::Atomic).data;
    uint32_t newVal = oldVal; //Just in case none of the cases hit.
    switch (funct5){
    case 0b00001: //amoswap
        newVal = value;
        break;
    case 0b00000: //amoadd
        newVal = oldVal + value;
        break;
    case 0b00100: //amoxor
        newVal = oldVal ^ value;
        break;
    case 0b01100: //amoand
        newVal = oldVal & value;
        break;
    case 0b01000: //amoor
        newVal = oldVal | value;
        break;
    case 0b10000: //amomin signed
        newVal = static_cast<int32_t>(std::min(static_cast<int32_t>(oldVal), static_cast<int32_t>(value)));
        break;
    case 0b10100: //amomax signed
        newVal = static_cast<int32_t>(std::max(static_cast<int32_t>(oldVal), static_cast<int32_t>(value)));
        break;
    case 0b11000: //amominu unsigned
        newVal = static_cast<uint32_t>(std::min(static_cast<uint32_t>(oldVal), static_cast<uint32_t>(value)));
        break;
    case 0b11100: //amomaxu unsigned
        newVal = static_cast<uint32_t>(std::max(static_cast<uint32_t>(oldVal), static_cast<uint32_t>(value)));
        break;
    default:
        break;
    }
    //Preforming the memory opperation.
    lockedWrite(address, 4, newVal, hart);
    // Rd will get the old value here
    return {MemoryStatus::Complete, oldVal};
}

/*
std::unique_ptr<Cache> MemorySystem::makeCache(uint32_t capacity, uint32_t blockExponent, const std::string& type, const std::string& replacement, const std::string& write){
 // Need to finish this
}
*/