/**
 * @file kmain.c
 * @brief x86 kernel entry point: bring up drivers, memory, and the shell
 */

#include "framebuffer.h"
#include "idt.h"
#include "keyboard.h"
#include "shell.h"
#include "mm.h"
#include "paging.h"

#define RAM_SIZE_BYTES (128 * 1024 * 1024)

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

    pmm_init(RAM_SIZE_BYTES);

    /* Enable paging with the kernel identity-mapped */
    vmm_init();

    /* Run shell */
    shell_run();

    /* Should never reach here */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
