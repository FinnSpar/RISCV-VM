# RUBRIC.3.md

## COSC 530 ISA Project — Part III: Fetching

**Name:** Finn Sparks  
**Checkpoint:** Part III — Fetching

---

## Self-Assessment Summary

| Category | Maximum Score | Claimed Score |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — Instruction Fetch and Little-Endian Assembly | 3.0 | 3.0 |
| C — Pipeline Instruction Structure | 2.5 | 2.5 |
| D — Branch Predictor Table | 3.5 | 3.5 |
| E — Shift-Register Implementation | 0.5 | 0.5 |
| **Total** | **10.0** | **10.0** |

---

# Category A — Build and Structure

### Claimed Score
**0.5 / 0.5**

### Rubric Requirement
The Part III code must compile cleanly, and the fetch stage must be separated into its own source file(s).

### Justification
The fetch stage is implemented in its own `fetch.cpp` and `fetch.hpp` files.

`fetch.hpp` contains the fetch-stage data structures and declarations, while `fetch.cpp` contains the rising-edge and falling-edge behavior, branch-predictor lookup and update logic, prediction logic, and constructor.

The implementation compiles cleanly with my CMake build, and the comprehensive fetch-stage tests pass.

### Code Locations
- `fetch.hpp`, lines 14-26 — `Instruction` pipeline structure
- `fetch.hpp`, lines 32-36 — `BPEntry` branch-predictor entry structure
- `fetch.hpp`, lines 46-77 — `FetchStage` declaration and public/private interface
- `fetch.cpp`, lines 10-19 — rising-edge fetch behavior
- `fetch.cpp`, lines 24-28 — falling-edge pipeline update
- `fetch.cpp`, lines 35-110 — branch-predictor implementation and constructor

---

# Category B — Instruction Fetch and Little-Endian Assembly

### Claimed Score
**3.0 / 3.0**

### Rubric Requirement
The fetch stage must:

- Read exactly four bytes starting at the current program counter
- Produce the correct 32-bit little-endian instruction
- Advance the program counter by four unless redirected
- Fetch from the Hart's current PC
- Use bounds-checked memory access

### Justification
On the rising edge, the fetch stage saves the Hart's current PC and reads exactly four bytes beginning at that address through the machine memory interface.

The existing `Memory::read(address, 4)` implementation performs the four-byte read using the machine's little-endian memory behavior and performs memory bounds checking.

The fetched 32-bit value is stored only in `next.inst`. The next program counter is calculated as the current PC plus four during the rising edge.

On the falling edge, the next pipeline instruction becomes the current instruction and the Hart's PC is updated to the previously calculated `nextPC`. This preserves the two-phase pipeline behavior instead of changing the visible PC during the rising edge.

The Hart's instruction-retirement counter is also incremented once for each fetched instruction.

### Code Locations
- `fetch.cpp`, line 11 — read and preserve the current PC
- `fetch.cpp`, line 13 — fetch exactly four bytes from memory at the current PC
- `fetch.cpp`, line 16 — calculate `nextPC = currentPC + 4`
- `fetch.cpp`, line 18 — increment the Hart instruction counter
- `fetch.cpp`, lines 24-28 — commit the fetched instruction and PC on the falling edge

---

# Category C — Pipeline Instruction Structure

### Claimed Score
**2.5 / 2.5**

### Rubric Requirement
The per-instruction pipeline structure must contain the required fields:

- `inst`
- `left`
- `right`
- `result`
- `disp / strval`
- `rd`
- `memop`
- `aluop`

The structure must be the object handed from stage to stage, and during Fetch only the `inst` field should be populated.

### Justification
The required `Instruction` structure is defined in `fetch.hpp` using fixed-width integer types for the required four-byte and one-byte fields.

The fetch stage maintains both a `current` and `next` `Instruction` object so that the pipeline follows the required two-phase, double-buffered design.

During the rising edge, Fetch writes only the fetched instruction word into `next.inst`. None of the later-stage operand, ALU, destination-register, or memory-operation fields are populated by Fetch.

During the falling edge, `next` is copied into `current`, making the fetched instruction available to the next pipeline stage.

### Code Locations
- `fetch.hpp`, lines 14-26 — complete `Instruction` structure
- `fetch.hpp`, lines 17-21 — required four-byte instruction/operand/result fields
- `fetch.hpp`, lines 23-25 — required one-byte destination, memory-op, and ALU-op fields
- `fetch.hpp`, lines 48-49 — `current` and `next` double-buffered pipeline instructions
- `fetch.hpp`, line 76 — read-only `getCurrent()` declaration
- `fetch.cpp`, line 13 — populate only `next.inst`
- `fetch.cpp`, line 25 — copy `next` into `current`
- `fetch.cpp`, lines 31-33 — provide read-only access to the current pipeline instruction

