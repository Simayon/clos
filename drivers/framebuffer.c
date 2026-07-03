#include "io.h"
#include "framebuffer.h"

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_WIDTH 80
#define FB_HEIGHT 25

/** @brief VGA text mode framebuffer pointer */
static char *fb = (char *)0xB8000;
static unsigned int cursor_pos = 0;
static int initialized = 0;

/**
 * @brief Initialize the framebuffer driver
 */
void fb_init(void) {
    if (initialized) return;  /* Prevent re-initialization */

    /* Clear entire screen with black background */
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT * 2; i += 2) {
        fb[i] = ' ';
        fb[i + 1] = 0x07;  /* Light grey on black (standard VGA) */
    }
    cursor_pos = 0;
    fb_move_cursor(0);
    initialized = 1;
}

/**
 * @brief Clear the entire screen
 */
void fb_clear(void) {
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT * 2; i += 2) {
        fb[i] = ' ';
        fb[i + 1] = ((FB_BLACK & 0x0F) << 4) | (FB_WHITE & 0x0F);  /* Black bg, white fg */
    }
    cursor_pos = 0;
    fb_move_cursor(0);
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
    fb[i + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

/**
 * @brief Write a string to the framebuffer at current position
 * @param str Null-terminated string to write
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_string(const char *str, unsigned char fg, unsigned char bg) {
    unsigned int i = 0;
    while (str[i] != '\0') {
        if (str[i] == '\n') {
            /* Move to next line */
            cursor_pos = (cursor_pos / FB_WIDTH + 1) * FB_WIDTH;
        } else if (str[i] == '\r') {
            /* Carriage return */
            cursor_pos = (cursor_pos / FB_WIDTH) * FB_WIDTH;
        } else if (str[i] == '\b') {
            /* Backspace */
            if (cursor_pos > 0) {
                cursor_pos--;
                fb_write_cell(cursor_pos * 2, ' ', fg, bg);
            }
        } else {
            fb_write_cell(cursor_pos * 2, str[i], fg, bg);
            cursor_pos++;
        }

        /* Wrap to next line if needed */
        if (cursor_pos >= FB_WIDTH * FB_HEIGHT) {
            cursor_pos = 0;
        }
        i++;
    }
    fb_move_cursor(cursor_pos);
}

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
 * @brief Set cursor position by row and column
 * @param row Row number (0-24)
 * @param col Column number (0-79)
 */
void fb_set_cursor(unsigned int row, unsigned int col) {
    cursor_pos = row * FB_WIDTH + col;
    fb_move_cursor(cursor_pos);
}

/**
 * @brief Write a centered string on a specific row
 * @param row Row number (0-24)
 * @param str String to write
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_centered(unsigned int row, const char *str, unsigned char fg, unsigned char bg) {
    /* Calculate string length inline */
    unsigned int len = 0;
    while (str[len] != '\0') len++;
    unsigned int col = (FB_WIDTH - len) / 2;
    unsigned int pos = row * FB_WIDTH + col;
    unsigned int i = 0;

    while (str[i] != '\0') {
        fb_write_cell(pos * 2, str[i], fg, bg);
        pos++;
        i++;
    }
}
