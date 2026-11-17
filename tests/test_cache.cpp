#include "cache.hpp"

#include <cassert>
#include <iostream>
#include <vector>

int main(){
    // One set, one way, one 16-byte block.
    Cache cache(
        16, 16, 1,
        ReplacementPolicy::FIFO,
        WritePolicy::WriteBack
    );

    uint32_t value = 0;

    // An empty cache must miss.
    assert(!cache.read(0, 4, value));

    std::vector<uint8_t> block(16, 0);
    block[0] = 0x78;
    block[1] = 0x56;
    block[2] = 0x34;
    block[3] = 0x12;

    CacheEviction first =
        cache.installBlock(0, block, MESIState::Exclusive);

    // Filling an empty slot should not evict a valid block.
    assert(first.line.state == MESIState::Invalid);

    bool hit = cache.read(0, 4, value);
    assert(hit);
    assert(value == 0x12345678);

    // Change one byte and check that neighboring bytes survive.
    hit = cache.write(1, 1, 0xAB);
    assert(hit);

    hit = cache.read(0, 4, value);
    assert(hit);
    assert(value == 0x1234AB78);

    // With only one slot, another block must replace the first.
    std::vector<uint8_t> replacement(16, 0);

    CacheEviction eviction =
        cache.installBlock(16, replacement, MESIState::Exclusive);

    assert(eviction.line.state != MESIState::Invalid);
    assert(eviction.address == 0);
    assert(eviction.line.dirty);
    assert(eviction.line.data[1] == 0xAB);

    hit = cache.read(0, 4, value);
    assert(!hit);

    hit = cache.read(16, 4, value);
    assert(hit);
    assert(value == 0);

    std::cout << "Cache lifecycle test passed.\n";
}