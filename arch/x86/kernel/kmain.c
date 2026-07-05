#include "framebuffer.h"
#include "idt.h"
#include "keyboard.h"
#include "shell.h"
#include "mm.h"

#define RAM_SIZE_KB (128 * 1024)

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

    pmm_init(RAM_SIZE_KB);

    /* Run shell */
    shell_run();

    /* Should never reach here */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
