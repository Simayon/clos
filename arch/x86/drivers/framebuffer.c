/**
 * @file framebuffer.c
 * @brief VGA text-mode framebuffer driver (80x25, memory-mapped at 0xB8000)
 */

#include "io.h"
#include "framebuffer.h"

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_WIDTH 80
#define FB_HEIGHT 25

/* VGA text mode memory: 2 bytes per cell (char, then bg<<4 | fg attribute) */
static char *fb = (char *)0xB8000;
static unsigned int cursor_pos = 0;
static int initialized = 0;

void fb_init(void) {
    if (initialized) return;  /* keyboard/idt init may run this more than once */

    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT * 2; i += 2) {
        fb[i] = ' ';
        fb[i + 1] = 0x07;  /* light grey on black: default VGA attribute */
    }
    cursor_pos = 0;
    fb_move_cursor(0);
    initialized = 1;
}

void fb_clear(void) {
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT * 2; i += 2) {
        fb[i] = ' ';
        fb[i + 1] = ((FB_BLACK & 0x0F) << 4) | (FB_WHITE & 0x0F);
    }
    cursor_pos = 0;
    fb_move_cursor(0);
}

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg) {
    fb[i] = c;
    fb[i + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_write_string(const char *str, unsigned char fg, unsigned char bg) {
    unsigned int i = 0;
    while (str[i] != '\0') {
        if (str[i] == '\n') {
            cursor_pos = (cursor_pos / FB_WIDTH + 1) * FB_WIDTH;
        } else if (str[i] == '\r') {
            cursor_pos = (cursor_pos / FB_WIDTH) * FB_WIDTH;
        } else if (str[i] == '\b') {
            if (cursor_pos > 0) {
                cursor_pos--;
                fb_write_cell(cursor_pos * 2, ' ', fg, bg);
            }
        } else {
            fb_write_cell(cursor_pos * 2, str[i], fg, bg);
            cursor_pos++;
        }

        if (cursor_pos >= FB_WIDTH * FB_HEIGHT) {
            cursor_pos = 0;
        }
        i++;
    }
    fb_move_cursor(cursor_pos);
}

/* VGA cursor position is set via two I/O port writes: high byte then low byte */
void fb_move_cursor(unsigned short pos) {
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

void fb_set_cursor(unsigned int row, unsigned int col) {
    cursor_pos = row * FB_WIDTH + col;
    fb_move_cursor(cursor_pos);
}

void fb_write_centered(unsigned int row, const char *str, unsigned char fg, unsigned char bg) {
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
