/* Linker script for CLOS kernel */
/* Kernel is loaded at 1MB (0x100000) by the bootloader */

ENTRY(_start)

SECTIONS {
    . = 0x100000;
    kernel_start = .;

    .text ALIGN(4K) : {
        *(.text)
    }

    .rodata ALIGN(4K) : {
        *(.rodata)
    }

    .data ALIGN(4K) : {
        *(.data)
    }

    .bss ALIGN(4K) : {
        *(COMMON)
        *(.bss)
    }

    kernel_end  = .;
}
