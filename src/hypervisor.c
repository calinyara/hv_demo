#include <stdint.h>
#include "uart.h"

static inline uint64_t read_currentel(void) {
    uint64_t el;
    asm volatile ("mrs %0, CurrentEL" : "=r"(el));
    return (el >> 2) & 0x3;
}

static inline void write_hcr_el2(uint64_t val) { asm volatile("msr HCR_EL2, %0" :: "r"(val) : "memory"); }
static inline void write_vttbr_el2(uint64_t val) { asm volatile("msr VTTBR_EL2, %0" :: "r"(val) : "memory"); }
static inline void write_sctlr_el1(uint64_t val) { asm volatile("msr SCTLR_EL1, %0" :: "r"(val) : "memory"); }
static inline void write_sp_el1(uint64_t val) { asm volatile("msr SP_EL1, %0" :: "r"(val)); }
static inline void write_elr_el2(uint64_t val) { asm volatile("msr ELR_EL2, %0" :: "r"(val)); }
static inline void write_spsr_el2(uint64_t val) { asm volatile("msr SPSR_EL2, %0" :: "r"(val)); }
static inline void write_vbar_el2(uint64_t val) { asm volatile("msr VBAR_EL2, %0" :: "r"(val) : "memory"); }
static inline void isb(void) { asm volatile("isb" ::: "memory"); }
static inline void dsb_sy(void) { asm volatile("dsb sy" ::: "memory"); }
static inline uint64_t read_esr_el2(void) { uint64_t v; asm volatile("mrs %0, ESR_EL2" : "=r"(v)); return v; }
static inline uint64_t read_elr_el2(void) { uint64_t v; asm volatile("mrs %0, ELR_EL2" : "=r"(v)); return v; }
static inline uint64_t read_spsr_el2(void) { uint64_t v; asm volatile("mrs %0, SPSR_EL2" : "=r"(v)); return v; }
static inline uint64_t read_hcr_el2(void) { uint64_t v; asm volatile("mrs %0, HCR_EL2" : "=r"(v)); return v; }

extern void guest_entry(void);
extern void el2_enter_guest(void);
extern char el2_vectors[];
void el2_trap_notify(void);

// Trap info globals filled by assembly handler
volatile uint64_t g_last_esr_el2 = 0;
volatile uint64_t g_last_elr_el2 = 0;
volatile uint64_t g_last_spsr_el2 = 0;
volatile uint64_t g_last_far_el2 = 0;
volatile uint64_t g_el2_shell_lr = 0;

static void print_hex64(uint64_t val) {
    const char *hex = "0123456789abcdef";
    for (int i = 60; i >= 0; i -= 4) {
        uart_putc(hex[(val >> i) & 0xF]);
    }
}

static void print_u64(uint64_t v) { print_hex64(v); }

static int str_eq(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == 0 && *b == 0;
}

static int str_starts(const char *s, const char *p) {
    while (*p && *s == *p) { s++; p++; }
    return *p == 0;
}

static void shell_print_help(void) {
    uart_puts("Commands:\n");
    uart_puts("  help        - show this help\n");
    uart_puts("  state       - show EL2 state and last trap\n");
    uart_puts("  guest run   - run guest (prints hello guest, traps back)\n");
    uart_puts("  guest reset - reset guest entry/sp\n");
}

static void print_state(void) {
    uart_puts("CurrentEL=0x"); print_u64(read_currentel()); uart_puts(" HCR_EL2=0x"); print_u64(read_hcr_el2()); uart_puts("\n");
    uart_puts("Last trap: ESR_EL2=0x"); print_u64(g_last_esr_el2);
    uart_puts(" ELR_EL2=0x"); print_u64(g_last_elr_el2);
    uart_puts(" SPSR_EL2=0x"); print_u64(g_last_spsr_el2);
    uart_puts(" FAR_EL2=0x"); print_u64(g_last_far_el2); uart_puts("\n");
}

static void prepare_guest_context(void) {
    // Minimal EL1 context
    write_sctlr_el1(0x00C50838);
    write_sp_el1(0x40210000UL);
}

static void cmd_guest_run(void) {
    prepare_guest_context();
    write_elr_el2((uint64_t)guest_entry);
    // EL1h, mask DAIF
    uint64_t spsr = (1ULL<<9)|(1ULL<<8)|(1ULL<<7)|(1ULL<<6)|0b0101;
    write_spsr_el2(spsr);
    uart_puts("[EL2] entering guest...\n");
    el2_enter_guest();
    // Print trap dump on return so用户可见
    uart_puts("[EL2] trap ESR=0x"); print_u64(g_last_esr_el2);
    uart_puts(" ELR=0x"); print_u64(g_last_elr_el2);
    uart_puts("\n");
    // Ensure only shell prints the prompt on next loop
    uart_puts("[EL2] guest trapped back.\n");
}

static void cmd_guest_reset(void) {
    g_last_esr_el2 = g_last_elr_el2 = g_last_spsr_el2 = g_last_far_el2 = 0;
    uart_puts("guest state reset.\n");
}

static void shell_loop(void) {
    char buf[128];
    for (;;) {
        uart_puts("hv> ");
        // Read line
        unsigned idx = 0;
        for (;;) {
            char c = uart_getc_blocking();
            if (c == '\r' || c == '\n') {
                uart_puts("\n");
                buf[idx] = '\0';
                break;
            } else if ((c == 0x7F || c == '\b') && idx > 0) {
                idx--; uart_puts("\b \b");
            } else if (idx + 1 < sizeof(buf)) {
                buf[idx++] = c;
                uart_putc(c);
            }
        }

        if (idx == 0) continue;
        if (str_eq(buf, "help")) { shell_print_help(); continue; }
        if (str_eq(buf, "state")) { print_state(); continue; }
        if (str_starts(buf, "guest run")) { cmd_guest_run(); continue; }
        if (str_starts(buf, "guest reset")) { cmd_guest_reset(); continue; }
        uart_puts("unknown command. type 'help'\n");
    }
}

void hypervisor_main(void) {
    uart_init();
    uart_puts("hello hypervisor\n");

    // Minimal EL2 config: Enable traps on WFI/WFE so guest can't hang the shell
    // HCR_EL2: RW=1 (EL1 AArch64), TWE=1, TWI=1, IMO=1, FMO=1 (route physical IRQ/FIQ to EL2 just in case)
    write_hcr_el2((1ULL << 31) | (1ULL << 14) | (1ULL << 13) | (1ULL << 4) | (1ULL << 3));
    isb();

    // We will identity-run without stage-2 translation for simplicity (QEMU allows this)
    write_vttbr_el2(0);

    // Prepare EL1 context: disable MMU/caches, set SP, set ELR to guest entry
    prepare_guest_context();

    // SPSR: D,A,I,F masked off? we enable IRQs masked (set bits), EL1h mode
    uint64_t spsr = (1ULL<<9)|(1ULL<<8)|(1ULL<<7)|(1ULL<<6)|0b0101;
    write_spsr_el2(spsr);

    // Install EL2 vectors
    write_vbar_el2((uint64_t)el2_vectors);
    isb();

    // Shell loop for interactive control
    shell_loop();
}

// (removed debug notify)


