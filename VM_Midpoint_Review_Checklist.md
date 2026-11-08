# My RISKV-VM midpoint review and project checklist

**Finn Sparks | Reviewed November 4, 2026**

I based this review on my `RISKV-VM (2).zip` and the 36-page `ISA Project(3).pdf` (writeup last updated October 28, 2026). Page references below refer to that PDF. Code locations refer to the uploaded snapshot, not a modified implementation.

## My assessment

**I can keep my architecture and most of my existing work, but I need to fix specific foundation bugs before moving on.** My separate register, HART, RAM, configuration, ELF, fetch, and decode modules are useful building blocks. The current/next buffers in fetch and decode are the right starting point for the required pipeline.

However, I have not fully finished Parts I–IV against the current writeup, and my project is not yet an integrated executing VM. My current main program is a decode test runner. Execute, memory-stage processing, writeback, syscalls, clock/barriers, hazards, cache/coherency, and MMU/TLB remain substantial work. Reaching Part IV does not mean I have completed four-sevenths of the total implementation effort. I am using this review to plan my remaining work, not to predict my grade.

| Area | Current assessment | Keep / change |
|---|---|---|
| Register file | Good foundation; existing tests pass | Keep x0 enforcement and bounded access |
| Sign extension | Existing six tests pass; no loops/conditionals | Keep; broaden boundary coverage |
| HART/CSRs | Storage and basic access exist | Add live counters, initialized/observable park state, lifecycle integration |
| Raw RAM | Little-endian API exists | Fix small-allocation bounds underflow; widen physical-address design |
| Configuration | Most switches/defaults and precedence implemented | Fix Linux include and numeric validation; wire into actual runner |
| ELF | Strongest nearly complete subsystem | Included ELF loads; broaden malformed-file/multiple-segment tests |
| Fetch | Basic fetch and two-phase buffers exist | Fix packet PC, parking/faults, prediction integration |
| Decode | Substantial RV32I coverage and some M/A recognition | Fix U-type rd; add CSR, SFENCE.VMA and high-product decoding |
| Execute / memory stage / writeback | Not implemented | Build these next after foundation repairs |
| Threads / hazards / performance systems | Not implemented | Major later milestones |
| Submission docs | Present but inconsistent with snapshot | Update claims, line numbers, runner and packaging |

## Checks documented in my midpoint review

- The review covered all implementation headers/source files, CMake setup, existing tests, checkpoint-4 README/rubric, and the supplied specification.
- A direct Linux G++ C++23 build of all source files failed: `config.cpp:223` uses `std::numeric_limits` without including `<limits>`.
- For diagnostic testing only, the missing header was supplied with compiler flag `-include limits`; my source was not altered. All **79 existing decode checks passed**.
- Existing HART tests passed. Existing six sign-extension tests passed.
- Additional isolated probes reproduced the PC, U-type destination, unsupported-instruction, parked-fetch and numeric-validation issues below.
- Included ELF loaded at entry **4096 / 0x1000**, with one loadable segment containing 8 file bytes and 16 memory bytes; the extra 8 bytes were zero-filled.
- AddressSanitizer confirmed a heap-buffer overflow when writing four bytes into `Memory(1)`.
- CMake was unavailable in this environment, so the documented CMake/Ninja workflow itself was not executed. G++ directly compiled the listed source files instead. No instructor ELF suite, complete VM execution, or threaded behavior could be validated.

## Fixes I need to make before extending my machine

