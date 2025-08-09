.section .text
.p2align 11
.global el2_vectors
.global el2_trap_exit
.global el2_enter_guest

// External globals defined in C
.extern g_last_esr_el2
.extern g_last_elr_el2
.extern g_last_spsr_el2
.extern g_last_far_el2
.extern g_el2_shell_lr

// Vector base for EL2 exceptions (AArch64)
// 0x000/0x080/0x100/0x180: current EL SP0
// 0x200/0x280/0x300/0x380: current EL SPx
// 0x400/0x480/0x500/0x580: from lower EL AArch64 (guest)
// 0x600/0x680/0x700/0x780: from lower EL AArch32
el2_vectors:
    // 0x000: Synchronous current EL SP0
    b .
    .p2align 7
    // 0x080: IRQ current EL SP0
    b .
    .p2align 7
    // 0x100: FIQ current EL SP0
    b .
    .p2align 7
    // 0x180: SError current EL SP0
    b .
    .p2align 7

    // 0x200: Synchronous current EL SPx
    b .
    .p2align 7
    // 0x280: IRQ current EL SPx
    b .
    .p2align 7
    // 0x300: FIQ current EL SPx
    b .
    .p2align 7
    // 0x380: SError current EL SPx
    b .
    .p2align 7

    // 0x400: Synchronous from lower EL AArch64 (guest traps)
    bl el2_sync_lower
    b el2_trap_exit
    .balign 128
    // 0x480: IRQ from lower EL AArch64
    b .
    .balign 128
    // 0x500: FIQ from lower EL AArch64
    b .
    .balign 128
    // 0x580: SError from lower EL AArch64
    b .
    .balign 128

    // 0x600: Synchronous from lower EL AArch32
    b .
    .balign 128
    // 0x680: IRQ from lower EL AArch32
    b .
    .balign 128
    // 0x700: FIQ from lower EL AArch32
    b .
    .balign 128
    // 0x780: SError from lower EL AArch32
    b .
    .balign 128

// Handler for synchronous exception from lower EL (EL1 AArch64)
// Saves ESR_EL2/ELR_EL2/SPSR_EL2/FAR_EL2 and returns to shell via el2_trap_exit
el2_sync_lower:
    // Read syndrome and other registers
    mrs x1, ESR_EL2
    mrs x2, ELR_EL2
    mrs x3, SPSR_EL2
    mrs x4, FAR_EL2

    // Store to globals
    adrp x0, g_last_esr_el2
    str  x1, [x0, :lo12:g_last_esr_el2]
    adrp x0, g_last_elr_el2
    str  x2, [x0, :lo12:g_last_elr_el2]
    adrp x0, g_last_spsr_el2
    str  x3, [x0, :lo12:g_last_spsr_el2]
    adrp x0, g_last_far_el2
    str  x4, [x0, :lo12:g_last_far_el2]

    // No debug print; silent trap record

    // If HVC trapped (ESR.EC=0x16) or WFx (0x01), advance ELR by 4
    ubfx x5, x1, #26, #6
    cmp x5, #0x16
    beq 1f
    cmp x5, #0x01
    b.ne 2f
1:  add x2, x2, #4
    msr ELR_EL2, x2
2:

    ret

// Bridge to enter guest and arrange return to C after a trap
// Called from C with BL. We capture LR in x19, then ERET into EL1.
el2_enter_guest:
    // Save shell return address (LR) to global before entering EL1
    adrp x0, g_el2_shell_lr
    str  x30, [x0, :lo12:g_el2_shell_lr]
    eret

// Vector handler will branch here to return to the saved LR
el2_trap_exit:
    // Load saved LR and return to shell code in EL2
    adrp x0, g_el2_shell_lr
    ldr  x30, [x0, :lo12:g_el2_shell_lr]
    ret


