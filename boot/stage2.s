; Stage 2 Bootloader
; Enables A20, sets up GDT, switches to protected mode, loads kernel

[BITS 16]
[ORG 0x7E00]

stage2_start:
    ; Save boot drive (passed from stage 1 in DL)
    mov [boot_drive], dl

    mov si, msg_stage2
    call print_string

    ; Enable A20 line (method: keyboard controller)
    call enable_a20

    ; Load kernel from disk to 0x100000 (1MB)
    call load_kernel

    ; Print message before protected mode
    mov si, msg_pmode
    call print_string

    ; Load GDT
    cli                     ; Disable interrupts
    lgdt [gdt_descriptor]

    ; Switch to protected mode
    mov eax, cr0
    or eax, 1               ; Set PE (Protection Enable) bit
    mov cr0, eax

    ; Far jump to flush pipeline and load CS with 32-bit segment
    jmp CODE_SEG:protected_mode

enable_a20:
    mov si, msg_a20
    call print_string

    ; Disable keyboard
    call a20_wait_1
    mov al, 0xAD
    out 0x64, al

    ; Read from input
    call a20_wait_1
    mov al, 0xD0
    out 0x64, al

    call a20_wait_2
    in al, 0x60
    push ax

    ; Write to output
    call a20_wait_1
    mov al, 0xD1
    out 0x64, al

    call a20_wait_1
    pop ax
    or al, 2                ; Enable A20 bit
    out 0x60, al

    ; Enable keyboard
    call a20_wait_1
    mov al, 0xAE
    out 0x64, al

    call a20_wait_1
    ret

a20_wait_1:
    in al, 0x64
    test al, 2
    jnz a20_wait_1
    ret

a20_wait_2:
    in al, 0x64
    test al, 1
    jz a20_wait_2
    ret

load_kernel:
    mov si, msg_kernel
    call print_string

    ; Reset ES to 0
    xor ax, ax
    mov es, ax

    ; Reset disk system first
    mov ah, 0x00
    mov dl, [boot_drive]
    int 0x13
    jc kernel_error

    ; Load kernel to 0x10000 (64KB)
    mov ah, 0x02            ; BIOS read
    mov al, 32              ; Read 32 sectors (16KB) for now
    mov ch, 0               ; Cylinder 0
    mov cl, 18              ; Sector 18 (BIOS numbering: sector 1 = boot sector)
    mov dh, 0               ; Head 0
    mov dl, [boot_drive]    ; Use saved boot drive
    mov bx, 0x1000          ; Segment
    mov es, bx
    xor bx, bx              ; Offset 0 (ES:BX = 0x1000:0x0000 = 0x10000)
    int 0x13

    jc kernel_error

    ; Success message
    mov si, msg_kernel_ok
    call print_string
    ret

kernel_error:
    mov si, msg_error
    call print_string
    jmp $

; Print string in 16-bit mode (SI = string address)
print_string:
    pusha
.loop:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp .loop
.done:
    popa
    ret

; Data
boot_drive: db 0

; Messages
msg_stage2:    db 'Stage 2 loaded', 0x0D, 0x0A, 0
msg_a20:       db 'Enabling A20...', 0x0D, 0x0A, 0
msg_kernel:    db 'Loading kernel...', 0x0D, 0x0A, 0
msg_kernel_ok: db 'Kernel loaded OK', 0x0D, 0x0A, 0
msg_error:     db 'Kernel load error!', 0x0D, 0x0A, 0
msg_pmode:     db 'Entering protected mode...', 0x0D, 0x0A, 0

; GDT (Global Descriptor Table)
gdt_start:
    ; Null descriptor
    dd 0x0
    dd 0x0

    ; Code segment descriptor
    dw 0xFFFF       ; Limit (bits 0-15)
    dw 0x0          ; Base (bits 0-15)
    db 0x0          ; Base (bits 16-23)
    db 10011010b    ; Access: present, ring 0, code, executable, readable
    db 11001111b    ; Flags: granularity, 32-bit, limit (bits 16-19)
    db 0x0          ; Base (bits 24-31)

    ; Data segment descriptor
    dw 0xFFFF       ; Limit (bits 0-15)
    dw 0x0          ; Base (bits 0-15)
    db 0x0          ; Base (bits 16-23)
    db 10010010b    ; Access: present, ring 0, data, writable
    db 11001111b    ; Flags: granularity, 32-bit, limit (bits 16-19)
    db 0x0          ; Base (bits 24-31)

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Size
    dd gdt_start                 ; Address

; Constants
CODE_SEG equ 0x08       ; Code segment offset in GDT
DATA_SEG equ 0x10       ; Data segment offset in GDT

;=============================================================================
; 32-bit Protected Mode Code
;=============================================================================
[BITS 32]

protected_mode:
    ; Set up segment registers
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Set up stack
    mov ebp, 0x90000
    mov esp, ebp

    ; Visual marker: Write '3' to screen to show we're in 32-bit mode
    mov byte [0xB8000], '3'
    mov byte [0xB8001], 0x0F

    ; Copy kernel from 0x10000 to 0x100000
    call copy_kernel

    ; Visual marker: Write '2' before jumping to kernel
    mov byte [0xB8002], '2'
    mov byte [0xB8003], 0x0F

    ; Jump to kernel entry point
    jmp 0x100000

copy_kernel:
    ; Simple memory copy: source 0x10000, dest 0x100000, size 16KB
    mov esi, 0x10000
    mov edi, 0x100000
    mov ecx, 4096           ; 16KB / 4 bytes
    rep movsd
    ret

; Print string in 32-bit mode (ESI = string address, EDI = VGA address)
print_string_32:
    pusha
.loop:
    lodsb
    or al, al
    jz .done
    mov byte [edi], al
    mov byte [edi+1], 0x0F  ; White on black
    add edi, 2
    jmp .loop
.done:
    popa
    ret

msg_32bit: db 'Protected mode active. Starting kernel...', 0

; Pad to sector boundary
times 8192-($-$$) db 0      ; Stage 2 is 16 sectors (8KB)
