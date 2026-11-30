# Build Instructions

1. From the project root, configure and build with CMake and Ninja:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

# Run Instructions

The basic format for runnging this program is:

```bash
./build/ISAProject -i [your ELF file]
```

# Notes/ Status 

- working: RV32IMA + Zicsr, the 5-stage pipeline with forwarding, stalls and precise faults, the syscalls (with both numbering schemes), multi-HART.
- not implemented: SV32, caches in the data path, coherency, threads.

## AI Disclosure

Thoughout the design of this VM, ChatGPT and Claude were used to teach the concepts behind the machine, as well as advice in overall design. All code and comments were written by me. 