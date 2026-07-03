#include "idt.h"
#include "io.h"
#include "string.h"

/* IDT entry structure */
struct idt_entry {
    unsigned short base_low;    /* Lower 16 bits of handler address */
    unsigned short selector;    /* Kernel segment selector */
    unsigned char zero;         /* Always 0 */
    unsigned char flags;        /* Flags */
    unsigned short base_high;   /* Upper 16 bits of handler address */
} __attribute__((packed));

/* IDT pointer structure */
struct idt_ptr {
    unsigned short limit;       /* Size of IDT - 1 */
    unsigned int base;          /* Address of IDT */
} __attribute__((packed));

/* IDT with 256 entries */
struct idt_entry idt[256];
struct idt_ptr idtp;

/* External assembly function to load IDT */
extern void idt_load(unsigned int);

/**
 * @brief Set an IDT gate
 */
void idt_set_gate(unsigned char num, unsigned int handler) {
    idt[num].base_low = handler & 0xFFFF;
    idt[num].base_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = 0x08;    /* Kernel code segment */
    idt[num].zero = 0;
    idt[num].flags = 0x8E;       /* Present, ring 0, 32-bit interrupt gate */
}

/**
 * @brief Remap the PIC (Programmable Interrupt Controller)
 */
static void pic_remap(void) {
    /* Save masks */
    unsigned char mask1 = inb(0x21);
    unsigned char mask2 = inb(0xA1);

    /* Start initialization */
    outb(0x20, 0x11);    /* ICW1: Init + ICW4 needed */
    outb(0xA0, 0x11);

    /* ICW2: Vector offsets */
    outb(0x21, 0x20);    /* Master PIC: IRQ 0-7 -> INT 32-39 */
    outb(0xA1, 0x28);    /* Slave PIC: IRQ 8-15 -> INT 40-47 */

    /* ICW3: Tell master about slave */
    outb(0x21, 0x04);    /* Slave on IRQ2 */
    outb(0xA1, 0x02);    /* Slave cascade identity */

    /* ICW4: 8086 mode */
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    /* Restore masks */
    outb(0x21, mask1);
    outb(0xA1, mask2);
}

/**
 * @brief Initialize IDT
 */
void idt_init(void) {
    /* Set up IDT pointer */
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (unsigned int)&idt;

    /* Clear IDT */
    memset(&idt, 0, sizeof(struct idt_entry) * 256);

    /* Remap PIC */
    pic_remap();

    /* Mask all interrupts initially except cascade (IRQ2) */
    outb(0x21, 0xFB);  /* Master PIC: all masked except IRQ2 (cascade) */
    outb(0xA1, 0xFF);  /* Slave PIC: all masked */

    /* Load IDT */
    idt_load((unsigned int)&idtp);

    /* Enable interrupts */
    __asm__ __volatile__("sti");
}
