# RUBRIC.5.MD

## COSC 530 ISA Project — Part V: Executing

**Name:** Finn Sparks  
**Checkpoint:** Part V — Executing

## Self-Assessment

| Category | Maximum | Claimed |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — Core ALU Operations | 5.0 | 5.0 |
| C — NZCV Flags and Comparison/Branch Conditions | 4.0 | 4.0 |
| D — Load/Store Address Calculation | 3.0 | 3.0 |
| E — Operand Forwarding | 3.5 | 3.5 |
| F — Stalling and the Load-Use Hazard | 2.0 | 2.0 |
| G — Branch Resolution in Execute | 2.0 | 1.0 |
| **Total** | **20.0** | **19.0** |


## A — Build and Structure — 0.5 / 0.5

I separated the execute stage into `src/execute.cpp` and `include/execute.hpp`. The instruction helpers are in `src/instruction_utils.cpp` and `include/instruction_utils.hpp`, so forwarding and hazard detection can share the same register checks. The implementation uses the C++ standard library and keeps the required `Instruction` structure unchanged.

The current source files compile together with C++23 and `-Wall -Wextra -Wpedantic` without warnings. 

```text
g++ -std=c++23 -Wall -Wextra -Wpedantic -Iinclude src/*.cpp -o ISAProject
```

The current `main.cpp` is a placeholder, so this build verifies compilation and linking rather than a complete VM run.

**Code locations:**

- `include/execute.hpp` — execute-stage interface and current/next buffers
- `src/execute.cpp`, lines 8-244 — execute-stage implementation
- `include/instruction_utils.hpp`, `src/instruction_utils.cpp` — shared instruction helpers
- `CMakeLists.txt` — executable source list

## B — Core ALU Operations — 5.0 / 5.0

The ALU uses `aluop` to select its operation and works with the `left` and `right` values supplied by decode, after applying forwarding. It implements ADD, SUB, MUL, signed and unsigned division and remainder, the three shifts, and OR, AND, and XOR.

I handled division by zero and the signed `INT32_MIN / -1` case explicitly. Shift amounts are masked to five bits. SLT and SLTU use the SUB operation and then turn the appropriate flag condition into a zero or one result, following the writeup's restriction on the ALU operation list.

The arithmetic switch dispatches on `aluop`. The instruction fields are used afterward to interpret a SUB as a set-less-than instruction or a branch, rather than to choose the arithmetic operation itself.

**Code locations:**

- `src/execute.cpp`, lines 62-164 — ALU operation switch
- `src/execute.cpp`, lines 89-134 — division and remainder edge cases
- `src/execute.cpp`, lines 136-147 — masked logical and arithmetic shifts
- `src/execute.cpp`, lines 170-176 — SLT and SLTU results

## C — NZCV Flags and Comparison/Branch Conditions — 4.0 / 4.0

For ADD and SUB, I calculate the result in a 64-bit temporary so the carry-out is preserved. Subtraction is implemented as `a + ~b + 1`, with the complement taken on the 32-bit operand before widening it. This gives the required carry convention: a carry of one means there was no unsigned borrow.

N comes from the result's sign bit, Z checks whether the result is zero, C comes from bit 32 of the wide addition, and V checks signed overflow. SLT and signed branches use `N != V`; SLTU and unsigned branches use the carry flag. BEQ and BNE use Z.

ADD and SUB currently have separate switch cases, but both derive their flags from a single wide addition for that operation. The comparisons use those flags rather than performing a separate signed or unsigned comparison.

**Code locations:**

- `src/execute.cpp`, lines 63-80 — wide addition and NZCV calculations
- `src/execute.cpp`, lines 170-176 — set-less-than conditions
- `src/execute.cpp`, lines 177-200 — all six conditional branch outcomes

## D — Load/Store Address Calculation — 3.0 / 3.0

The decoder prepares a load or store with the base register in `left`, the sign-extended offset in `right`, and ADD as the ALU operation. Execute calculates the address through the normal ADD case and leaves it in `result` for the memory stage.

For stores, the value being stored stays in `disp_strval`. If that value needs forwarding, I update `disp_strval` without replacing the offset in `right`. This keeps address calculation and store data separate.

**Code locations:**

