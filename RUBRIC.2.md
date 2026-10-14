# RUBRIC.2.md

## COSC 530 ISA Project — Part II: Executable and Linkable Format (ELF)

**Name:** Finn Sparks  
**Checkpoint:** Part II — ELF Loader

---

## Self-Assessment Summary

| Category | Maximum Score | Claimed Score |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — ELF Header Parsing and Validation | 2.5 | 2.5 |
| C — Program Header Table Parsing | 2.0 | 2.0 |
| D — Segment Loading and Zero-Fill | 3.0 | 3.0 |
| E — Entry Point | 1.0 | 1.0 |
| F — Robustness and Endianness | 1.0 | 1.0 |
| **Total** | **10.0** | **10.0** |

---

# Category A — Build and Structure

### Claimed Score
**0.5 / 0.5**

### Rubric Requirement
The Part II code must compile cleanly, and the ELF loader must be separated into its own source file(s).

### Justification
The ELF loader is implemented in its own `elf.cpp` and `elf.hpp` files.

The ELF structures and function declarations are located in `elf.hpp`, while the ELF header parsing/ program header parsing, segment loading, and entry-point setup are implemented in `elf.cpp`. And it all compiles cleaning with my cmake build.

### Code Locations
- `elf.hpp`, lines 14-19 — `ELFHeader` structure
- `elf.hpp`, lines 26-35 — `ProgramHeader` structure
- `elf.hpp`, lines 40-52 — ELF function declarations
- `elf.cpp`, lines 15-99 — ELF header parser
- `elf.cpp`, lines 106-210 — program header parser
- `elf.cpp`, lines 217-263 — ELF segment loader
- `elf.cpp`, lines 267-269 — entry-point setup

---

# Category B — ELF Header Parsing and Validation

### Claimed Score
**2.5 / 2.5**

### Rubric Requirement
The loader must correctly read the 52-byte ELF32 header and validate:

- ELF magic
- Executable type
- RISC-V architecture
- 32-bit ELF format

### Justification
`parseELFHeader` reads the complete 52-byte ELF32 header into a byte buffer and rejects the file if the header cannot be fully read.

The function validates:

- `e_ident` against the ELF magic bytes
- `e_type` as an executable
- `e_machine` as RISC-V
- `e_bitsize` as 32-bit
- `e_osabi` as 0
- `e_endian` as little-endian
- `e_version` as version 1

After validation and checking, the ELF header values that are needed later are reconstructed from their individual little-endian bytes and stored in the `ELFHeader` structure.

### Code Locations
- `elf.cpp`, lines 15-28 — open file and read the 52-byte ELF header
- `elf.cpp`, lines 31-33 — ELF magic validation
- `elf.cpp`, lines 36-38 — executable validation
- `elf.cpp`, lines 41-43 — RISC-V validation
- `elf.cpp`, lines 46-48 — 32-bit validation
- `elf.cpp`, lines 51-53 — `e_osabi` validation
- `elf.cpp`, lines 56-58 — little-endian validation
- `elf.cpp`, lines 61-63 — ELF version validation
- `elf.cpp`, lines 68-74 — parsing `e_entry`
- `elf.cpp`, lines 77-83 — parsing `e_phoff`
- `elf.cpp`, lines 86-89 — parsing `e_phentsize`
- `elf.cpp`, lines 92-95 — parsing `e_phnum`

---

# Category C — Program Header Table Parsing

### Claimed Score
**2.0 / 2.0**

### Rubric Requirement
The loader must:

- Seek to `e_phoff`
- Process exactly `e_phnum` entries
- Use the correct ELF32 program header layout
- Read all program header fields at the correct offsets
- Filter on `p_type == PT_LOAD`

### Justification
`parseProgramHeader` validates that each program header is 32 bytes, seeks to the location specified by `e_phoff`, and iterates exactly `e_phnum` times.

Each 32-byte header is parsed into the complete ELF32 program header structure:

- `p_type`
- `p_offset`
- `p_vaddr`
- `p_paddr`
- `p_filesz`
- `p_memsz`
- `p_flags`
- `p_align`

Each field is reconstructed manually in little-endian order.

Only program headers with `p_type == 1`, which represents `PT_LOAD`, are added to the returned vector.

### Code Locations
- `elf.cpp`, lines 106-111 — open ELF file
- `elf.cpp`, lines 114-116 — validate program header size
- `elf.cpp`, lines 122-125 — seek to `e_phoff`
- `elf.cpp`, line 128 — iterate exactly `e_phnum` entries
- `elf.cpp`, lines 133-141 — read and validate each 32-byte program header
- `elf.cpp`, lines 147-200 — decode all program header fields
- `elf.cpp`, lines 203-206 — filter on `PT_LOAD`