| Priority | Finding and location | Why it matters / completion criterion |
|---|---|---|
| P0 | Missing `<limits>` in `src/config.cpp`, use at line 223 | Build unmodified source successfully on Linux without forced headers. Include other standard headers directly where used, such as `<cctype>` for character classification. |
| P0 | `src/main.cpp:454` is `int main()` running tests | Restore an application entry point that consumes arguments, configures the machine, loads ELF and drives execution. Keep tests separate. The current binary ignores `-i`. |
| P0 | `src/decode.cpp:181` U-type rd mask excludes bit 11 | LUI rd=16 becomes rd=0; rd=31 becomes rd=15. AUIPC shares the bug. Extract all five destination bits and test every rd 0–31. |
| P0 | `src/fetch.cpp:16` stores `currentPC + 4` in instruction.pc | The packet must contain the fetched instruction's own address (p.19). At PC=256, packet PC and AUIPC operand become 260. Keep next fetch address separate from packet PC. |
| P0 | `src/memory.cpp:17,43` subtracts size before proving RAM is large enough | With RAM smaller than the access width, unsigned subtraction wraps and the guard passes. Reject the full invalid span before touching memory. Test RAM sizes 0–4 and boundary accesses. |
| P1 | SYSTEM decode in `src/decode.cpp:132` accepts only ECALL | All six CSR instructions and SFENCE.VMA are absent. A `mhartid` read becomes an illegal-instruction NOP, blocking normal multi-HART startup. |
| P1 | R-type decoding around `src/decode.cpp:398` rejects MULH/MULHSU/MULHU | Full RV32M includes these high-product instructions. Add appropriate decoding/control without extending the prohibited ALU enum; clarify the intended high-product interface with the instructor. |
| P1 | `Hart` constructor leaves `isParked` and `reason` uninitialized; fetch never checks them | Calling setParkStatus does not stop fetch: a parked HART at 256 advanced to 260 in the probe. Initialize state, expose status, and implement freeze/no-memory-traffic bubbles. |
| P1 | `cycle` and `time` remain zero | Implement cycle updates and UNIX seconds. CSR storage alone does not implement functioning counters. |
| P1 | Config conversion narrows unchecked values | `hz=5G` becomes 705032704; `cS1=4G` becomes 0; `bp=-1` becomes 4294967295. Validate sign, multiplication overflow, destination width and configuration geometry. |
| P1 | Faults and park changes are not integrated into pipeline control | RAM exceptions currently escape fetch, and decode directly changes HART state on a rising edge. Define fault/control requests and safe phase-aligned application before threading. |
| P2 | README/rubric claim the temporary test main is excluded | It is actually the compiled main in this ZIP. Correct packaging and claims; do not reuse the current 10/10 defense without revisiting coverage. |

### Existing choices I will keep

- **I will keep the branch-history shift register.** The assignment explicitly requires it, not a conventional saturating-counter predictor (p.19).
- **I will keep fetch-based instruction counting for this assignment.** Pages 8 and 19 explicitly require it, despite the `instret` name. I need to prevent counts for synthetic dormant bubbles or repeated stalled work; I need to synchronize updates so concurrent CSR reads are safe.
- **I will keep SUB as the ALU operation for SLT/SLTU and branches.** Later logic must turn NZCV into the correct condition; SUB selection is not itself a decode bug (pp.22–24).
- **I will keep the raw instruction in the pipeline packet.** It preserves distinctions such as LB/LBU and individual AMOs. Those need not have different memop widths, but later stages must inspect retained instruction/control information.
- **I will keep uninitialized raw RAM allocation.** The writeup explicitly requests it (p.6). I will zero the ELF segment tail, not necessarily all RAM. My zero-initialized register array is harmless for many programs, but I should not rely on initial stack/register values; the writeup assigns stack initialization to startup code.

## My master checklist

I have checked items where the review identified an existing foundation; this does not mean exhaustive correctness has been verified. My unchecked items cover remaining implementation, fixes, integration and verification. I will address the P0 fixes above first.

### 1. Build, runner and configuration — pp.3–4, 9–12, 34–35

