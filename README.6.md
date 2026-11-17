# Build Instructions

1. From the project root, configure and build with CMake and Ninja:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

# Run Instructions

Run the Part VI memory-stage test:

```bash
./build/test_memoryStage
```

Expected output:

```text
All basic memory-stage tests passed.
```

The full VM driver is still incomplete, so this checkpoint is best verified through the memory-stage test target.

## AI Disclosure

ChatGPT was used to help explain and review memory-stage concepts, assist with testing, and draft this README and rubric. The submitted implementation code was written by me.
