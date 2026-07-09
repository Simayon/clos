/**
 * @file uart.c
 * @brief UART driver for Raspberry Pi 4B (Mini UART, BCM2711)
 *
 * Uses Mini UART (UART1) on GPIO 14/15, base address 0xFE215000.
 */

#include "uart.h"

// Mini UART registers (offsets from base)
#define UART_BASE       0xFE215000

#define AUX_ENABLES     (UART_BASE + 0x04)
#define AUX_MU_IO       (UART_BASE + 0x40)
#define AUX_MU_IER      (UART_BASE + 0x44)
#define AUX_MU_IIR      (UART_BASE + 0x48)
#define AUX_MU_LCR      (UART_BASE + 0x4C)
#define AUX_MU_MCR      (UART_BASE + 0x50)
#define AUX_MU_LSR      (UART_BASE + 0x54)
#define AUX_MU_CNTL     (UART_BASE + 0x60)
#define AUX_MU_BAUD     (UART_BASE + 0x68)

// GPIO registers
#define GPFSEL1         0xFE200004
#define GPPUD           0xFE200094
#define GPPUDCLK0       0xFE200098

static inline void mmio_write(unsigned long reg, unsigned int val) {
    *(volatile unsigned int *)reg = val;
}

static inline unsigned int mmio_read(unsigned long reg) {
    return *(volatile unsigned int *)reg;
}

/** @brief Busy-wait spin, used for the GPIO pull-up/down clock timing */
static void delay(unsigned int count) {
    for (unsigned int i = 0; i < count; i++) {
        __asm__ volatile("nop");
    }
}

void uart_init(void) {
    mmio_write(AUX_ENABLES, 1);      // enable Mini UART

    mmio_write(AUX_MU_CNTL, 0);      // disable tx/rx while configuring
    mmio_write(AUX_MU_IER, 0);       // disable interrupts, we poll instead
    mmio_write(AUX_MU_LCR, 3);       // 8-bit mode
    mmio_write(AUX_MU_MCR, 0);       // RTS line high

    // baud = system_clock / (8 * (reg + 1)); 250MHz / (8*271) = ~115200
    mmio_write(AUX_MU_BAUD, 270);

    // GPIO 14/15 to alternate function 5 (UART), instead of default GPIO mode
    unsigned int selector = mmio_read(GPFSEL1);
    selector &= ~((7 << 12) | (7 << 15));
    selector |= (2 << 12) | (2 << 15);
    mmio_write(GPFSEL1, selector);

    // disable pin pull-up/down per the BCM2711 GPIO clocking sequence
    mmio_write(GPPUD, 0);
    delay(150);
    mmio_write(GPPUDCLK0, (1 << 14) | (1 << 15));
    delay(150);
    mmio_write(GPPUDCLK0, 0);

    mmio_write(AUX_MU_CNTL, 3);      // enable tx/rx
}

void uart_putc(char c) {
    while (!(mmio_read(AUX_MU_LSR) & 0x20)) {  // wait for tx-ready bit
        __asm__ volatile("nop");
    }

    mmio_write(AUX_MU_IO, (unsigned int)c);
}

char uart_getc(void) {
    while (!(mmio_read(AUX_MU_LSR) & 0x01)) {  // wait for rx-ready bit
        __asm__ volatile("nop");
    }

    return (char)(mmio_read(AUX_MU_IO) & 0xFF);
}

void uart_puts(const char *str) {
    while (*str) {
        if (*str == '\n') {
            uart_putc('\r');  // terminals expect CRLF, not bare LF
        }
        uart_putc(*str++);
    }
}

void uart_puthex(unsigned long n) {
    const char hex[] = "0123456789ABCDEF";
    uart_puts("0x");

    for (int i = 60; i >= 0; i -= 4) {
        uart_putc(hex[(n >> i) & 0xF]);
    }
}

void uart_putdec(unsigned long n) {
    if (n == 0) {
        uart_putc('0');
        return;
    }

    char buffer[20];
    int i = 0;

    while (n > 0) {
        buffer[i++] = '0' + (n % 10);
        n /= 10;
    }

    // digits came out least-significant-first, so print back to front
    while (i > 0) {
        uart_putc(buffer[--i]);
    }
}