- [x] My implementation uses C++ with separate headers/source files and fixed-width architectural data.
- [x] My implementation provides configuration defaults and parsing for the listed switches.
- [x] My implementation parses comments/blank lines and applies file settings before command-line overrides.
- [ ] I need to fix the missing header and verify a fresh Linux build without the Windows build cache.
- [ ] I need to separate the decode test runner from the submitted VM main.
- [ ] I need to build a machine owner that creates configured RAM, HARTs, stages and shared resources.
- [ ] I need to connect `-i`, `-f`, `-o`, extension enables, HART count, Hz and subsystem switches to actual behavior.
- [ ] I need to validate negative numeric strings, overflow before suffix multiplication, and narrowing conversions.
- [ ] I need to define valid clock frequency and reject unsupported/invalid values instead of allowing wrap or division by zero.
- [ ] I need to validate cache capacity/block/ways geometry, exponents and allocation limits before constructing tables.
- [ ] I need to test all switches, case sensitivity, missing values, unknown options, invalid enums and suffixes.
- [ ] I need to test config duplicates, command-line precedence regardless of ordering, and rejection of file keys f/i/o.
- [ ] I need to reject malformed config lines rather than silently ignoring extra tokens.
- [ ] I need to make duplicate `-f` behavior consistent: current code loads the first file but can record the last filename.
- [ ] I need to ensure fatal configuration/ELF errors produce readable diagnostics and a failing host exit status.

### 2. Machine state and raw RAM — pp.5–9

- [x] My implementation maintains 32 registers per HART with x0 reads fixed to zero and writes discarded.
- [x] My implementation provides per-HART PC, mhartid, satp and 64-bit counter storage/high-low CSR reads.
- [x] My implementation starts satp at zero and hardwires it to zero when MMU is disabled.
- [x] My implementation provides byte/halfword/word little-endian RAM reads and writes.
- [x] My implementation provides branchless sign extension for decoded immediates.
- [ ] I need to repair RAM span checks and test first/last valid access, overrun, invalid widths, tiny/zero allocation.
- [ ] I need to preserve 32-bit virtual addresses but support 34-bit physical addresses with a wider host representation. Current RAM API uses uint32_t addresses; config also caps RAM below 4 GiB.
- [ ] I need to initialize running/parked state and park reason; add status queries and controlled restart.
- [ ] I need to map park reasons to the required status values exactly: running=0, stop=1, store/AMO page=2, load page=3, fetch page=4, illegal=5, access=6; nonexistent HART returns -1.
- [ ] I need to update UNIX-time CSRs in seconds and cycle CSRs under the project's rules.
- [ ] I need to freeze cycle increments when PC is frozen by a stall or parking (p.8).
- [ ] I need to keep fetch-based instruction counting and high-half rollover correct; avoid truncating whole-counter APIs (`getInstret()` currently returns uint32_t).
- [ ] I need to turn guest illegal CSR accesses into HART faults, without crashing the whole host process.
- [ ] I need to test CSR read-only rules, disabled-MMU writes, high/low halves, unknown CSR addresses and x31.

### 3. ELF loader — pp.15–18

- [x] My implementation reads/checks the fixed 52-byte header and target format, endian, machine, type, OS ABI and version.
- [x] My implementation reads 32-byte program headers and selects PT_LOAD entries.
- [x] My implementation copies segment bytes to p_vaddr and zeroes the p_memsz minus p_filesz tail.
- [x] My implementation rejects p_memsz smaller than p_filesz and segments outside RAM.
- [x] My implementation provides a helper to set PC from e_entry; the included sample was verified to load.
- [ ] I need to wire the loader into main and initialize **every** HART to e_entry with satp=0.
- [ ] I need to test multiple PT_LOAD segments, skipped non-loadable headers, BSS-only segments, overlap/order and exact RAM boundaries.
- [ ] I need to test malformed magic/type/machine/endian/ABI/version, short header/table/data and nonexistent files.
- [ ] I need to harden hostile sizes/offsets: validate spans before allocating large buffers, and avoid arithmetic overflow.
- [ ] I need to consider validating e_ehsize=52 as additional format hardening; distinguish this from the explicit required validation list.
- [ ] I need to compare loaded segments against the instructor's viewelf output. Do not compare arbitrary uninitialized RAM bytes as meaningful program data.

### 4. Pipeline contract and clock — pp.13–15, 31–33

