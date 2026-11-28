# Shared test macros. CHECK prints '.' on pass, 'F' on fail and records the
# failing check id in s11. FINISH prints '\n' and exits with s11 (0 = all passed).
.macro CHECK reg, val, id
    li   s10, \val
    beq  \reg, s10, pass_\@
    li   s11, \id
    li   a7, 16
    li   a0, 'F'
    ecall
    j    done_\@
pass_\@:
    li   a7, 16
    li   a0, '.'
    ecall
done_\@:
.endm
.macro FINISH
    li   a7, 16
    li   a0, 10
    ecall
    li   a7, 0
    mv   a0, s11
    ecall
1:  j 1b
.endm
