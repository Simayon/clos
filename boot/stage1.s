; Stage 1 Bootloader - Boot Sector (512 bytes)
; Loads Stage 2 from disk and jumps to it

[BITS 16]
[ORG 0x7C00]

start:
    ; Save boot drive (BIOS passes it in DL)
    mov [boot_drive], dl

    ; Initialize segment registers
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00          ; Stack grows downward from bootloader

    ; Print boot message
    mov si, msg_boot
    call print_string

    ; Reset disk system
    mov ah, 0x00
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Load Stage 2 from disk
    ; Stage 2 will be at sector 2 (sector 1 is boot sector)
    mov ah, 0x02            ; BIOS read sector function
    mov al, 16              ; Number of sectors to read (16 sectors = 8KB for stage 2)
    mov ch, 0               ; Cylinder 0
    mov cl, 2               ; Start from sector 2 (sector 1 is boot sector)
    mov dh, 0               ; Head 0
    mov dl, [boot_drive]    ; Boot drive number
    mov bx, 0x7E00          ; Load stage 2 at 0x7E00
    int 0x13                ; BIOS disk interrupt

    jc disk_error           ; Jump if carry flag set (error)

    ; Print success message
    mov si, msg_loaded
    call print_string

    ; Jump to Stage 2 (pass boot drive in DL)
    mov dl, [boot_drive]
    jmp 0x7E00

disk_error:
    mov si, msg_error
    call print_string
    jmp $                   ; Hang

; Print null-terminated string (SI = string address)
print_string:
    pusha
.loop:
    lodsb                   ; Load byte from SI into AL
    or al, al               ; Check if zero
    jz .done
    mov ah, 0x0E            ; BIOS teletype function
    mov bh, 0               ; Page 0
    int 0x10                ; BIOS video interrupt
    jmp .loop
.done:
    popa
    ret

; Data
boot_drive: db 0            ; Boot drive number (filled by BIOS)
msg_boot:   db 'CLOS Stage 1...', 0x0D, 0x0A, 0
msg_loaded: db 'Loading Stage 2...', 0x0D, 0x0A, 0
msg_error:  db 'Disk read error!', 0x0D, 0x0A, 0

; Fill remaining space and add boot signature
times 510-($-$$) db 0
dw 0xAA55                   ; Boot signature
