#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

/**
 * @file keyboard.h
 * @brief PS/2 keyboard driver (IRQ1-driven, scancode set 1, circular buffer)
 */

/** @brief Install the IRQ1 handler and unmask the keyboard interrupt */
void keyboard_init(void);

/**
 * @brief Check whether a translated key is waiting in the buffer
 * @return 1 if a key is available, 0 otherwise
 */
int keyboard_available(void);

/**
 * @brief Pop the next character from the keyboard buffer
 * @return ASCII character, or 0 if none available
 */
char keyboard_getchar(void);

#endif /* INCLUDE_KEYBOARD_H */