---

# Category D — Branch Predictor Table

### Claimed Score
**3.5 / 3.5**

### Rubric Requirement
The branch predictor must:

- Be keyed by branch-instruction PC
- Contain the number of rows specified by `-bp`
- Store a 2-bit predictor/history value per entry
- Use the configured default prediction when a PC is not present
- Treat `-bp 0` as branch prediction disabled

### Justification
The fetch stage owns a branch predictor table containing `BPEntry` objects. Each valid predictor entry stores the PC of the branch instruction and its 2-bit history value.

The `FetchStage` constructor sizes the predictor table at runtime using the configured branch-predictor size. A size of zero leaves the table empty and disables prediction behavior.

`lookup()` searches for an existing valid table entry using the branch instruction's PC as the key.

`insert()` adds a previously unseen branch to the first unused table slot and initializes its history to the configured default prediction. If the table is full, the implementation replaces entries using a circular replacement index.

`getPrediction()` uses the stored history when the branch PC is already present. If the branch PC is absent, it uses the configured default prediction. When prediction is disabled with a zero-sized table, the function returns not-taken without accessing the table.

The rising-edge fetch logic consults the predictor for the current instruction PC and stores the resulting prediction as the next fetch-stage prediction state.

### Code Locations
- `fetch.hpp`, lines 32-36 — predictor entry stores branch PC, 2-bit history storage, and validity state
- `fetch.hpp`, lines 51-58 — default prediction, replacement index, prediction state, and predictor table
- `fetch.hpp`, lines 60-62 — private insert/lookup/prediction helper declarations
- `fetch.hpp`, lines 66 and 73-74 — runtime-sized constructor and public predictor interface
- `fetch.cpp`, lines 35-55 — insert new predictor entries and handle full-table replacement
- `fetch.cpp`, lines 58-65 — lookup by branch-instruction PC
- `fetch.cpp`, lines 82-94 — retrieve stored/default prediction and handle disabled prediction
- `fetch.cpp`, lines 96-102 — interpret the 2-bit predictor state as taken/not-taken
- `fetch.cpp`, lines 106-110 — size the table from runtime configuration and initialize predictor state
- `fetch.cpp`, line 15 — consult the predictor during the rising-edge fetch

---

# Category E — Shift-Register Implementation

### Claimed Score
**0.5 / 0.5**

### Rubric Requirement
The 2-bit branch history must be updated as a shift register. The implementation must not use an `if` or `switch` ladder that manually enumerates the four predictor states.

### Justification
`recordBranchOutcome()` records the actual outcome of a branch after it becomes known.

If the branch PC is not already in the predictor table, the function first inserts a new entry using the configured default predictor state.

The 2-bit history is then updated by:

1. Shifting the previous history left by one bit.
2. OR-ing the newest taken/not-taken outcome into the low bit.
3. Masking the result with `0b11` so that only the lowest two history bits remain.

This directly implements the required two-bit shift-register behavior and does not enumerate the four states with an `if` or `switch` state machine.

### Code Locations
- `fetch.cpp`, lines 67-80 — record the actual branch result
- `fetch.cpp`, line 79 — shift the previous history, insert the outcome bit, and mask to two bits

---

# Final Self-Assessment

**Claimed Score: 10.0 / 10.0**

This implementation provides the Part III instruction-fetch stage using the required two-phase pipeline behavior. On the rising edge, the fetch stage reads four bytes beginning at the Hart's current program counter through the machine memory interface, stores the resulting instruction in the next pipeline register, calculates the next sequential PC, records the current branch prediction, and increments the instruction counter. On the falling edge, the next instruction and prediction become current and the Hart's PC is updated.

The fetch stage also contains a runtime-sized branch predictor table. Entries are keyed by branch-instruction PC and contain a 2-bit history value. Previously unseen branches use the configured default prediction, while a zero-sized table disables prediction. Actual branch outcomes are recorded using the required two-bit shift-register operation.

The implementation compiles cleanly with my CMake build. A comprehensive test program was also run successfully to verify basic fetching, little-endian instruction values, two-phase PC advancement, sequential fetches, default predictor states, shift-register transitions, independent branch histories, table replacement, disabled prediction, and fetching from a nonzero PC.

> **Before submission:** verify the final line numbers in `fetch.hpp` and `fetch.cpp` after any comment or formatting changes. Also ensure the `Instruction` field on `fetch.hpp` line 25 is named `aluop` exactly as specified by the rubric (the current pasted header spells it `aloup`).
