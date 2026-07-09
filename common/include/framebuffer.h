#ifndef INCLUDE_FRAMEBUFFER_H
#define INCLUDE_FRAMEBUFFER_H

/**
 * @file framebuffer.h
 * @brief VGA text-mode framebuffer driver (80x25, memory-mapped at 0xB8000)
 */

/* VGA color constants */
#define FB_BLACK        0
#define FB_BLUE         1
#define FB_GREEN        2
#define FB_CYAN         3
#define FB_RED          4
#define FB_MAGENTA      5
#define FB_BROWN        6
#define FB_LIGHT_GREY   7
#define FB_DARK_GREY    8
#define FB_LIGHT_BLUE   9
#define FB_LIGHT_GREEN  10
#define FB_LIGHT_CYAN   11
#define FB_LIGHT_RED    12
#define FB_LIGHT_MAGENTA 13
#define FB_LIGHT_BROWN  14
#define FB_WHITE        15

/** @brief Clear the screen and reset the cursor to the top-left */
void fb_init(void);

/** @brief Clear the screen (white on black) and reset the cursor */
void fb_clear(void);

/**
 * @brief Write a single character cell directly by byte offset
 * @param i Byte offset in framebuffer memory (character position * 2)
 * @param c Character to write
 * @param fg Foreground color (0-15)
 * @param bg Background color (0-15)
 */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg);

/**
 * @brief Write a string at the current cursor position, advancing it
 * @param str Null-terminated string; handles \\n, \\r, \\b
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_string(const char *str, unsigned char fg, unsigned char bg);

/**
 * @brief Move the hardware text-mode cursor
 * @param pos Cursor position (0-based linear index)
 */
void fb_move_cursor(unsigned short pos);

/**
 * @brief Set cursor position by row and column
 * @param row Row number (0-24)
 * @param col Column number (0-79)
 */
void fb_set_cursor(unsigned int row, unsigned int col);

/**
 * @brief Write a string horizontally centered on a row
 * @param row Row number (0-24)
 * @param str String to write
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_centered(unsigned int row, const char *str, unsigned char fg, unsigned char bg);

#endif /* INCLUDE_FRAMEBUFFER_H */