- `src/decode.cpp`, `decodeStage::rising_edge()` — LOAD and S-type operand setup
- `src/execute.cpp`, lines 33-50 — forwarding to store data while preserving the offset
- `src/execute.cpp`, lines 63-71 — ADD address calculation

## E — Operand Forwarding — 3.5 / 3.5

Before running the ALU, I check both source registers against the EX/MEM and MEM/WB inputs. EX/MEM is checked first because it contains the more recent result. The `else if` structure prevents an older MEM/WB value from replacing it when both instructions write the same register.

A producer must write a register and have a nonzero `rd`. Source-register checks also prevent immediate bits from being mistaken for a register dependency. Reads of x0 remain zero. The second source is forwarded into `right` for arithmetic and branches, or into `disp_strval` for stores and applicable atomic instructions.

The execute stage receives the forwarding sources as const references and does not reach into another stage's next buffer. The caller must supply the stable current latches. I also check whether an EX/MEM result is ready, so a load's calculated address cannot be mistaken for its loaded value. The exception on an unavailable result is a guard; it is not a replacement for stalling.

**Code locations:**

- `src/execute.cpp`, lines 11-31 — producer checks and rs1 forwarding
- `src/execute.cpp`, lines 33-52 — rs2 forwarding and store-data selection
- `src/instruction_utils.cpp`, lines 3-56 — register extraction and source-usage checks
- `src/instruction_utils.cpp`, lines 58-103 — register-write and result-readiness checks

## F — Stalling and the Load-Use Hazard — 2.0 / 2.0

I implemented `hasLoadUseHazard()` to detect when a load entering execute writes a register needed by the instruction entering decode. It checks both actual source registers and ignores loads targeting x0.

The missing part in this submission is the driver coordination that freezes the PC and fetch/decode latch, injects a bubble, and resumes after one cycle. I tested that behavior earlier with a temporary pipeline harness, but I did not have the time to implement it myself. I am not claiming the full stall requirement based on detection alone.

**Code locations:**

- `src/instruction_utils.cpp`, lines 105-116 — load-use hazard detection
- `src/main.cpp` — pipeline integration still needed

## G — Branch Resolution in Execute — 1.0 / 2.0

Execute resolves conditional branches using the flags calculated from the forwarded operands. It calculates the taken target or fall-through address, handles JAL and JALR as taken, and produces `pc + 4` as their link value. JALR clears bit zero of its target.

I compare both the actual direction and next PC against the prediction carried with the instruction. A mismatch returns the corrected PC through `std::optional<uint32_t>`; a matching prediction returns `std::nullopt`. Fetch now records and follows conditional branch predictions, and decode carries the prediction alongside the instruction.

I also added `FetchStage::redirectNext()` to prepare a NOP and corrected PC for the falling edge. However, the submitted driver does not yet act on execute's returned address, squash the younger decode instruction, or call `recordBranchOutcome()` with the resolved outcome. I am claiming partial credit for resolution, prediction comparison, and the fetch redirect support, with the remaining recovery wiring still unfinished.

**Code locations:**

- `src/execute.cpp`, lines 177-234 — branch conditions, jump targets, link values, and prediction comparison
- `src/fetch.cpp`, lines 11-36 — conditional branch prediction and next-PC selection
- `src/fetch.cpp`, lines 85-98 — predictor outcome-update function
- `src/fetch.cpp`, lines 135-141 — prepare a fetch bubble and redirect
- `src/decode.cpp`, `rising_edge()`, `falling_edge()`, and `getCurrentPrediction()` — prediction propagation

## Testing

During development, I ran temporary forwarding tests covering both source paths, EX/MEM priority, store-data forwarding, immediate preservation, and x0. I also ran load-use detection tests. Those tests passed.

For this snapshot, the source files were also checked with a direct C++23 build and compiled without warnings. The temporary execute and pipeline tests are not included in the uploaded snapshot. Branch recovery still needs integration and testing.

## AI Disclosure

I used ChatGPT to help me understand forwarding, load-use hazards, and branch prediction recovery. ChatGPT also generated temporary test harnesses and helped draft this rubric. I reviewed the self-assessment against the code in this submission, including the parts that are still unfinished.
