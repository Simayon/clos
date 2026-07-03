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

    /* Initialize IDT */
    idt_init();

    /* Initialize keyboard driver */
    keyboard_init();

    /* Run shell */
    shell_run();

    /* Should never reach here */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
