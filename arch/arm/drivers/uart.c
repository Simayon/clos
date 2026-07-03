// UART driver for Raspberry Pi 4B
// Using Mini UART (UART1) on GPIO 14/15
// Base address: 0xFE215000 (BCM2711 - RPi4)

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

// Memory-mapped I/O
static inline void mmio_write(unsigned long reg, unsigned int val) {
    *(volatile unsigned int *)reg = val;
}

static inline unsigned int mmio_read(unsigned long reg) {
    return *(volatile unsigned int *)reg;
}

// Delay function
static void delay(unsigned int count) {
    for (unsigned int i = 0; i < count; i++) {
        __asm__ volatile("nop");
    }
}

/**
 * @brief Initialize UART
 */
void uart_init(void) {
    // Enable Mini UART
    mmio_write(AUX_ENABLES, 1);

    // Disable transmitter and receiver during configuration
    mmio_write(AUX_MU_CNTL, 0);

    // Disable interrupts
    mmio_write(AUX_MU_IER, 0);

    // Set 8-bit mode
    mmio_write(AUX_MU_LCR, 3);

    // Set RTS line high
    mmio_write(AUX_MU_MCR, 0);

    // Set baud rate to 115200
    // Baud rate = system_clock / (8 * (baudrate_reg + 1))
    // 250MHz / (8 * (270 + 1)) = 115313 (~115200)
    mmio_write(AUX_MU_BAUD, 270);

    // Configure GPIO pins 14 and 15
    // Set GPIO 14 and 15 to alternate function 5 (UART)
    unsigned int selector = mmio_read(GPFSEL1);
    selector &= ~((7 << 12) | (7 << 15)); // Clear bits for GPIO 14 and 15
    selector |= (2 << 12) | (2 << 15);    // Set alt5
    mmio_write(GPFSEL1, selector);

    // Disable pull up/down for GPIO 14 and 15
    mmio_write(GPPUD, 0);
    delay(150);
    mmio_write(GPPUDCLK0, (1 << 14) | (1 << 15));
    delay(150);
    mmio_write(GPPUDCLK0, 0);

    // Enable transmitter and receiver
    mmio_write(AUX_MU_CNTL, 3);
}

/**
 * @brief Send a character via UART
 */
void uart_putc(char c) {
    // Wait until we can send
    while (!(mmio_read(AUX_MU_LSR) & 0x20)) {
        __asm__ volatile("nop");
    }

    // Write character
    mmio_write(AUX_MU_IO, (unsigned int)c);
}

/**
 * @brief Receive a character via UART
 */
char uart_getc(void) {
    // Wait until data is ready
    while (!(mmio_read(AUX_MU_LSR) & 0x01)) {
        __asm__ volatile("nop");
    }

    // Read and return character
    return (char)(mmio_read(AUX_MU_IO) & 0xFF);
}

/**
 * @brief Send a string via UART
 */
void uart_puts(const char *str) {
    while (*str) {
        // Convert newline to CR+LF
        if (*str == '\n') {
            uart_putc('\r');
        }
        uart_putc(*str++);
    }
}

/**
 * @brief Print a hexadecimal number
 */
void uart_puthex(unsigned long n) {
    const char hex[] = "0123456789ABCDEF";
    uart_puts("0x");

    for (int i = 60; i >= 0; i -= 4) {
        uart_putc(hex[(n >> i) & 0xF]);
    }
}

/**
 * @brief Print an unsigned decimal number
 */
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

    // Print in reverse order
    while (i > 0) {
        uart_putc(buffer[--i]);
    }
}
