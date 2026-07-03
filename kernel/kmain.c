#include "framebuffer.h"

/**
 * @brief Kernel main entry point
 *
 * Called by the bootloader after setting up protected mode.
 * This is where kernel initialization begins.
 */
void kmain(void) {
    /* Initialize framebuffer */
    fb_init();

    /* Minimal centered boot screen */
    fb_write_centered(10, "CLOS", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_centered(11, "----", FB_DARK_GREY, FB_BLACK);
    fb_write_centered(13, "kernel loaded", FB_WHITE, FB_BLACK);

    /* Hide cursor */
    fb_move_cursor(2000);

    /* Halt - kernel has nothing else to do yet */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
