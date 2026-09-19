# RUBRIC.1.md

## COSC 530 ISA Project — Part I: Machine

**Name:** Finn Sparks 
**Date:** September 19th, 2026

---

## Self-Assessment Summary

| Category | Max Points | Claimed Points |
|---|---:|---:|
| A — Build and Structure | 0.5 | [0.5] |
| B — Configuration Parsing and Precedence | 1.0 | [1.0] |
| C — Machine Memory | 0.5 | [0.5] |
| D — Register File and x0 Semantics | 1.5 | [1.5] |
| E — PC and CSRs | 1.0 | [1.0] |
| F — Sign Extension | 0.5 | [0.5] |
| **Total** | **5.0** | **[5.0]** |

---

# Category A — Build and Structure

### Claimed Score
**[0.5 / 0.5]**

### Rubric Requirement
The Part I code compiles cleanly, the machine core is separated into its own source files, and there are no external dependencies.

### Justification
I have a Cmake file that allows me to compile and run the entire project. When compiled together, there are no build errors.
The major parts of the project each have thier own cpp/hpp file pair. 
There are no external dependencies.   

### Code Locations
- `CMakeLists.txt`, lines `12-20` — [build configuration, if submitted/relevant]

---

# Category B — Configuration Parsing and Precedence

### Claimed Score
**[1.0 / 1.0]**

### Rubric Requirement
All command-line switches are parsed, configuration files support comments and whitespace-separated key/value pairs, duplicate keys use the last value, precedence is:

`command line > configuration file > default`

and `-mem` accepts unsuffixed values as well as `K`, `M`, and `G`.

### Justification
In config.cpp, each one of the switches are considered and parsed. If an invalid switch is put, the program throws an exception. 
The same switch check that words for files also works for command line, the program removes the '-' character to do this. 
Comments, whitespace, and empty lines are ignored for input config files.
Duplicate keys use last value, as the file reading goes line by line.
The precedence is correct with: `command line > configuration file > default`

### Code Locations
- `config.hpp`, lines `5-86` — [configuration structure/API/defaults]
- `config.cpp`, lines `148-337` — [configuration-file parsing (not -i, -f, -o) not included]
- `config.cpp`, lines `9-66` — [command-line and primary parsing]
- `config.cpp`, lines `101-136` — [`-mem` suffix parsing]

---

# Category C — Machine Memory

### Claimed Score
**[0.5 / 0.5]**

### Rubric Requirement
RAM allocates exactly the configured number of bytes, address `N` refers to byte `N`, and memory is not pre-populated.

### Justification
While the memory is not initaliized, as there is no function to call it, it takes in the correct ammount of bytes, and then makes a memmory array of that size.
Address `N` correclty corresponds to byte `N`. 
Memory is not pre-populated with 0s. 


### Code Locations
- `memory.hpp`, lines `1-19` — [Memory class/API]
- `memory.hpp`, lines `8-11` — [memory allocation]
- `memory.cpp`, lines `11-26` — [read implementation]
- `memory.cpp`, lines `28-35` — [write implementation]

---

# Category D — Register File and x0 Semantics

### Claimed Score
**[1.5 / 1.5]**

### Rubric Requirement
The machine contains 32 32-bit integer registers behind a read/write API. Reads from `x0` always return `0`, and writes to `x0` are discarded. This behavior is enforced inside the register API.

### Justification
Built into the register class, there is an set array of 32 uint8 values as registers. The only way to accecess them is the read() and write() funcitons. 
Reads and writes to 0x always return 0 or do nothing respectively. 

### Code Locations
- `registers.hpp`, lines `4-10` — [register storage/API]
- `registers.cpp`, lines `6-14` — [register read function with 0x handled]
- `registers.cpp`, lines `16-26` — [register write function with 0x handled]

---

# Category E — PC and CSRs

### Claimed Score
**[1.0 / 1.0]**

### Rubric Requirement
Each HART has a non-addressable program counter and the required CSRs with the correct register numbers and read/write behavior. `mhartid` is read-only, and `satp` is hardwired to `0` when the MMU is disabled.

### Justification
[Explain how your Hart class stores the PC and required CSR state.]

### Code Locations
- `hart.hpp`, lines `[start-end]` — [PC and CSR member variables]
- `hart.cpp`, lines `[start-end]` — [Hart initialization]
- `hart.cpp`, lines `[start-end]` — [PC read/write functions]
- `hart.cpp`, lines `[start-end]` — [CSR read implementation]
- `hart.cpp`, lines `[start-end]` — [CSR write implementation]
- `hart.cpp`, lines `[start-end]` — [`mhartid` read-only behavior]
- `hart.cpp`, lines `[start-end]` — [`satp` MMU-off behavior]

### CSR Mapping

| CSR | Address | Access |
|---|---:|---|
| `mhartid` | `0xF14` | Read-only |
| `satp` | `0x180` | Read/write |
| `time` | `0xC01` | Read-only |
| `timeh` | `0xC81` | Read-only |
| `cycle` | `0xC00` | Read-only |
| `cycleh` | `0xC80` | Read-only |
| `instret` | `0xC02` | Read-only |
| `instreth` | `0xC82` | Read-only |

---

# Category F — Sign Extension

### Claimed Score
**[0.5 / 0.5]**

### Rubric Requirement
A function takes a value and a sign-bit index and extends that value to 32 bits without loops or conditionals.

### Justification
[Explain briefly how your sign-extension function works and state that it contains no loop, if/else, ternary, or switch.]

### Code Locations
- `sign_extend.hpp`, lines `[start-end]` — [function declaration]
- `sign_extend.cpp`, lines `[start-end]` — [branchless sign-extension implementation]

---

# Additional Context

[Add any context the GTA needs because only the Part I files are being submitted.]

Example:

- The `Registers` object is owned by each `Hart`, so every HART has an independent register file.
- Physical RAM is managed by the `Memory` class.
- CSR access is handled by the `Hart` class using CSR register numbers rather than array indices.
- The stack pointer is intentionally not initialized by the machine because the project writeup specifies that the provided start code will initialize it.

---

# Final Self-Assessment

I believe this submission earns **[X.X / 5.0]** for Part I.

[Any short final explanation you want to include.]