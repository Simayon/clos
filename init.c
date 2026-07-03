#include "io.h"

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

/** @brief VGA text mode framebuffer pointer */
char *fb = (char *)0x000B8000;

/**
 * @brief Move the hardware cursor to a specific position
 * @param pos Cursor position (0-based linear index)
 */
void fb_move_cursor(unsigned short pos) {
  outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
  outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
  outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
  outb(FB_DATA_PORT, pos & 0x00FF);
}

/**
 * @brief Write a character with color attributes to the framebuffer
 * @param i Byte offset in framebuffer (character position * 2)
 * @param c Character to write
 * @param fg Foreground color (0-15)
 * @param bg Background color (0-15)
 */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg) {
  fb[i] = c;
  fb[i + 1] = ((fg & 0x0F) << 4) | (bg & 0x0F);
}

/**
 * @brief Kernel initialization entry point
 * @param arg1 First argument from bootloader
 * @param arg2 Second argument from bootloader
 * @param arg3 Third argument from bootloader
 * @return Sum of arguments
 */
int sum_of_three(int arg1, int arg2, int arg3) {
  fb_write_cell(0, 'A', 2, 8);
  return arg1 + arg2 + arg3;
}
