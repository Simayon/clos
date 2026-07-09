/**
 * @file keyboard.c
 * @brief PS/2 keyboard driver (IRQ1-driven, scancode set 1, circular buffer)
 */

#include "keyboard.h"
#include "io.h"
#include "idt.h"

#define KEYBOARD_DATA_PORT 0x60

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

static int shift_pressed = 0;

static char shift_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;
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
 * @brief IRQ1 handler, called from the assembly stub in idt_asm.s
 *
 * Reads one scancode, tracks shift state, and pushes the translated
 * ASCII character onto the ring buffer for keyboard_getchar().
 */
void keyboard_handler(void) {
    unsigned char scancode;

    scancode = inb(KEYBOARD_DATA_PORT);

    if (scancode == 0x00 || scancode == 0xFF) {
        return;
    }

    /* bit 7 set means key release, not press */
    if (scancode & 0x80) {
        scancode &= 0x7F;
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 0;  /* left or right shift released */
        }
        return;
    }

    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;  /* left or right shift pressed */
        return;
    }

    if (scancode < sizeof(scancode_to_ascii)) {
        char ascii = scancode_to_ascii[scancode];
        if (ascii != 0) {
            if (shift_pressed) {
                ascii = shift_char(ascii);
            }

            int next = (buffer_end + 1) % BUFFER_SIZE;
            if (next != buffer_start) {  /* drop the key if the ring buffer is full */
                keyboard_buffer[buffer_end] = ascii;
                buffer_end = next;
            }
        }
    }
}

void keyboard_init(void) {
    extern void irq1(void);  /* defined in idt_asm.s */

    buffer_start = 0;
    buffer_end = 0;
    shift_pressed = 0;

    /* drain any scancode the controller queued before we had a handler installed */
    while (inb(0x64) & 0x01) {
        inb(0x60);
    }

    idt_set_gate(33, (unsigned int)irq1);  /* IRQ1 remapped to INT 33, see pic_remap() */

    unsigned char mask = inb(0x21);
    mask &= ~0x02;  /* clear bit 1 to unmask IRQ1 */
    outb(0x21, mask);
}

int keyboard_available(void) {
    return buffer_start != buffer_end;
}

char keyboard_getchar(void) {
    if (!keyboard_available()) {
        return 0;
    }

    char c = keyboard_buffer[buffer_start];
    buffer_start = (buffer_start + 1) % BUFFER_SIZE;
    return c;
}
