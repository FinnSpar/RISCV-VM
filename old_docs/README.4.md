# Build Instructions

1. Open a terminal in the root directory of the project, where `CMakeLists.txt` is located.

2. Make sure a C++23-compatible compiler, CMake, and Ninja are installed.

3. Configure the project:

   ```bash
   cmake -S . -B build -G Ninja
   ```

4. Build the project:

   ```bash
   cmake --build build
   ```

# Run Instructions

1. Run the virtual machine from the project root with an input ELF file:

   ```bash
   ./build/ISAProject -i <path-to-elf-file>
   ```

2. Example:

   ```bash
   ./build/ISAProject -i test_riscv32.elf
   ```

3. Other configuration options may also be supplied through the command line or with a configuration file using `-f`.

## AI Disclosure

ChatGPT was used to help review the Part IV decode implementation and explain RISC-V decoding concepts. ChatGPT also generated a temporary `main.cpp` test harness used to test the decode stage; this testing file is not part of the submitted project implementation. The test harness completed 79 decode checks with no failures.

ChatGPT also assisted with drafting and formatting this `README.4.md` file and `RUBRIC.4.md`. The submitted project implementation code was written by me.
