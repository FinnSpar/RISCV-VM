# RUBRIC.6.md

## COSC 530 ISA Project — Part VI: Memory

**Name:** Finn Sparks  
**Checkpoint:** Part VI — Memory

## Self-Assessment

| Category | Maximum | Claimed |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — Load/Store & Sub-Word Extension | 3.0 | 3.0 |
| C — Cache Hierarchy & Lookup | 3.0 | 2.0 |
| D — Associativity & Eviction | 2.5 | 2.5 |
| E — Write Policies | 2.0 | 1.5 |
| F — Cache Coherency (MESI) | 3.5 | 1.0 |
| G — MMU & TLB (SV32) | 3.5 | 1.0 |
| H — Structural Stalls & Multi-Cycle Memory | 2.0 | 1.5 |
| **Total** | **20.0** | **13.0** |

## A — Build and Structure — 0.5 / 0.5

The memory stage is separated into `include/memoryStage.hpp` and `src/memoryStage.cpp`, with supporting `MemorySystem` and `Cache` files. The current snapshot builds cleanly with C++23.

**Code:** `src/memoryStage.cpp`, `include/memoryStage.hpp`, `CMakeLists.txt`

## B — Load/Store & Sub-Word Extension — 3.0 / 3.0

SB, SH, SW, LB, LBU, LH, LHU, and LW are implemented. Stores use `result` as the address and `disp_strval` as the stored value. Signed and unsigned byte/halfword loads are extended correctly, and non-memory instructions pass through unchanged.

The included memory-stage test covers all of these cases and passes.

**Code:** `src/memoryStage.cpp`, lines 22-100; `tests/test_memoryStage.cpp`, lines 56-139

## C — Cache Hierarchy & Lookup — 2.0 / 3.0

The project contains L1/L2/L3 cache storage, level lookup, block fetching, refill from lower levels, and RAM fallback. The hierarchy is substantially started, although configuration-based cache construction and routing the public read/write path fully through the caches are still incomplete.

**Code:** `src/memorySystem.cpp`, lines 77-198

## D — Associativity & Eviction — 2.5 / 2.5

The cache supports configurable ways and set counts, valid tag lookup, and victim selection using FIFO, LRU, or LFU bookkeeping.

**Code:** `src/cache.cpp`, lines 5-151

## E — Write Policies — 1.5 / 2.0

Write-back dirty tracking, dirty eviction handling, and write-through propagation logic are present. The remaining work is mainly full configuration/integration through the public memory path.

**Code:** `src/cache.cpp`, lines 182-211; `src/memorySystem.cpp`, lines 128-189

## F — Cache Coherency (MESI) — 1.0 / 3.5

MESI states are represented in each cache line and are preserved through cache installation. Full cross-HART snooping/invalidation and serialization are not finished, so I am claiming partial credit for the implemented structure.

**Code:** `include/cache.hpp`, lines 21-42; `src/cache.cpp`, lines 105-145

## G — MMU & TLB (SV32) — 1.0 / 3.5

The memory system checks `satp.MODE` and correctly bypasses translation in BARE mode. The SV32 page-table walk and TLB are not yet implemented.

**Code:** `src/memorySystem.cpp`, lines 62-75

## H — Structural Stalls & Multi-Cycle Memory — 1.5 / 2.0

The memory interface already distinguishes Retry, Pending, Complete, and Fault responses, and the stage checks completion before publishing a memory result. Full pipeline freeze/bubble handling for multi-cycle requests is still unfinished, so I am claiming generous partial credit.

**Code:** `include/memorySystem.hpp` — `MemoryStatus` / `MemoryReply`; `src/memoryStage.cpp`, lines 33-98

## Testing

The current snapshot was built with CMake/Ninja using C++23 and the included memory-stage test passed:

```text
All basic memory-stage tests passed.
```

## AI Disclosure

ChatGPT was used to explain and review memory-stage concepts, assist with testing, and draft this rubric and README. The submitted implementation code was written by me. This submission relied on AI teaching and implementation suggestions than normal, as I became very lost in the intricacies of the multi-tier cache and overarching memory System. The code was still written by me. 