---

# Category D — Segment Loading and Zero-Fill

### Claimed Score
**3.0 / 3.0**

### Rubric Requirement
For each loadable segment, the loader must:

- Seek to `p_offset`
- Read exactly `p_filesz` bytes
- Copy those bytes to memory starting at `p_vaddr`
- Zero-fill the remaining `p_memsz - p_filesz` bytes
- Correctly handle multiple loadable segments

### Justification
`loadELF` iterates through all program headers previously filtered as `PT_LOAD`.

For each loadable segment, the loader:

1. Verifies that `p_memsz` is not smaller than `p_filesz`.
2. Seeks to `p_offset` in the ELF file.
3. Reads exactly `p_filesz` bytes into a byte buffer.
4. Verifies that the complete segment data exists.
5. Copies each byte into machine memory starting at `p_vaddr`.
6. Explicitly writes zeros from `p_filesz` through `p_memsz`.

This correctly handles the case where a segment occupies more space in memory than it does in the ELF file.

### Code Locations
- `elf.cpp`, lines 217-222 — open ELF file
- `elf.cpp`, line 224 — iterate through all loadable segments
- `elf.cpp`, lines 226-228 — validate `p_memsz >= p_filesz`
- `elf.cpp`, lines 231-234 — seek to `p_offset`
- `elf.cpp`, lines 237-242 — read exactly `p_filesz` bytes
- `elf.cpp`, lines 251-253 — copy segment bytes to `p_vaddr`
- `elf.cpp`, lines 257-261 — zero-fill remaining `p_memsz - p_filesz` bytes

---

# Category E — Entry Point

### Claimed Score
**1.0 / 1.0**

### Rubric Requirement
After loading is complete, the Hart program counter must be initialized to the `e_entry` value from the ELF header.

### Justification
The ELF parser stores `e_entry` in `ELFHeader.eEntry`.

The `setEntryPoint` function receives the target Hart and parsed ELF header and sets the Hart's program counter to `eEntry`.

This function is intended to be called after the ELF segments have been loaded into memory.

### Code Locations
- `elf.cpp`, lines 68-74 — parse and store `e_entry`
- `elf.cpp`, lines 267-269 — set Hart PC to `e_entry`

---

# Category F — Robustness and Endianness

### Claimed Score
**1.0 / 1.0**

### Rubric Requirement
All multi-byte ELF values must be interpreted as little-endian, and malformed ELF input must fail safely instead of causing crashes or invalid memory accesses.

### Justification
All ELF header and program header multi-byte fields are manually reconstructed from individual bytes in little-endian order rather than relying on the host system's structure layout or endianness.

The implementation checks for several malformed or invalid conditions, including:

- Failure to open the ELF file
- Incomplete ELF header
- Invalid ELF magic
- Incorrect architecture or ELF type
- Incorrect endianness
- Incorrect OS ABI
- Incorrect ELF version
- Unsupported program header size
- Failure to seek to the program header table
- Incomplete program headers
- Invalid segment sizes
- Missing segment data
- ELF segments that would exceed machine memory

The memory bounds check is performed before segment bytes are written into machine memory.

### Code Locations
- `elf.cpp`, lines 17-28 — file-open and ELF-header read validation
- `elf.cpp`, lines 31-63 — ELF format validation
- `elf.cpp`, lines 68-95 — explicit little-endian ELF header decoding
- `elf.cpp`, lines 114-141 — program-header size, seek, and read validation
- `elf.cpp`, lines 147-200 — explicit little-endian program header decoding
- `elf.cpp`, lines 226-242 — segment validation and file reading
- `elf.cpp`, lines 245-248 — machine-memory bounds validation

---

# Final Self-Assessment

**Claimed Score: 10.0 / 10.0**

This implmenttation of the elf file correclty reads in the 52 byte header, checks to make sure that the elf file can run on this infrastructure, and sets the needed vallues to the ELf header struct. Then the program reads from the program header table and stores them in a vector of program headers. then `loadELF()` seeks the elf file to the offset, reads the p_filez number of bytes, and writes them (and padded zeros) into the machine memory. None of these functions are called yet, but they will be called in the corret order when they are needed in the caller function.
This implmentation also does the nessisary error checking to ensure a smooth usage, preforming a clean exit whenever a requirement is not met.