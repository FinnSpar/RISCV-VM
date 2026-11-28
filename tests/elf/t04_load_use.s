# t04: load-use hazards, sub-word loads with sign/zero extension, stores of
# just-produced or just-loaded values, and a loaded value used as an address.
    .include "check.inc"
    .text
    .globl _start
_start:
    li   s11, 0
    li   t0, 0x8000
    li   t1, -2
    sw   t1, 0(t0)
    lw   t2, 0(t0)
    addi t3, t2, 3          # load-use dist 1 -> 1
    lb   t4, 0(t0)          # 0xFE sign-extended -> -2
    add  t5, t4, t4         # load-use -> -4
    lbu  t6, 0(t0)          # -> 254
    lh   a2, 0(t0)          # -> -2
    lhu  a3, 0(t0)          # -> 65534
    sub  a4, a3, a2         # -> 65536
    addi a5, zero, 42
    sw   a5, 4(t0)          # store data produced dist 1
    lw   s1, 4(t0)
    sw   s1, 8(t0)          # store data straight from a load
    lw   s2, 8(t0)          # -> 42
    li   s3, 0x8040
    sw   s3, 12(t0)
    lw   s4, 12(t0)
    sw   a5, 0(s4)          # loaded value used as base address
    lw   s5, 0(s4)          # -> 42
    li   s6, 0x11223344
    sw   s6, 16(t0)
    sb   zero, 17(t0)       # -> 0x11220044
    li   s7, 0xBEEF
    sh   s7, 18(t0)         # -> 0xBEEF0044
    lw   s8, 16(t0)
    CHECK t3, 1, 1
    CHECK t5, -4, 2
    CHECK t6, 254, 3
    CHECK a4, 65536, 4
    CHECK s2, 42, 5
    CHECK s5, 42, 6
    CHECK s8, 0xBEEF0044, 7
    FINISH
