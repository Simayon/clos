#ifndef INCLUDE_IDT_H
#define INCLUDE_IDT_H

/**
 * @file idt.h
 * @brief Interrupt Descriptor Table setup and PIC remapping
 */

/** @brief Build the IDT, remap the PIC, and load it (interrupts enabled after) */
void idt_init(void);

/**
 * @brief Install a handler in the IDT
 * @param num Interrupt/vector number (0-255)
 * @param handler Address of the handler entry point
 */
void idt_set_gate(unsigned char num, unsigned int handler);

#endif /* INCLUDE_IDT_H */
