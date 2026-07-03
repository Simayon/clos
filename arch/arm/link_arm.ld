/* Linker script for ARM AArch64 kernel (Raspberry Pi 4B) */
/* Kernel is loaded at 0x80000 by the GPU bootloader */

ENTRY(_start)

SECTIONS {
    /* Kernel starts at 0x80000 */
    . = 0x80000;

    /* Boot section must come first */
    .text.boot : {
        *(.text.boot)
    }

    /* Code section */
    .text : {
        *(.text)
    }

    /* Read-only data */
    .rodata : {
        *(.rodata)
    }

    /* Initialized data */
    .data : {
        *(.data)
    }

    /* Uninitialized data */
    .bss ALIGN(16) : {
        __bss_start = .;
        *(COMMON)
        *(.bss)
        __bss_end = .;
    }

    /* Stack section (16KB) */
    .stack ALIGN(16) : {
        . = . + 0x4000;
        __stack_top = .;
    }
}