- [x] My implementation uses current/next buffers in fetch and decode.
- [ ] I need to extend that discipline across all five stages; initialize empty stages to genuine no-side-effect bubbles.
- [ ] I need to keep instruction PC distinct from next fetch PC.
- [ ] I need to preserve source register identities/usage, register-write intent, load signedness, prediction metadata, NZCV and fault/control state where needed. These can be explicit metadata or consistently derived from inst.
- [ ] I need to distinguish synthetic bubbles from real program NOPs when accounting/control needs it.
- [ ] I need to build/test a two-phase clock skeleton; each stage has rising_edge and falling_edge.
- [ ] I need to give every stage its own host thread for every HART in the final pipeline.
- [ ] I need to synchronize phase completion with barriers; read stable current state and write private next state during compute.
- [ ] I need to commit registers, latches, PC redirects and lifecycle changes at a safe falling-edge boundary.
- [ ] I need to pace cycles at the slower of configured 1/Hz or actual work completion.
- [ ] I need to keep dormant HART threads participating in barriers and implement clean stop/join without deadlock.
- [ ] I need to define a consistent lock order for RAM, caches, coherency, atomics and I/O; document it.

### 5. Fetch and predictor — pp.13, 19–20, 30

- [x] My implementation reads a four-byte instruction through the RAM API and latches it in two phases.
- [x] My implementation maintains PC-keyed predictor entries and updates two-bit history with a shift operation.
- [ ] I need to fix fetched packet PC and implement independent sequential/redirected fetch PC updates.
- [ ] I need to fetch through an interface carrying HART/SATP context and access kind (instruction vs load/store).
- [ ] I need to convert fetch page/access faults into correct park status.
- [ ] I need to freeze parked/stalled PC; parked fetch must not touch memory or produce real instructions.
- [ ] I need to fill compulsory-miss predictor entries with bpD as required (current getPrediction only returns the default).
- [ ] I need to carry prediction direction/target with the instruction and actually select the predicted fetch address.
- [ ] I need to resolve outcomes in EX, update history, compare predictions, redirect and squash younger instructions.
- [ ] I need to test bp=0, bpD=0–3, history transitions, table replacement, forward/backward branches and misprediction recovery.

### 6. Decode — pp.20–23

- [x] I have implemented main R/I/S/B/U/J classifications, common operands, immediate assembly and M/A enable checks.
- [ ] I need to repair U-type rd extraction; test LUI and AUIPC with every destination index.
- [ ] I need to test fetch-to-decode PC handling, not only manually constructed decode inputs.
- [ ] I need to cover all required RV32I operations: ADD/SUB; SLL/SRL/SRA; SLT/SLTU; XOR/OR/AND; immediate counterparts; LUI/AUIPC; all six branches; JAL/JALR; LB/LH/LW/LBU/LHU; SB/SH/SW; system operations.
- [ ] I need to cover all eight RV32M operations: MUL/MULH/MULHSU/MULHU/DIV/DIVU/REM/REMU. The high-product three currently become illegal NOPs.
- [ ] I need to cover LR.W/SC.W and AMOSWAP/ADD/XOR/AND/OR/MIN/MAX/MINU/MAXU.W, with encoding validation.
- [ ] I need to implement CSRRW/CSRRS/CSRRC/CSRRWI/CSRRSI/CSRRCI, including zimm and read/write suppression rules.
- [ ] I need to implement SFENCE.VMA recognition and its four operand forms; with TLB disabled it remains legal and does nothing.
- [ ] I need to confirm intended FENCE/EBREAK handling under the stated RV32I scope; current decoder rejects both. The project gives ECALL special treatment but does not separately resolve these behaviors.
- [ ] I need to preserve enough information for AMO type, signed/unsigned loads, comparisons, CSR and ordering behavior.
- [ ] I need to test illegal function combinations, unsupported opcodes, LR with nonzero rs2, and disabled extensions.
- [ ] I need to integrate illegal-instruction handling with pipeline parking/flushing rather than only clearing the output packet.

### 7. Execute — pp.23–24

