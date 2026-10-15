#include "fetch.hpp"
#include "memory.hpp"

#include <cstdint>

void FetchStage::rising_edge(Hart& h, Memory& m){
    next.inst = m.read(h.getPC(), 4);
    nextPC = h.getPC() + 4;

    h.incrementInstret();
}