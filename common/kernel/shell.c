#include "shell.h"
#include "framebuffer.h"
#include "keyboard.h"
#include "string.h"
#include "arch.h"
#include "mm.h"
#include "io.h"

#define LINE_BUFFER_SIZE 256

/**
 * @brief Read a line of input from keyboard
 */
static void read_line(char *buffer, int max_len) {
    int pos = 0;
    buffer[0] = '\0';  /* Start with empty buffer */

    while (1) {
        /* Process any available keys first */
        if (keyboard_available()) {
            char c = keyboard_getchar();

            if (c == '\n') {
                /* Enter pressed */
                buffer[pos] = '\0';
                fb_write_string("\n", FB_WHITE, FB_BLACK);
                return;
            } else if (c == '\b') {
                /* Backspace */
                if (pos > 0) {
                    pos--;
                    buffer[pos] = '\0';
                    fb_write_string("\b \b", FB_WHITE, FB_BLACK);
                }
            } else if (c >= 32 && c <= 126) {
                /* Printable character */
                if (pos < max_len - 1) {
                    buffer[pos++] = c;
                    buffer[pos] = '\0';
                    char str[2] = {c, '\0'};
                    fb_write_string(str, FB_WHITE, FB_BLACK);
                }
            }
        } else {
            /* No key available, wait until next interrupt */
            CPU_WAIT();
        }
    }
}

/**
 * @brief Clear the screen command
 */
static void cmd_clear(void) {
    fb_clear();
}

/**
 * @brief Help command
 */
static void cmd_help(void) {
    fb_write_string("CLOS Shell Commands:\n", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("  help    - Show this help\n", FB_WHITE, FB_BLACK);
    fb_write_string("  clear   - Clear the screen\n", FB_WHITE, FB_BLACK);
    fb_write_string("  echo    - Echo text\n", FB_WHITE, FB_BLACK);
    fb_write_string("  about   - About CLOS\n", FB_WHITE, FB_BLACK);
    fb_write_string("  meminfo - Show Memory Information\n", FB_WHITE, FB_BLACK);
    fb_write_string("  reboot  - Reboot the system\n", FB_WHITE, FB_BLACK);
    fb_write_string("  restart - Restart the system\n", FB_WHITE, FB_BLACK);
}

/**
 * @brief About command
 */
static void cmd_about(void) {
    fb_write_string("CLOS Operating System\n", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("Version 0.1\n", FB_WHITE, FB_BLACK);
    fb_write_string("Custom bootloader, kernel, and shell\n", FB_WHITE, FB_BLACK);
    fb_write_string("Built from scratch in C and assembly\n", FB_WHITE, FB_BLACK);
}

/**
   * @brief Memory information command
   */
static void cmd_meminfo(void) {
    char buffer[32];

    fb_write_string("Memory Information:\n", FB_LIGHT_CYAN, FB_BLACK);

    // Total memory
    uint32_t total = pmm_get_total_frames();
    itoa(total, buffer, 10);
    fb_write_string("  Total frames:  ", FB_WHITE, FB_BLACK);
    fb_write_string(buffer, FB_LIGHT_GREEN, FB_BLACK);
    itoa(total * 4, buffer, 10);
    fb_write_string(" (", FB_DARK_GREY, FB_BLACK);
    fb_write_string(buffer, FB_DARK_GREY, FB_BLACK);
    fb_write_string(" KB)\n", FB_DARK_GREY, FB_BLACK);

    // Used memory
    uint32_t used = pmm_get_used_frames();
    itoa(used, buffer, 10);
    fb_write_string("  Used frames:   ", FB_WHITE, FB_BLACK);
    fb_write_string(buffer, FB_LIGHT_RED, FB_BLACK);
    itoa(used * 4, buffer, 10);
    fb_write_string(" (", FB_DARK_GREY, FB_BLACK);
    fb_write_string(buffer, FB_DARK_GREY, FB_BLACK);
    fb_write_string(" KB)\n", FB_DARK_GREY, FB_BLACK);

    // Free memory
    uint32_t free = pmm_get_free_frames();
    itoa(free, buffer, 10);
    fb_write_string("  Free frames:   ", FB_WHITE, FB_BLACK);
    fb_write_string(buffer, FB_LIGHT_GREEN, FB_BLACK);
    itoa(free * 4, buffer, 10);
    fb_write_string(" (", FB_DARK_GREY, FB_BLACK);
    fb_write_string(buffer, FB_DARK_GREY, FB_BLACK);
    fb_write_string(" KB)\n", FB_DARK_GREY, FB_BLACK);
}

/**
 * @brief Echo command
 */
static void cmd_echo(const char *args) {
    if (args && *args) {
        fb_write_string(args, FB_WHITE, FB_BLACK);
        fb_write_string("\n", FB_WHITE, FB_BLACK);
    } else {
        fb_write_string("\n", FB_WHITE, FB_BLACK);
    }
}

/**
 * @brief Reboot command - restart the system
 */
static void cmd_reboot(void) {
    fb_write_string("Rebooting system...\n", FB_LIGHT_CYAN, FB_BLACK);

    /* Use keyboard controller to trigger CPU reset */
    /* This sends the reset pulse through the 8042 keyboard controller */
    outb(0x64, 0xFE);

    /* If reboot fails, halt */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}

/**
 * @brief Parse and execute command
 */
static void execute_command(const char *line) {
    /* Skip leading spaces */
    while (*line == ' ') line++;

    /* Empty line */
    if (*line == '\0') return;

    /* Find command end */
    const char *cmd_end = line;
    while (*cmd_end && *cmd_end != ' ') cmd_end++;

    /* Extract command */
    int cmd_len = cmd_end - line;
    char cmd[32];
    if (cmd_len >= 32) cmd_len = 31;
    memcpy(cmd, line, cmd_len);
    cmd[cmd_len] = '\0';

    /* Find arguments */
    const char *args = cmd_end;
    while (*args == ' ') args++;

    /* Execute command */
    if (strcmp(cmd, "help") == 0) {
        cmd_help();
    } else if (strcmp(cmd, "clear") == 0) {
        cmd_clear();
    } else if (strcmp(cmd, "echo") == 0) {
        cmd_echo(args);
    } else if (strcmp(cmd, "about") == 0) {
        cmd_about();
    } else if (strcmp(cmd, "meminfo") == 0) {
        cmd_meminfo();
    } else if (strcmp(cmd, "reboot") == 0 || strcmp(cmd, "restart") == 0) {
        cmd_reboot();
    } else {
        fb_write_string("Unknown command: ", FB_LIGHT_RED, FB_BLACK);
        fb_write_string(cmd, FB_WHITE, FB_BLACK);
        fb_write_string("\nType 'help' for available commands\n", FB_LIGHT_RED, FB_BLACK);
    }
}

/**
 * @brief Main shell loop
 */
void shell_run(void) {
    char line_buffer[LINE_BUFFER_SIZE];

    /* Clear screen and show welcome */
    fb_clear();
    fb_write_string("CLOS Shell v0.1\n", FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("Type 'help' for available commands\n\n", FB_DARK_GREY, FB_BLACK);

    /* Show first prompt */
    fb_write_string("> ", FB_LIGHT_GREEN, FB_BLACK);

    /* Main loop */
    while (1) {
        /* Read input */
        read_line(line_buffer, LINE_BUFFER_SIZE);

        /* Execute command */
        execute_command(line_buffer);

        /* Show next prompt */
        fb_write_string("> ", FB_LIGHT_GREEN, FB_BLACK);
    }
}
