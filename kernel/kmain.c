#include "framebuffer.h"

/**
 * @brief Kernel main entry point
 *
 * Called by the bootloader after setting up protected mode.
 * This is where kernel initialization begins.
 */
void kmain(void) {
    /* Write 'M' to show we reached kmain (0xB8004 = third character) */
    char *vga = (char *)0xB8000;
    vga[4] = 'M';
    vga[5] = 0x0C;  /* Light red */

    /* Initialize framebuffer */
    fb_init();

    /* Display welcome message */
    fb_write_string("CLOS Operating System v0.1\n", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("==========================\n\n", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("Kernel loaded successfully!\n", FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("Custom bootloader: OK\n", FB_WHITE, FB_BLACK);
    fb_write_string("Protected mode: ACTIVE\n", FB_WHITE, FB_BLACK);
    fb_write_string("Framebuffer: INITIALIZED\n\n", FB_WHITE, FB_BLACK);
    fb_write_string("Welcome to CLOS!\n", FB_LIGHT_MAGENTA, FB_BLACK);

    /* Halt - kernel has nothing else to do yet */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
