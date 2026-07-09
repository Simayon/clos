/**
 * @file kmain_arm.c
 * @brief ARM kernel entry point (currently a UART bring-up smoke test)
 */

#include "uart.h"

/**
 * @brief Kernel main entry point for ARM
 *
 * Called by the boot code after setting up the stack and clearing BSS.
 */
void kmain(void) {
    /* Initialize UART */
    uart_init();

    /* Print welcome message */
    uart_puts("\n");
    uart_puts("=====================================\n");
    uart_puts("  CLOS - ARM Edition (Raspberry Pi 4B)\n");
    uart_puts("=====================================\n");
    uart_puts("\n");

    uart_puts("Kernel started successfully!\n");
    uart_puts("Architecture: ARMv8-A (AArch64)\n");
    uart_puts("Platform: Raspberry Pi 4B\n");
    uart_puts("\n");

    // Get current exception level
    unsigned long el;
    __asm__ volatile("mrs %0, CurrentEL" : "=r" (el));
    el = (el >> 2) & 3;

    uart_puts("Current Exception Level: EL");
    uart_putdec(el);
    uart_puts("\n");

    // Simple test
    uart_puts("\nUART test: Sending characters...\n");
    for (char c = 'A'; c <= 'Z'; c++) {
        uart_putc(c);
        uart_putc(' ');
    }
    uart_puts("\n");

    uart_puts("\nHex test: ");
    uart_puthex(0xDEADBEEF);
    uart_puts("\n");

    uart_puts("\nKernel initialization complete.\n");
    uart_puts("Entering idle loop...\n\n");

    /* Enter idle loop */
    while (1) {
        __asm__ volatile("wfe"); // Wait for event
    }
}