- [ ] I need to create the execute stage with two-phase buffers and the exact permitted AluOp enum.
- [ ] I need to compute arithmetic/logic/shift results with defined 32-bit behavior and mask register shifts to five bits.
- [ ] I need to implement signed/unsigned division/remainder, including divide-by-zero and signed overflow cases.
- [ ] I need to support low/high multiplication results with correct signedness; settle the control/interface question noted below.
- [ ] I need to produce N/Z/C/V with a wide accumulator and the assignment's C=no-borrow convention for subtraction.
- [ ] I need to derive signed less-than from N!=V and unsigned less-than from C==0; produce 0 or 1 for SLT/SLTU and immediate forms.
- [ ] I need to resolve BEQ/BNE/BLT/BGE/BLTU/BGEU and compute targets from the instruction's own PC.
- [ ] I need to implement JAL/JALR targets and PC+4 link values; clear JALR target bit 0.
- [ ] I need to calculate effective load/store addresses, forward operands, and send correction/squash requests safely.
- [ ] I need to test zero, -1, signed min/max, carry/borrow boundaries, every shift amount and arithmetic corner cases.

### 8. Memory stage and atomics — pp.15, 25

- [ ] I need to create a memory pipeline stage distinct from the raw Memory storage class.
- [ ] I need to read/write at effective address in result; use disp_strval for store data.
- [ ] I need to sign-extend LB/LH; zero-extend LBU/LHU; implement LW and byte/halfword/word stores.
- [ ] I need to replace load result with loaded data; leave register writing to writeback.
- [ ] I need to route every access through translation/cache and convert failures to per-HART faults.
- [ ] I need to implement all required AMOs as indivisible read-modify-write operations; return the prior memory value as required.
- [ ] I need to implement LR reservations, SC success/failure and invalidation on conflicting writes, including writes from other HARTs.
- [ ] I need to preserve required ordering for atomic aq/rl behavior in the chosen memory model.
- [ ] I need to stall safely when a memory request is incomplete; do not duplicate stores or AMOs on repeated cycles.
- [ ] I need to test signed loads, overlapping stores, shared atomic increments, successful SC and failed SC after interference.

### 9. Writeback, CSR instructions and syscalls — pp.25–29

- [ ] I need to create writeback and perform register writes on falling edges; preserve x0 behavior.
- [ ] I need to ensure non-destination instructions cannot accidentally modify another register.
- [ ] I need to complete CSR instruction read/modify/write semantics and guest-fault behavior; serialize changes safely with dependent reads and SATP changes.
- [ ] I need to execute ECALL in writeback, taking call number from x17/a7 and arguments from x10–x16/a0–a6; return values in a0.
- [ ] I need to implement exit (0x00): propagate a0 as host exit status and stop the whole VM cleanly.
- [ ] I need to implement putchar (0x10): low byte of a0, respecting -o and stdout '-'.
- [ ] I need to implement nonblocking getchar (0x11): character or -1 when unavailable.
- [ ] I need to implement start_hart (0x20): validate target, stage SATP/PC/a3 and activation for falling edge; restart stopped HARTs and ignore already-running ones.
- [ ] I need to implement stop_hart (0x21): park caller after the current instruction.
- [ ] I need to implement hart_status (0x22): exact status mapping, including invalid ID=-1.
- [ ] I need to return 0xdeadbeef for unknown syscall numbers. Custom calls are optional.
- [ ] I need to serialize same-tick HART side effects in ascending HART ID order and guard shared I/O.
- [ ] I need to terminate when every HART is dormant, releasing all barriers and joining threads.
- [ ] I need to test output redirection, EOF/no-input, invalid calls, startup, stop/restart and whole-machine exit.

### 10. Hazards and pipeline correctness — pp.29–31

