#include "keyboard.h"
#include "io.h"
#include "idt.h"

/* Keyboard data port */
#define KEYBOARD_DATA_PORT 0x60

/* Keyboard buffer */
#define BUFFER_SIZE 128
static char keyboard_buffer[BUFFER_SIZE];
static int buffer_start = 0;
static int buffer_end = 0;

/* US QWERTY scancode to ASCII table (scan code set 1) */
static const char scancode_to_ascii[] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,    /* Control */
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0,    /* Left shift */
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
    0,    /* Right shift */
    '*',
    0,    /* Alt */
    ' ',  /* Space */
    0,    /* Caps lock */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  /* F1-F10 */
    0,    /* Num lock */
    0,    /* Scroll lock */
    0,    /* Home */
    0,    /* Up arrow */
    0,    /* Page up */
    '-',
    0,    /* Left arrow */
    0,
    0,    /* Right arrow */
    '+',
    0,    /* End */
    0,    /* Down arrow */
    0,    /* Page down */
    0,    /* Insert */
    0     /* Delete */
};

/* Shift key state */
static int shift_pressed = 0;

/* Shifted characters */
static char shift_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;  /* Convert to uppercase */
    }

    switch (c) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '-': return '_';
        case '=': return '+';
        case '[': return '{';
        case ']': return '}';
        case ';': return ':';
        case '\'': return '"';
        case '`': return '~';
        case '\\': return '|';
        case ',': return '<';
        case '.': return '>';
        case '/': return '?';
    }
    return c;
}

/**
 * @brief Keyboard interrupt handler (called from assembly)
 */
void keyboard_handler(void) {
    unsigned char scancode;

    /* Read scancode from keyboard data port */
    scancode = inb(KEYBOARD_DATA_PORT);

    /* Ignore invalid scancodes */
    if (scancode == 0x00 || scancode == 0xFF) {
        return;
    }

    /* Check for key release (bit 7 set) */
    if (scancode & 0x80) {
        /* Key released */
        scancode &= 0x7F;
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 0;  /* Left or right shift released */
        }
        return;
    }

    /* Key pressed */
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;  /* Left or right shift pressed */
        return;
    }

    /* Convert scancode to ASCII */
    if (scancode < sizeof(scancode_to_ascii)) {
        char ascii = scancode_to_ascii[scancode];
        if (ascii != 0) {
            /* Apply shift if needed */
            if (shift_pressed) {
                ascii = shift_char(ascii);
            }

            /* Add to buffer */
            int next = (buffer_end + 1) % BUFFER_SIZE;
            if (next != buffer_start) {  /* Buffer not full */
                keyboard_buffer[buffer_end] = ascii;
                buffer_end = next;
            }
        }
    }
}

/**
 * @brief Initialize keyboard driver
 */
void keyboard_init(void) {
    extern void irq1(void);  /* Defined in idt_asm.s */

    /* Clear keyboard buffer */
    buffer_start = 0;
    buffer_end = 0;
    shift_pressed = 0;

    /* Flush keyboard controller buffer */
    while (inb(0x64) & 0x01) {
        inb(0x60);  /* Read and discard */
    }

    /* Install keyboard interrupt handler (IRQ1 = INT 33) */
    idt_set_gate(33, (unsigned int)irq1);

    /* Enable keyboard interrupt (unmask IRQ1) */
    unsigned char mask = inb(0x21);
    mask &= ~0x02;  /* Clear bit 1 (IRQ1) */
    outb(0x21, mask);
}

/**
 * @brief Check if key is available
 */
int keyboard_available(void) {
    return buffer_start != buffer_end;
}

/**
 * @brief Get character from keyboard buffer
 */
char keyboard_getchar(void) {
    if (!keyboard_available()) {
        return 0;
    }

    char c = keyboard_buffer[buffer_start];
    buffer_start = (buffer_start + 1) % BUFFER_SIZE;
    return c;
}
