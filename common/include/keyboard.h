#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

/**
 * @brief Initialize the keyboard driver
 */
void keyboard_init(void);

/**
 * @brief Check if a key is available
 * @return 1 if key available, 0 otherwise
 */
int keyboard_available(void);

/**
 * @brief Get the next character from the keyboard buffer
 * @return Character code, or 0 if no key available
 */
char keyboard_getchar(void);

#endif /* INCLUDE_KEYBOARD_H */
