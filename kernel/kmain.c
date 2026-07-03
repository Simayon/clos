#include "framebuffer.h"
#include "idt.h"
#include "keyboard.h"
#include "shell.h"

/**
 * @brief Kernel main entry point
 *
 * Called by the bootloader after setting up protected mode.
 * This is where kernel initialization begins.
 */
void kmain(void) {
    /* Initialize framebuffer */
    fb_init();

    /* Show initialization messages */
    fb_write_string("Initializing CLOS...\n", FB_LIGHT_CYAN, FB_BLACK);

    /* Initialize IDT */
    fb_write_string("Setting up interrupts...", FB_WHITE, FB_BLACK);
    idt_init();
    fb_write_string(" OK\n", FB_LIGHT_GREEN, FB_BLACK);

    /* Initialize keyboard driver */
    fb_write_string("Initializing keyboard...", FB_WHITE, FB_BLACK);
    keyboard_init();
    fb_write_string(" OK\n", FB_LIGHT_GREEN, FB_BLACK);

    /* Small delay to let hardware stabilize */
    fb_write_string("Starting shell...\n\n", FB_WHITE, FB_BLACK);
    for (volatile int i = 0; i < 10000000; i++) {
        /* Delay loop */
    }

    /* Run shell */
    shell_run();

    /* Should never reach here */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
