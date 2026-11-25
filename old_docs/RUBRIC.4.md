# RUBRIC.4.md

## COSC 530 ISA Project — Part IV: Decoding

**Name:** Finn Sparks  
**Checkpoint:** Part IV — Decoding

## Self-Assessment

| Category | Maximum | Claimed |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — Opcode Decode and Type Classification | 1.5 | 1.5 |
| C — Field Extraction and Immediate Reconstruction | 2.5 | 2.5 |
| D — Operand Selection and Register-File Reads | 2.5 | 2.5 |
| E — ALU Operation Decode | 1.5 | 1.5 |
| F — Special-Case Instructions and PC-Relative Setup | 1.5 | 1.5 |
| **Total** | **10.0** | **10.0** |

## A — Build and Structure — 0.5 / 0.5

The project builds successfully with CMake, and the decode stage is separated into `src/decode.cpp` and `include/decode.hpp`.

**Code location:** `src/decode.cpp`, entire file; `include/decode.hpp`.

## B — Opcode Decode and Type Classification — 1.5 / 1.5

`getInstType()` extracts the 7-bit opcode and maps supported opcodes to their instruction type. Unknown opcodes return `InstType::Illegal`. Illegal instructions park the Hart and inject a NOP bubble.

**Code locations:**
- `src/decode.cpp`, lines 344-378 — opcode/type classification
- `src/decode.cpp`, lines 331-335 — illegal-instruction handling

## C — Field Extraction and Immediate Reconstruction — 2.5 / 2.5

The decode stage extracts the required register/function fields and reconstructs I, S, B, U, and J immediates. Immediates are passed through the Part I `signExtend()` function where required. Shift immediates are masked to five bits.

**Code locations:**
- `src/decode.cpp`, lines 17-35 — R-type fields
- `src/decode.cpp`, lines 37-143 — I-type fields/immediate and shifts
- `src/decode.cpp`, lines 145-177 — S-type immediate
- `src/decode.cpp`, lines 210-247 — B-type immediate
- `src/decode.cpp`, lines 249-279 — J-type immediate

## D — Operand Selection and Register-File Reads — 2.5 / 2.5

Register operands are read during the rising edge. R-type uses `rs1` and `rs2`; I-type uses `rs1` and the immediate; S-type uses `rs1 + immediate` with the value from `rs2` stored in `disp_strval`; B-type reads both source registers. B- and S-type instructions set `rd` to zero.

**Code locations:**
- `src/decode.cpp`, lines 25-26 — R-type operands
- `src/decode.cpp`, lines 44-47 — I-type operands
- `src/decode.cpp`, lines 154-161 — S-type operands/store value
- `src/decode.cpp`, lines 226-233 — B-type operands

## E — ALU Operation Decode — 1.5 / 1.5

The decode stage selects the ALU operation from opcode, `funct3`, and `funct7` where needed. ADD/SUB and SRL/SRA are distinguished correctly, M-extension operations respect `mEnabled`, LOAD/STORE use ADD, and branches use SUB.

**Code locations:**
- `src/decode.cpp`, lines 381-468 — R-type and M-extension ALU decode
- `src/decode.cpp`, lines 50-120 — I-type and LOAD ALU decode
- `src/decode.cpp`, line 161 — STORE uses ADD
- `src/decode.cpp`, line 233 — BRANCH uses SUB

## F — Special-Case Instructions and PC-Relative Setup — 1.5 / 1.5

LUI uses zero plus the upper immediate, AUIPC uses the instruction's own PC plus the upper immediate, JAL reconstructs and stores its PC-relative displacement, and JALR is decoded as an I-type using `rs1 + immediate`.

**Code locations:**
- `src/decode.cpp`, lines 179-208 — LUI and AUIPC
- `src/decode.cpp`, lines 249-279 — JAL
- `src/decode.cpp`, lines 122-130 — JALR

## Testing

A temporary AI-generated `main.cpp` test harness was used to exercise the decode stage. It ran 79 checks covering the major R/I/S/B/U/J paths, immediate reconstruction, M/A enable and disable behavior, special instructions, and illegal-instruction handling. All 79 checks passed. The temporary test harness is not part of the submitted project implementation.

## AI Disclosure

ChatGPT was used as a learning/debugging aid while I implemented the decode stage. It helped explain decoding concepts, review my implementation, and identify issues. ChatGPT generated the temporary decode testing `main.cpp`, which is allowed testing code and is not part of the submitted project implementation.

ChatGPT also assisted with drafting and formatting this `RUBRIC.4.md` and `README.4.md`. The submitted project implementation code was written by me.
