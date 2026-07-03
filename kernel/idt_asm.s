; IDT assembly functions

global idt_load
global irq1             ; Keyboard interrupt handler

extern keyboard_handler ; C function to handle keyboard interrupt

; Load the IDT
; Parameter: address of IDT pointer on stack
idt_load:
    mov eax, [esp + 4]  ; Get IDT pointer address
    lidt [eax]          ; Load IDT
    ret

; Keyboard interrupt handler (IRQ1 -> INT 33)
irq1:
    pusha               ; Save all registers

    call keyboard_handler  ; Call C handler

    ; Send EOI to PIC
    mov al, 0x20
    out 0x20, al

    popa                ; Restore all registers
    iret                ; Return from interrupt
