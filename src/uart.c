#include <stdint.h>
#include "uart.h"

// QEMU virt: use PL011 at 0x09000000
#define UART0_BASE 0x09000000UL

static inline void mmio_write(uint64_t reg, uint32_t val) {
    *(volatile uint32_t *)reg = val;
}

static inline uint32_t mmio_read(uint64_t reg) {
    return *(volatile uint32_t *)reg;
}

#define UART_DR   (UART0_BASE + 0x00)
#define UART_FR   (UART0_BASE + 0x18)
#define UART_IBRD (UART0_BASE + 0x24)
#define UART_FBRD (UART0_BASE + 0x28)
#define UART_LCRH (UART0_BASE + 0x2C)
#define UART_CR   (UART0_BASE + 0x30)
#define UART_IMSC (UART0_BASE + 0x38)

void uart_init(void) {
    // Disable UART
    mmio_write(UART_CR, 0);
    // Mask interrupts
    mmio_write(UART_IMSC, 0);
    // Set baud rate divisors for 115200 with 24 MHz ref (QEMU tolerant)
    mmio_write(UART_IBRD, 13);
    mmio_write(UART_FBRD, 2);
    // 8N1, FIFO disabled
    mmio_write(UART_LCRH, (3 << 5));
    // Enable UART, TX only
    mmio_write(UART_CR, (1 << 9) | (1 << 8) | 1);
}

void uart_putc(char c) {
    // Wait for TX FIFO not full
    while (mmio_read(UART_FR) & (1 << 5)) {
    }
    mmio_write(UART_DR, (uint32_t)c);
}

void uart_puts(const char *s) {
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

int uart_getc_nonblock(void) {
    if (mmio_read(UART_FR) & (1 << 4)) { // RXFE - receive FIFO empty
        return -1;
    }
    return (int)(mmio_read(UART_DR) & 0xFF);
}

char uart_getc_blocking(void) {
    int c;
    while ((c = uart_getc_nonblock()) < 0) { }
    return (char)c;
}


