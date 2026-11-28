# t05: loops (taken backward branches), not-taken branches, signed vs unsigned
# compares, JAL/JALR calls and returns, and recursion with a stack.
    .include "check.inc"
    .text
    .globl _start
_start:
    li   s11, 0
    li   sp, 0x9000
    li   t0, 0
    li   t1, 1
    li   t2, 11
loop:
    add  t0, t0, t1
    addi t1, t1, 1
    bne  t1, t2, loop       # sum 1..10 -> 55
    mv   s1, t0
    li   s2, 0
    li   t3, 5
    li   t4, 6
    beq  t3, t4, skip1      # not taken
    addi s2, s2, 1
skip1:
    blt  t3, t4, skip2      # taken
    addi s2, s2, 100        # must be squashed
skip2:
    li   t5, -1
    li   t6, 1
    bltu t6, t5, skip3      # 1 < 0xFFFFFFFF unsigned: taken
    addi s2, s2, 100
skip3:
    blt  t5, t6, skip4      # -1 < 1 signed: taken
    addi s2, s2, 100
skip4:
    bge  t5, t6, skip5      # not taken
    addi s2, s2, 1          # -> s2 = 2
skip5:
    li   a0, 21
    jal  ra, double         # -> 42
    mv   s3, a0
    li   a0, 5
    jal  ra, fact           # -> 120
    mv   s4, a0
    la   t0, double
    li   a0, 7
    jalr ra, 0(t0)          # indirect call -> 14
    mv   s5, a0
    CHECK s1, 55, 1
    CHECK s2, 2, 2
    CHECK s3, 42, 3
    CHECK s4, 120, 4
    CHECK s5, 14, 5
    FINISH
double:
    add  a0, a0, a0
    ret
fact:
    addi sp, sp, -8
    sw   ra, 4(sp)
    sw   a0, 0(sp)
    li   t0, 2
    blt  a0, t0, fact_base
    addi a0, a0, -1
    jal  ra, fact
    lw   t1, 0(sp)
    mul  a0, a0, t1
    j    fact_done
fact_base:
    li   a0, 1
fact_done:
    lw   ra, 4(sp)
    addi sp, sp, 8
    ret
