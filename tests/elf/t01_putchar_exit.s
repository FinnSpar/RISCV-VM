# t01: Phase 1 smoke test. NO hazards: every producer is followed by 4 NOPs
# before anything reads its register. Prints "OK\n" then exits with code 7.
    .text
    .globl _start
_start:
    addi a7, zero, 16      # putchar
    addi a0, zero, 79      # 'O'
    nop
    nop
    nop
    nop
    ecall
    addi a0, zero, 75      # 'K'
    nop
    nop
    nop
    nop
    ecall
    addi a0, zero, 10      # '\n'
    nop
    nop
    nop
    nop
    ecall
    addi a7, zero, 0       # exit
    addi a0, zero, 7       # exit code 7
    nop
    nop
    nop
    nop
    ecall
    nop                    # padding: never reached architecturally
    nop
    nop
    nop
    nop
    nop
