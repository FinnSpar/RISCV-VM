# Build Instructions

1. Open a terminal in the root directory of the project, where `CMakeLists.txt` is located.

2. Make sure a C++23-compatible compiler, CMake, and Ninja are installed on the Linux system.

3. Configure the project with CMake and Ninja:

   ```bash
   cmake -S . -B build -G Ninja
   ```

4. Build the project:

   ```bash
   cmake --build build
   ```

5. After the build completes successfully, the project executable will be located in the `build` directory.

# Run Instructions

1. Run the virtual machine from the project root and provide an input ELF file with the required `-i` option:

   ```bash
   ./build/ISAProject -i <path-to-elf-file>
   ```

2. Example:

   ```bash
   ./build/ISAProject -i program.elf
   ```

3. A configuration file may also be supplied with `-f`:

   ```bash
   ./build/ISAProject -i program.elf -f config.txt
   ```

4. Configuration options may also be supplied directly on the command line. For example, to use a 64-entry branch predictor with a default prediction of strongly not taken:

   ```bash
   ./build/ISAProject -i program.elf -bp 64 -bpD 0
   ```

5. By default, program output is written to standard output. The `-o` option may be used to specify an output file:

   ```bash
   ./build/ISAProject -i program.elf -o output.txt
   ```
