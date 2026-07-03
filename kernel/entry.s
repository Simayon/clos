; Kernel entry point
; This is the first code that runs when the bootloader jumps to the kernel

[BITS 32]

global _start           ; Make entry point visible to linker
extern kmain            ; Main kernel function defined in kmain.c

section .text
_start:
    ; Write 'K' to show kernel entry (0xB8002 = second character on screen)
    mov byte [0xB8002], 'K'
    mov byte [0xB8003], 0x0A  ; Light green

    ; Set up stack
    mov esp, kernel_stack_top

    ; Call kernel main function
    call kmain

    ; If kmain returns (it shouldn't), halt
    cli
.hang:
    hlt
    jmp .hang

section .bss
align 16
kernel_stack_bottom:
    resb 16384          ; 16 KB stack
kernel_stack_top:
