#ifndef INCLUDE_IDT_H
#define INCLUDE_IDT_H

/**
 * @brief Initialize the Interrupt Descriptor Table
 */
void idt_init(void);

/**
 * @brief Install an interrupt handler
 * @param num Interrupt number (0-255)
 * @param handler Address of the handler function
 */
void idt_set_gate(unsigned char num, unsigned int handler);

#endif /* INCLUDE_IDT_H */
