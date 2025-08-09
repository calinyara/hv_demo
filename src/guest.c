#include <stdint.h>
#include "uart.h"

void guest_entry(void) {
    // EL1 guest prints and then halts
    uart_puts("hello guest\n");
    // Wait for Ctrl+Q (0x11) from UART; then hypercall back to EL2 shell
    for (;;) {
        int c = uart_getc_nonblock();
        if (c == 0x11) { // Ctrl+Q
            asm volatile("hvc #0" ::: "memory");
        }
    }
}


