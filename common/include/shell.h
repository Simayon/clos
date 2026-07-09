#ifndef INCLUDE_SHELL_H
#define INCLUDE_SHELL_H

/**
 * @file shell.h
 * @brief Interactive command-line shell (runs on the VGA framebuffer/keyboard)
 */

/** @brief Clear the screen, print the banner, and loop reading/running commands. Never returns. */
void shell_run(void);

#endif /* INCLUDE_SHELL_H */
