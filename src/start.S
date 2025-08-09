.section .text.boot
.globl _start
_start:
    // Set up a minimal stack in DRAM near kernel
    ldr x0, =0x400A0000
    mov sp, x0

    // Zero .bss
    adrp x0, __bss_start
    add  x0, x0, :lo12:__bss_start
    adrp x1, __bss_end
    add  x1, x1, :lo12:__bss_end
1:
    cmp x0, x1
    b.hs 2f
    str xzr, [x0], #8
    b 1b
2:

    // Detect current EL
    mrs x0, CurrentEL
    lsr x0, x0, #2
    // If EL3, configure to drop to EL2h
    cmp x0, #3
    b.ne 3f
    // SCR_EL3: NS=1, HCE=1, RW=1 (AArch64 at lower ELs)
    mov x1, #(1 << 0)
    mov x2, #(1 << 8)
    orr x1, x1, x2
    mov x2, #(1 << 10)
    orr x1, x1, x2
    msr SCR_EL3, x1
    // Mask DAIF and set target mode EL2h: M[3:0] = 1001
    mov x1, #0x3C9
    msr SPSR_EL3, x1
    adrp x1, el2_entry
    add  x1, x1, :lo12:el2_entry
    msr ELR_EL3, x1
    eret

3:
    // If EL2, continue; if EL1, halt (we need EL2)
    cmp x0, #2
    b.ne .Lhalt
    b el2_entry

el2_entry:
    bl hypervisor_main

.Lhalt:
    wfe
    b .Lhalt

.align 3
.extern hypervisor_main



