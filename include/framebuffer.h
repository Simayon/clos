#ifndef INCLUDE_FRAMEBUFFER_H
#define INCLUDE_FRAMEBUFFER_H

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

/**
 * @brief Initialize the framebuffer driver
 */
void fb_init(void);

/**
 * @brief Clear the entire screen
 */
void fb_clear(void);

/**
 * @brief Write a character with color attributes to the framebuffer
 * @param i Byte offset in framebuffer (character position * 2)
 * @param c Character to write
 * @param fg Foreground color (0-15)
 * @param bg Background color (0-15)
 */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg);

/**
 * @brief Write a string to the framebuffer at current position
 * @param str Null-terminated string to write
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_string(const char *str, unsigned char fg, unsigned char bg);

/**
 * @brief Move the hardware cursor to a specific position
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
 * @brief Write a centered string on a specific row
 * @param row Row number (0-24)
 * @param str String to write
 * @param fg Foreground color
 * @param bg Background color
 */
void fb_write_centered(unsigned int row, const char *str, unsigned char fg, unsigned char bg);

/**
 * @brief Calculate string length
 * @param str String to measure
 * @return Length of string
 */
unsigned int fb_strlen(const char *str);

#endif /* INCLUDE_FRAMEBUFFER_H */