- [ ] I need to start with correct stalls before adding forwarding.
- [ ] I need to detect true register dependencies, excluding x0 and fields that are not source operands.
- [ ] I need to freeze fetch/decode and PC while allowing older work to drain; inject a downstream bubble.
- [ ] I need to forward from EX/MEM before MEM/WB when both match; use stable current latches.
- [ ] I need to handle an immediately dependent load with the specified one-cycle load-use stall under normal completed-memory timing.
- [ ] I need to handle dependencies in store values, branch comparisons, JALR targets, CSR operands and syscall arguments.
- [ ] I need to account for the assignment's read-on-rising/write-on-falling register timing, including producers in WB.
- [ ] I need to squash wrong-path IF/ID work on misprediction; prevent wrong-path writes, stores, syscalls and premature fault side effects.
- [ ] I need to define priority among faults, shutdown, redirects, stalls and ordinary advancement.
- [ ] I need to test long dependency chains, x0 destinations, load-use, branch loops, wrong-path stores and memory backpressure.

### 11. Cache and coherency — pp.9–15, 32–33

- [ ] I need to keep cL=0 bypass working while building functional execution.
- [ ] I need to implement configurable L1/L2 per HART and shared L3; support cL=1,2,3.
- [ ] I need to implement direct-mapped, set-associative (2^exponent ways) and fully associative placement.
- [ ] I need to honor capacity and block-size settings for each level.
- [ ] I need to implement write-through/write-back, dirty eviction and lower-level propagation.
- [ ] I need to implement FIFO/LRU/LFU replacement as configured; define deterministic tie breaking.
- [ ] I need to handle accesses spanning cache lines and differing line sizes between levels.
- [ ] I need to route instruction fetches as well as data accesses through the hierarchy.
- [ ] I need to implement configured none/snoop/directory modes with MESI for coherent modes, subject to the specification conflict below.
- [ ] I need to serialize coherence transactions and protect shared L3/RAM; integrate atomics and reservation invalidation.
- [ ] I need to preserve dirty data before discarding lines when parking a HART or invalidating its cache.
- [ ] I need to model request completion/stalls consistently; latency-returning memory API is a recommended design aid, not a specified numeric latency table.
- [ ] I need to compare architectural results with caches disabled; test conflicting addresses, dirty eviction and cross-HART visibility.

### 12. SV32 MMU, TLB and SFENCE.VMA — pp.6–8, 13, 32

- [ ] I need to keep BARE mode direct access and -mmu off working.
- [ ] I need to check SATP mode first; only translate/consult TLB in SV32 mode. The p.6 TLB sentence has an apparent mode typo.
- [ ] I need to translate fetch, load, store and AMO accesses using each HART's SATP context.
- [ ] I need to implement two-level SV32 walks and 4 KiB / 4 MiB leaves with sufficiently wide physical addresses.
- [ ] I need to read page-table entries through a defined physical-memory path to avoid recursively translating PTE reads.
- [ ] I need to reject invalid PTEs, walks with no leaf, missing access permissions and out-of-RAM physical accesses with the proper fault reason.
- [ ] I need to handle remaining SV32 validity/alignment/A/D requirements according to the referenced manual and instructor's intended simplifications.
- [ ] I need to store page numbers, leaf size, R/W/X/U/G/A/D bits and eviction metadata in TLB entries.
- [ ] I need to support tlb=0 page walks without caching and configured capacity; resolve LRU-only versus configurable eviction conflict below.
- [ ] I need to preserve address-space identity or flush appropriately when mappings/context change; prevent stale translations.
- [ ] I need to implement the four SFENCE.VMA address/ASID forms, including global-entry behavior, and no-op when TLB is disabled.
- [ ] I need to test BARE/SV32, both page sizes, TLB hit/miss/eviction, mapping changes, permission faults and out-of-range PTE accesses.

### 13. Multi-HART integration and final validation — pp.5, 27–29, 33–35

