# rubric.7.md

## COSC 530 ISA Project — Part VII: Writeback

**Name:** Finn Sparks  
**Checkpoint:** Part VII — Writeback

## Self-Assessment

| Category | Maximum | Claimed |
|---|---:|---:|
| A — Build and Structure | 0.5 | 0.5 |
| B — Register Writeback and x0 Semantics | 2.0 | 2.0 |
| C — Syscall Interface and Dispatch (ABI) | 2.0 | 2.0 |
| D — Core Syscalls | 2.0 | 2.0 |
| E — Multi-HART Bootstrapping | 2.5 | 2.5 |
| F — Termination and Determinism | 1.0 | 0.5 |
| **Total** | **10.0** | **9.5** |

On a proportional 15-point scale, this self-assessment is **14.25/15**. The category weights above follow the published 10-point rubric.

## A — Build and Structure — 0.5 / 0.5

I separated writeback into its own header and source file. The submitted sources compiled under C++23 with `-Wall -Wextra -Wpedantic` and produced no warnings.

**Code locations:**

- `include/writeback.hpp`, lines 30–35 — syscall helper, constructor, and clock-edge interface.
- `CMakeLists.txt`, lines 5–6 and 28–29 — C++23 requirement and inclusion of the writeback and controller sources.

## B — Register Writeback and x0 Semantics — 2.0 / 2.0

I latch the memory-stage instruction on the rising edge and commit its result once on the falling edge. Loads use the value already extended by memory. Branches and stores leave the register file unchanged.

**Code locations:**

- `src/writeback.cpp`, lines 12–15, 20–24, and 28–29 — latch the instruction, consume it once, and write the result to a nonzero destination.
- `src/memoryStage.cpp`, lines 69–71, 85–87, and 98 — prepare byte, halfword, and word load results.
- `src/decode.cpp`, lines 163 and 234 — set the store and branch destinations to x0.
- `src/registers.cpp`, lines 11–13 and 25–27 — return zero on x0 reads and discard x0 writes.

## C — Syscall Interface and Dispatch (ABI) — 2.0 / 2.0

Writeback recognizes the full ECALL encoding and dispatches on the 32-bit syscall number in a7. An unsupported call returns `0xDEADBEEF` in a0. The test confirmed that syscall `0x110` takes the error path even though its low byte matches `putchar`.

**Code locations:**

- `src/writeback.cpp`, lines 26–29 — route ECALL to its handler on the falling edge.
- `src/writeback.cpp`, lines 33–37 — read a7 (x17) and select the syscall.
- `src/writeback.cpp`, lines 77–79 — write the unknown-call result to a0 (x10).

## D — Core Syscalls — 2.0 / 2.0

I use one shared mutex for character input and output. In testing, `getchar` returned 255 for an input byte of `0xFF` and `0xFFFFFFFF` for an empty queue. An exit request from HART 1 preserved the caller’s exit code, including zero.

**Code locations:**

- `src/writeback.cpp`, lines 37–43 — write the low byte of a0 to the configured output stream under the lock.
- `src/writeback.cpp`, lines 45–55 — check the queue under the same lock, consume one available byte, and return the result in a0.
- `src/writeback.cpp`, lines 57–59, and `src/machine_controller.cpp`, lines 14–18 — pass a0 to the machine and retain the first exit request.

## E — Multi-HART Bootstrapping — 2.5 / 2.5

I pass the target ID, entry PC, and argument from the caller’s a0–a2. In the manually clocked test, the target stayed parked on the rising edge, woke on the falling edge, and fetched from the requested PC on its next fetch edge. Self-stop and restart at a new PC also passed.

**Code locations:**

- `src/writeback.cpp`, lines 61–68 — read the three start arguments and return status in the caller’s a0.
- `src/machine_controller.cpp`, lines 24–38 — reject invalid or running targets, set the target’s PC and a0, and wake it.
- `src/writeback.cpp`, lines 70–74 — identify the calling HART for self-stop and return its status.
- `src/machine_controller.cpp`, lines 41–52 — reject invalid or already-parked targets and park a running HART.

## F — Termination and Determinism — 0.5 / 1.0

I claim half credit for the termination decisions. The controller returns the requested exit code, continues while a HART is running, and returns zero when all HARTs are parked.

The same-tick output test expected `AB` in HART-ID order and captured no output. The controller’s writeback collection is empty, so its falling-edge loop commits neither character. Threaded shutdown remains unverified.

**Code locations:**

- `src/machine_controller.cpp`, lines 4–12 — the constructor populates the HART collection only.
- `src/machine_controller.cpp`, lines 62–64 — iterate over the writeback stages and call their falling edges.
- `src/machine_controller.cpp`, lines 67–79 — check explicit exit, running HARTs, and all-parked termination.

## Testing

The three tests included in the submission passed. The separate master test passed five groups covering register writes, syscall I/O, HART management, exit requests, and termination decisions. Its ordered-commit check failed as described in category F.

**Code locations:**

- `src/main.cpp`, lines 16–34 — check wake state, entry PC, and the argument in the target’s x10.
- `src/main.cpp`, lines 36–47 — reject a second start and verify that the target’s state is preserved.
- `src/main.cpp`, lines 49–58 — reject an out-of-range HART ID and report the test result.

## AI Disclosure

I used ChatGPT to explain writeback and HART control, review my implementation, and correct the writeback constructor’s initializer order. ChatGPT also wrote test harnesses, ran the separate master test against my ZIP, and helped draft this rubric and the README.
