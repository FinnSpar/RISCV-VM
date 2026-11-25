# Memory stage implementation outline

For Finn's RISC-V VM — 14 November 2026

## 1. Goal and sources

Build `include/memoryStage.hpp` and `src/memoryStage.cpp` around one stable responsibility: **accept an executed instruction, request any required memory access, wait until it completes, and publish the instruction for writeback.**

This is an implementation plan, not finished C++ or a claim that the entire memory system already exists. Function and helper-type names below are recommendations unless identified as existing. The aim is to minimize later changes by settling the interfaces now; no outline can guarantee that integration will require no revisions.

Sources checked:

- Current accessible `RISKV-VM.zip`, version 2, modified November 12: `fetch.hpp`, `execute.hpp/.cpp`, `decode.hpp/.cpp`, `memory.hpp/.cpp`, `hart.hpp`, `instruction_utils.hpp/.cpp`, `sign_extend.hpp`, `config.hpp`, and `CMakeLists.txt`.
- [Part VI Grading Rubric: Memory](https://chatgpt.com/library?file_id=libfile_6c096a3edde08191ba77e0926ca05c41&account_id=personal), categories A–H, pages 1–5. The attached PDF was read directly.
- [ISA Project(2).pdf](https://chatgpt.com/library?file_id=libfile_a5fbd238577081919586e69d3b7a70f8&account_id=personal): memory and translation p. 6, SFENCE.VMA p. 8, clocking/locking pp. 13–15, pipeline fields pp. 19–20, memory stage pp. 24–25, hazards pp. 29–31, memory seam pp. 31–32.

**Source limitation:** `ISA Project(3).pdf` was not accessible or returned by title search. This outline uses the October 11 writeup above and the current attached Part VI rubric. Any newer instructor requirements should take priority.

## 2. Separate the stage from the memory system

| Component | Owns | Does not own |
|---|---|---|
| `memoryStage` | Instruction classification, active request, wait state, load extension, MEM/WB output, stall/fault requests | Cache arrays, page tables, raw RAM, register writes |
| Proposed `MemorySystem` | Shared access interface, routing, completion/latency, per-HART memory context | Pipeline latch updates |
| MMU/TLB | Address translation, permissions, translation cache and invalidation | Instruction result formatting |
| Cache hierarchy/coherence | Lookup, fills, eviction, write policies, MESI/directory operations | Decode or writeback |
| Existing `Memory` | Physical RAM storage and little-endian byte access | Guest virtual addresses |
| Pipeline controller | Freeze/advance decisions, squash priority, parking/restart, phase barriers | Cache implementation |
| Writeback | Architectural register writes and later system-call behavior | Reissuing memory-stage requests |

Keep `Memory` and `memoryStage` separate: the existing `Memory` class is the raw RAM backend. Do not turn it into the pipeline stage.

Give every HART its own stage instance and private L1/L2/TLB context; share L3, RAM, and the coherence coordination machinery. Fetch and data accesses must enter the same memory system with the correct HART and access kind.

## 3. Preserve the existing instruction packet

| Existing field/helper | How this stage uses it |
|---|---|
| `Instruction::inst` | Opcode, signed/unsigned load distinction, atomic subtype and ordering bits |
| `Instruction::pc` | Fault/debug context; preserve throughout the stage |
| `Instruction::result` | Effective virtual address on entry; loaded value or atomic return value on successful completion |
| `Instruction::disp_strval` | The writeup's `strval`: already-forwarded store/atomic operand |
| `Instruction::rd` | Preserve for writeback; never write the register here |
| `Instruction::memop` | Existing load/store direction and width encoding |
| `signExtend(value, signBit)` | Existing Part I helper; sign-bit index is **7 or 15**, not width 8 or 16 |
| `writesRegister()` | Later writeback/forwarding classification; stores do not write a register |
| `resultReadyAfterExecute()` | Already excludes loads and atomics from execute-result forwarding |

Copy the complete incoming packet before changing `result`. Do not reconstruct a partial packet and lose fields that writeback will need.

The existing `Instruction` lives in `fetch.hpp`. It is reasonable to use that header initially. Moving shared packet declarations into a small `pipeline.hpp` is an optional organizational improvement, not a prerequisite or a reason to redesign the packet.

### Existing load/store encoding

| Instruction | `memop` | Bytes | Completion behavior |
|---|---|---:|---|
| LB | `001` | 1 | `result = signExtend(raw & 0xFF, 7)` |
| LBU | `001` | 1 | `result = raw & 0xFF` |
| LH | `010` | 2 | `result = signExtend(raw & 0xFFFF, 15)` |
| LHU | `010` | 2 | `result = raw & 0xFFFF` |
| LW | `011` | 4 | `result = raw` |
| SB | `101` | 1 | Write low 8 bits of `disp_strval` |
| SH | `110` | 2 | Write low 16 bits of `disp_strval` |
| SW | `111` | 4 | Write all 32 bits of `disp_strval` |
| Ordinary non-memory instruction | `000` | — | Preserve the entire packet |

Width codes `01`, `10`, `11` mean 1, 2, 4 bytes: **the low bits are not a direct byte count.** Raw `funct3 = (inst >> 12) & 7` distinguishes signed loads from unsigned loads.

Classify atomic opcode `0x2F` before treating `memop == 0` as pass-through. Your current atomic decode does not assign an ordinary load/store `memop`; silently passing these instructions through would lose RV32A behavior.

## 4. Define the memory interface before writing the stage

Put these proposed shared types in `memorySystem.hpp` or a small interface header, not privately inside `memoryStage.cpp`. The exact spelling is flexible; the contracts are the important part.

| Type | Suggested contents |
|---|---|
| `AccessKind` | Fetch, Load, Store, Atomic, LoadReserved, StoreConditional |
| `MemoryRequest` | HART ID/context, virtual address, byte count, write operand, access kind, atomic subtype, aq/rl ordering flags |
| `RequestId` | Unique handle for one accepted operation |
| `MemoryReply` | Status (`Retry`, `Pending`, `Complete`, `Fault`), optional request ID, returned data, fault details, latency/cycle information |
| `FaultInfo` | Fault category, instruction PC, failing address, diagnostic details |
| `MemoryStageControl` | `stallUpstream` and optional fault/park request |

Recommended service operations:

```cpp
// Interface sketch only; supporting types must be defined first.
MemoryReply begin(const MemoryRequest& request);
MemoryReply poll(RequestId request);
void tick();  // Driven by the machine once per simulated cycle, not by each stage.
```

- `Retry`: the request was **not accepted** and had no guest-visible side effects. Retrying `begin` is allowed.
- `Pending`: accepted exactly once. Keep its ID; call `poll`, never `begin` again for this instruction.
- `Complete`: result is usable, and any store/atomic update has completed at the memory system's defined serialization point.
- `Fault`: no successful instruction result exists. Park the HART through the controller.
- Return cycle latency as requested by the writeup. Known latency can drive an internal countdown; contention may keep an operation pending beyond an initial estimate. Completion status remains authoritative.
- Polling checks a transaction; it must not replay its read-modify-write or store. Release completed request records according to a documented consume-on-completion contract.
- Preserve the originating translation context for an accepted request. Do not let a later `satp` change silently alter a pending access.

This is a recommended asynchronous extension of the writeup's narrow read/write seam. Start with a RAM adapter that returns `Complete` immediately; later implementations can return `Pending` without changing the stage.

**Address widths:** incoming guest virtual addresses and registers are 32 bits. The writeup specifies up to 34-bit physical addresses for SV32; use a sufficiently wide physical-address type inside the MMU/cache/RAM path. The existing RAM API takes `uint32_t`, so update it or reject out-of-range physical addresses before narrowing. Never truncate a translated address into an apparently valid RAM index.

## 5. Outline for `memoryStage.hpp`

### Includes and declaration

- `#pragma once`.
- Shared `Instruction` declaration (currently `fetch.hpp`).
- Shared memory interface/control types and `<optional>` as needed.
- `struct memoryStage`, matching the style of your existing `executeStage`.

### Private state

| Member | Purpose |
|---|---|
| `Instruction current` | Published **MEM/WB output** read by writeback/forwarding |
| `Instruction next` | Output prepared for the next falling edge |
| `PendingState active` / `nextActive` | Persistent operation state and its next-cycle version |
| Reference to `MemorySystem` | Access to the memory service; no ownership of shared RAM |
| HART identity/context reference | Select correct translation/cache/reservation state |

`PendingState` should contain a state enum (`Idle`, `Retrying`, `Waiting`), a saved instruction, the built request, and an optional accepted request ID. This separates the waiting instruction from the published downstream bubble.

Initialize both output packets to a real side-effect-free bubble, not the default raw instruction `0`. Initialize active state to `Idle`.

### Public function outline

```cpp
// Proposed declarations, not a directly compilable header.
memoryStage(MemorySystem& memory, Hart& hart);

MemoryStageControl rising_edge(const Instruction& executed);
void falling_edge();

const Instruction& getCurrentMemory() const;
bool isBusy() const;
void reset();
```

| Function | Responsibility |
|---|---|
| Constructor | Save non-owning references and initialize bubbles/idle state |
| `rising_edge` | Read stable EX/MEM input, issue or poll one request, prepare output and control requests |
| `falling_edge` | Publish `next` and `nextActive`; never repeat a memory access |
| `getCurrentMemory` | Return a const reference to the published MEM/WB packet |
| `isBusy` | Diagnostic/current-state query; use this cycle's returned control for this cycle's stall decision |
| `reset` | Clear pipeline state at a safe reset/restart boundary after outstanding requests are resolved or safely canceled |

### Private helper outline

| Helper | What it should do |
|---|---|
| `classifyAccess(I)` | Identify non-memory, load, store, LR, SC, or other AMO; validate control/encoding consistency |
| `accessSize(I)` | Translate width code to 1/2/4 bytes; atomics use 4; reject invalid widths |
| `buildRequest(I)` | Copy `result` as address, `disp_strval` as operand, HART/context, subtype and ordering bits |
| `extendLoad(raw, I)` | Apply signed/unsigned load formatting using the existing Part I helper |
| `completeInstruction(saved, reply)` | Copy saved packet; replace result for loads/LR/AMOs/SC; preserve ordinary-store packet |
| `handleReply(reply)` | Prepare next output, pending state, and stall/fault control according to response status |
| `makeBubble()` | Return a clean packet with `inst = 0x00000013`, `rd = 0`, `memop = 0`, and cleared other controls |

Helpers may be file-local functions if they need no class state. Do not add a separate function for every opcode when a small switch is clearer.

## 6. Outline for `memoryStage.cpp`

### A. Constructor and simple accessors

1. Initialize references and idle state.
2. Set `current` and `next` to bubbles.
3. Implement the const output getter and busy-state query.

### B. Rising-edge algorithm

1. Start with `next = makeBubble()` and `nextActive = active`; clear the cycle's control result.
2. If a request is waiting, poll its saved ID. Use the saved instruction, not a newly supplied packet.
3. If a request is retrying, retry the saved request. It was not previously accepted.
4. Otherwise inspect the stable incoming execute packet:
   - Non-memory: copy it directly to `next` and finish without touching memory.
   - Load/store/atomic: save the packet, construct the request, and call `begin` once.
5. Handle the response:
   - `Retry`: retain saved packet/request, set `Retrying`, request upstream freeze, leave downstream bubble.
   - `Pending`: save ID and packet, set `Waiting`, request upstream freeze, leave downstream bubble.
   - `Complete`: format the returned result, set `next` to the completed packet, set next active state to idle, release the structural stall.
   - `Fault`: leave a bubble, request parking with the correct reason, suppress younger work, and clear the resolved faulting request.
6. Return the proposed stall/fault controls to the pipeline controller.

**Do not skip an access because `rd == 0`.** A load to x0 can fault, and an atomic instruction with rd=x0 must still update memory. Only the eventual register write is discarded.

### C. Falling-edge algorithm

1. `current = next`.
2. `active = nextActive`.
3. Do not call RAM, translate addresses, write registers, or issue/poll transactions here.

The controller commits coordinated PC/latch/park decisions at this boundary. Shared memory transactions use their own serialized service contract; the pipeline's two-phase rule does not mean every cache or RAM mutation must be copied into a pipeline latch.

### D. Completion formatting

- Loads: overwrite saved `result` with the appropriately extended reply data.
- Stores: leave the packet unchanged; writeback recognizes it as a non-register-writing instruction.
- LR.W: overwrite `result` with the reserved word.
- SC.W: overwrite `result` with success/failure status supplied by the service.
- Other AMOs: overwrite `result` with the **old** word, not the newly stored value.
- Non-memory instructions: preserve every field.

## 7. Pipeline stall contract — settle this now

Your execute output is the EX/MEM packet. The memory stage's `current` is MEM/WB. These are different boundaries.

| Situation | PC / IF-ID / ID-EX | EX/MEM (execute output) | MEM/WB (memory output) |
|---|---|---|---|
| Ordinary completed access or pass-through | Advance subject to other hazards | Advance | Completed packet |
| Unaccepted/retrying or pending access | Hold | Hold waiting instruction | Bubble |
| Access finishes this cycle | Resume subject to hazards | Consume held instruction exactly once and advance | Completed packet exactly once |
| Memory fault | Park/squash younger work | Remove faulting instruction | Bubble; older writeback work may finish |

Writeback must consume its previous output normally while memory waits. Freezing MEM/WB would replay older register writes or system calls.

The controller must know the memory outcome before authorizing a younger execute instruction to advance. With your current execute function, a dependent instruction can throw if run against an unfinished load. The simplest initial scheduler evaluates memory/control first, then runs younger stages only when permitted. A threaded scheduler needs a coordinated control phase/gating scheme; thread call order alone is not a contract.

Resolve hazards together:

- An older memory fault overrides a younger branch redirect.
- A memory stall holds younger branches too; do not repeatedly apply their speculative redirect or predictor update.
- A data/load-use hazard may still require a bubble even when the structural stall clears. Resume only after the consumer's operand will be available under your forwarding rules.
- Forward only stable published results. Never forward an address from EX/MEM as if it were loaded data, or read a memory stage's private `next` across threads.
- All stage threads still reach required clock barriers while their HART is parked or stalled.

## 8. Atomic operations and fault handling

### Atomics belong in the memory service

Submit one atomic request; do not implement AMO as an ordinary read followed by an ordinary write in the stage. The service must serialize the entire operation against all conflicting accesses, including cache hits on other HARTs.

- AMOSWAP/ADD/XOR/AND/OR/MIN/MAX/MINU/MAXU: return old value; commit the appropriate new word atomically.
- LR: establish a per-HART reservation on the relevant physical region.
- SC: validate reservation and conditionally store as one atomic decision; return 0 on success, nonzero on failure. Clear the reservation after the attempt.
- Conflicting writes invalidate affected reservations; aliases must resolve to the same physical reservation region.
- Retain aq/rl bits in requests so ordering is not lost. A conservative fully serialized implementation can precede any relaxation.
- Lock contention returns retry/pending. Do not spin inside `rising_edge`, and do not keep a host mutex locked across a clock barrier. An emulated multi-cycle transaction can retain logical ownership in the service without holding a host lock between ticks.

### Fault ownership

- Service supplies structured access/page fault details.
- Stage associates them with the saved PC and requests parking.
- Controller applies `Hart::setParkStatus(true, reason)` and removes faulting/younger work at the agreed phase boundary.
- Map load faults to `LoadPageFault`, store/AMO faults to `AmoStorePageFault`, and physical bounds failures to `AccessFault`; fetch handles `FetchPageFault` through the same service.
- Define LR fault classification explicitly with the instructor's RV32A convention; do not accidentally classify every atomic opcode by its ordinary `memop`.
- Do not catch every C++ exception and pretend it was a page fault. Programming errors and guest faults are different conditions.
- A failed store must not partially update bytes. Validate all touched addresses/permissions before committing an access that spans a boundary.
- Restart must clear pending pipeline state and stale reservations safely. Never discard a request ID while the service can still perform its write later.

## 9. Supporting components required for the full rubric

These components are part of Part VI's graded behavior, but their algorithms should stay outside `memoryStage.cpp`.

| Component | Required design details |
|---|---|
| Cache lookup | Respect `cL=0/1/2/3`; L1→L2→L3→RAM; valid tag matches; refill higher levels; per-level block geometry |
| Cache mapping | Direct, set, fully associative; choose victims within the correct set |
| Replacement | FIFO insertion order, LRU hit/access recency, LFU access counts with a documented tie-breaker |
| Writes | Per-level WT/WB; dirty metadata; flush dirty victims to the next level; document allocation policy |
| Coherence | MESI states, write ownership/invalidation, correct Modified data transfer/downgrade, serialized snoop point; `none` bypass and `dir` directory alternative |
| MMU | BARE/off bypass; SV32 two-level walk; permissions/faults; 4 KiB and level-1 4 MiB leaves; wide physical addresses |
| TLB | Validity/context-aware lookup, leaf level and permissions, fill/replacement, `tlb=0` bypass, invalidation on satp change and SFENCE.VMA |
| Timing | Request lifecycle and latency covering cache misses, page walks, coherence and resource contention |

Use existing configuration names (`cB1`, `cW1`, `cC`, etc.). The rubric uses different spellings in some examples; do not rename your parser just to match those examples. In the writeup/current configuration, `cB1 = 4` means **16 bytes**, not 4 bytes.

Additional integration decisions to settle behind the interface:

- Page-table walks use physical accesses and must not recursively invoke virtual translation; keep those physical reads coherent with dirty cached page-table data.
- Cache levels can have different line sizes. Fill/evict by byte ranges rather than assuming one upper line equals one lower line.
- Accesses crossing a cache-line boundary need splitting/assembly inside the service. Choose and document the assignment-consistent policy for misaligned/page-crossing accesses; do not let accidental array behavior define it.
- Coordinate fetch/data requests contending for a HART's cache state; do not create unrelated incoherent RAM paths.
- Document one global lock order covering coherence coordination and cache/RAM locks; avoid acquiring remote cache locks in conflicting HART orders.
- SFENCE.VMA and satp changes need ordered access to the memory service from their owning system/CSR path. They are not ordinary loads/stores and must not be misclassified as such.

## 10. Small changes needed elsewhere in your current project

1. **Atomic decode contract:** explicitly set `right = 0` and `aluop = Add`, preserving rs1 in `left` and rs2 data in `disp_strval`. The atomic address is rs1; relying on default zero/Add values is fragile. Keep opcode/subtype classification for atomics instead of inventing conflicting `memop` values.
2. **Hazard helpers:** `hasLoadUseHazard()` currently recognizes only ordinary load `memop` values. Extend the readiness/hazard model to LR/SC/AMO results before dependent atomic programs run through the overlapped pipeline.
3. **Fetch:** replace direct `Memory&` accesses with the common memory interface and its wait/fault contract.
4. **Pipeline controller:** add coordinated freeze/advance/squash decisions. Existing unconditional `falling_edge()` implementations must not overwrite frozen upstream latches.
5. **Hart/control access:** expose the needed HART identity/park state through controlled accessors or constructor context; initialize park state; integrate restart cleanup and satp invalidation.
6. **RAM backend:** use safe bounds checks such as `size > max_size || address > max_size - size`; current subtraction can underflow when the allocation is smaller than the request. Handle wide physical addresses before indexing.
7. **Build:** add `src/memoryStage.cpp` and supporting implementation files to `CMakeLists.txt`; include only standard-library dependencies for the submitted implementation.

These are identified integration needs, not changes made to your ZIP. This outline does not modify the project source.

## 11. Implementation order

- [ ] Define shared request/reply/control types and exact accepted-versus-retry semantics.
- [ ] Add a raw-RAM `MemorySystem` adapter with the final interface shape.
- [ ] Implement stage initialization, non-memory pass-through, and ordinary load/store completion.
- [ ] Add pending/retry state and a controllable delayed backend; prove stores happen once.
- [ ] Integrate coordinated stalls, fault parking, and restart cleanup.
- [ ] Add atomic requests, reservations, and atomic-result hazards.
- [ ] Add configurable cache mapping, lookup, replacement, and write policies behind the seam.
- [ ] Add coherence and cross-HART serialization.
- [ ] Add MMU/TLB and invalidation while preserving all bypass paths.
- [ ] Run integrated tests with fetch and writeback using the same contracts.

This order is for developing manageable pieces. A raw-RAM load/store stage alone does **not** satisfy the full Part VI rubric.

## 12. Acceptance checklist

| Check | Expected result | Coverage |
|---|---|---|
| Clean build | Separate stage files, no meaningful warnings | A |
| Pass-through arithmetic/jump packet | Every field preserved; zero memory requests | B |
| LB/LBU from `0x80` | `0xFFFFFF80` / `0x00000080` | B |
| LH/LHU from `0x8000` | `0xFFFF8000` / `0x00008000` | B |
| SB/SH/SW | Correct low bytes and little-endian order; adjacent bytes unchanged | B |
| Load to x0 | Access and fault behavior still occur; x0 remains zero | B / integration |
| Delayed load | EX/MEM held; downstream bubbles until real value; one completion | H |
| Retried and delayed store | No write on rejected attempt; one accepted store, one commit | H |
| Older writeback during wait | Completes once, never replayed | H |
| Load/AMO followed by dependent instruction | Correct operand, no stale forwarding or execute exception | H / integration |
| Cache bypass and enabled levels | Same architectural results; correct lookup/refill path | C |
| Full sets with controlled access sequences | Expected FIFO/LRU/LFU victims for each mapping | D |
| Dirty eviction and WT propagation | No lost writes; policy-specific behavior | E |
| Two-HART shared reads/writes | Correct MESI transitions and latest visible data | F |
| Bare/SV32/TLB-disabled modes | Correct translation or bypass; faults where required | G |
| satp switch / SFENCE.VMA / level-1 leaf | No stale translations; correct page size and permissions | G / project |
| Competing AMO increments and LR/SC | No lost atomic updates; conflicting writes break reservations | Project RV32A |
| Memory fault plus younger branch | Correct park reason; no younger redirect/write or fabricated result | Project / H |
| Restart after fault | No stale completion or delayed write leaks into restarted HART | Project |

The central invariant is: **each input instruction is consumed once, each accepted memory operation executes once, and only a completed instruction is published to writeback.**
