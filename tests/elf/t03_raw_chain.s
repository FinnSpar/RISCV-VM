# t03: register dependencies at distance 1, 2 and 3 (forwarding + decode bypass).
    .include "check.inc"
    .text
    .globl _start
_start:
    li   s11, 0
    addi t0, zero, 5
    addi t0, t0, 3          # dist 1 -> 8
    add  t1, t0, t0         # dist 1, both operands -> 16
    addi t2, zero, 7
    addi t3, zero, 1
    add  t4, t2, t3         # t2 dist 2, t3 dist 1 -> 8
    addi t5, zero, 9
    nop
    nop
    addi t6, t5, 1          # dist 3 -> 10
    addi a1, zero, 100
    addi a2, zero, 1
    addi a3, zero, 2
    add  a4, a1, a1         # dist 3 behind real instructions -> 200
    addi zero, zero, 5      # write to x0 must be discarded
    add  a5, zero, zero     # -> 0, must not forward the 5
    addi s1, zero, 3
    addi s2, zero, 4
    sub  s3, s2, s1         # s2 dist 1, s1 dist 2 -> 1
    addi s4, zero, 1
    slli s4, s4, 1
    slli s4, s4, 1
    slli s4, s4, 1
    addi s4, s4, -1         # 5-long chain -> 7
    lui  s5, 0x12345        # rd = x21 (checks the U-type rd mask fix)
    addi s5, s5, 0x678      # -> 0x12345678
    CHECK t0, 8, 1
    CHECK t1, 16, 2
    CHECK t4, 8, 3
    CHECK t6, 10, 4
    CHECK a4, 200, 5
    CHECK a5, 0, 6
    CHECK s3, 1, 7
    CHECK s4, 7, 8
    CHECK s5, 0x12345678, 9
    FINISH