- [ ] I need to start all configured HARTs at e_entry with unique mhartid; let guest startup code park unwanted HARTs.
- [ ] I need to share one loaded memory image; isolate registers, PC, pipeline, predictor and L1/L2 state per HART.
- [ ] I need to test 1, 2, 4 and 16 HART configurations.
- [ ] I need to test simultaneous syscalls, concurrent atomics, faults on one HART, stop/restart and all-HART shutdown.
- [ ] I need to make repeated executions reproducible; use deterministic arbitration where shared side effects require it.
- [ ] I need to run instructor ELF programs and compare expected outputs and exit statuses.
- [ ] I need to compare a simple sequential reference run with the threaded pipeline across configuration combinations.
- [ ] I need to use address/undefined-behavior sanitizers and thread checking where available; resolve real findings.
- [ ] I need to register meaningful automated tests; current CMake has no CTest registrations and does not build test_memory.cpp as a runnable test.
- [ ] I need to keep test failures machine-detectable via nonzero exit codes/assertions, not only printed FAIL text.
- [ ] I need to document every function and add required name/date/synopsis headers.
- [ ] I need to write README.X.md with fresh Linux build and run steps matching the actual application.
- [ ] I need to update RUBRIC.X.md from verified behavior, precise locations and honest remaining limitations.
- [ ] I need to package clean source and required assets; exclude stale Windows build output, nested old main.zip and temporary test mains from the submission.
- [ ] I need to submit exactly the project ZIP, README.X.md and RUBRIC.X.md; complete Canvas self-assessment.
- [ ] I need to keep this review as a planning/reference document, not a replacement for my own rubric defense. I will follow the writeup's AI/testing/disclosure rules (pp.35–36).

## My planned work order and completion gates

| Step | Work | Done when |
|---|---|---|
| 1 | Repair build, main separation, U-type rd, PC and RAM bounds | Linux build succeeds; focused regression tests pass |
| 2 | Stabilize pipeline metadata, memory access context, park/fault control and clock skeleton | Instruction identity, phases and fault ownership are explicit |
| 3 | Finish decode essentials and implement execute, memory and writeback in a single-instruction loop | One-HART ELF runs with caches/predictor/MMU disabled and correct output |
| 4 | Complete CSR, counters and syscalls; broaden arithmetic and loader tests | Functional reference passes instructor/basic ELF checks |
| 5 | Overlap five threaded stages and implement stalls, forwarding and flushes | Same architectural results as reference, repeatable runs |
| 6 | Integrate prediction and cache hierarchy | Features change timing, not computed results |
| 7 | Implement coherency, SV32/TLB/SFENCE and multiple HARTs incrementally | Shared-memory, translation and restart tests pass |
| 8 | Full regression, documentation and packaging | Fresh source-only build/run matches submitted claims |

The sequential reference is an intermediate debugging tool recommended on p.32. I still need to implement the final multithreaded pipeline.

## Questions I need to take to the instructor

I need to clarify these conflicts and underspecified details in the supplied writeup while continuing the independent work above.

1. **Coherency:** p.5 says cache coherency is not a requirement, while pp.12 and 15 require configurable MESI snooping/directory behavior. I will plan interfaces for it and confirm what is graded.
2. **TLB policy:** p.6 mandates LRU, but p.11 offers tlbE=fifo/lfu/lru. I need to confirm whether all policies are required.
3. **High multiplication:** full RV32M requires MULH/MULHSU/MULHU, but p.22 forbids additional ALU operations and exposes only Mul. I need to ask how the expected design represents signedness and high/low result selection while keeping the ALU instruction-independent.
4. **Branch timing:** p.22 mentions branch PC changes in writeback; p.30 explicitly resolves control hazards in EX. I will follow EX resolution for my hazard design and confirm the intended commit/redirect policy.
5. **start_hart:** p.26 defines invalid/started results but is less explicit about the return for an already-running target; p.28 says error/ignore. I need to confirm the precise a0 return.
6. **FENCE/EBREAK and SV32 details:** I need to establish which architectural behaviors beyond the explicit simplified fault list will be tested.

I should not change my correct AMO opcode to match the prose typo on p.21: the table places AMO under row 01/column 011 (full opcode 0x2F), which my implementation uses. Also, following p.24, I should use the explicit complemented-32-bit operand plus one for subtraction carry; the parenthetical negation alternative loses carry information at b=0. I need to test subtraction against zero.
