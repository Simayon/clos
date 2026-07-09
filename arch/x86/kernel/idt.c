/**
 * @file idt.c
 * @brief Interrupt Descriptor Table setup and PIC remapping
 */

#include "idt.h"
#include "io.h"
#include "string.h"

struct idt_entry {
    unsigned short base_low;    /* lower 16 bits of handler address */
    unsigned short selector;    /* kernel segment selector */
    unsigned char zero;         /* always 0 */
    unsigned char flags;
    unsigned short base_high;   /* upper 16 bits of handler address */
} __attribute__((packed));

struct idt_ptr {
    unsigned short limit;
    unsigned int base;
} __attribute__((packed));

struct idt_entry idt[256];
struct idt_ptr idtp;

extern void idt_load(unsigned int);  /* defined in idt_asm.s */

void idt_set_gate(unsigned char num, unsigned int handler) {
    idt[num].base_low = handler & 0xFFFF;
    idt[num].base_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = 0x08;    /* kernel code segment */
    idt[num].zero = 0;
    idt[num].flags = 0x8E;       /* present, ring 0, 32-bit interrupt gate */
}

/** @brief Remap the PIC so IRQ 0-15 land on INT 32-47, clear of CPU exceptions */
static void pic_remap(void) {
    unsigned char mask1 = inb(0x21);
    unsigned char mask2 = inb(0xA1);

    outb(0x20, 0x11);    /* ICW1: init, expect ICW4 */
    outb(0xA0, 0x11);

    outb(0x21, 0x20);    /* ICW2: master PIC, IRQ 0-7 -> INT 32-39 */
    outb(0xA1, 0x28);    /* ICW2: slave PIC, IRQ 8-15 -> INT 40-47 */

    outb(0x21, 0x04);    /* ICW3: slave attached on IRQ2 */
    outb(0xA1, 0x02);    /* ICW3: slave's cascade identity */

    outb(0x21, 0x01);    /* ICW4: 8086 mode */
    outb(0xA1, 0x01);

    outb(0x21, mask1);
    outb(0xA1, mask2);
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (unsigned int)&idt;

    memset(&idt, 0, sizeof(struct idt_entry) * 256);

    pic_remap();

    outb(0x21, 0xFB);  /* mask all master IRQs except IRQ2 (cascade) */
    outb(0xA1, 0xFF);  /* mask all slave IRQs */

    idt_load((unsigned int)&idtp);

    __asm__ __volatile__("sti");  /* enable interrupts */
}
