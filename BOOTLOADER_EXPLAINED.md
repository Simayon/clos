# Building an x86 Operating System from Scratch: A Deep Dive into Bootloaders, Protected Mode, and Kernel Development

*A comprehensive guide to understanding how your computer boots and how operating systems take control of hardware*

---

## Introduction

Have you ever wondered what happens in those first few seconds when you press the power button on your computer? Before Windows, Linux, or macOS loads, before you see any graphics or login screens, a fascinating dance of hardware initialization, mode transitions, and bootloader magic occurs.

In this deep dive, we'll explore **CLOS** (Custom Lightweight Operating System), a bare-metal x86 kernel written entirely from scratch. Unlike most OS development tutorials that rely on GRUB or other bootloaders, CLOS implements a custom two-stage bootloader that handles everything: loading the kernel from disk, enabling the A20 line, setting up the Global Descriptor Table (GDT), and transitioning from 16-bit real mode to 32-bit protected mode.

By the end of this post, you'll understand:
- How the BIOS hands control to your bootloader
- The intricate process of switching from real mode to protected mode
- How memory is organized and managed
- How drivers communicate with hardware through I/O ports and memory-mapped I/O
- How interrupts work and why they're essential for modern operating systems

Let's dive in!

---

## Table of Contents

1. [The Boot Process: Stage 1](#stage-1-bootloader)
2. [Stage 2: The Heavy Lifter](#stage-2-bootloader)
3. [Protected Mode Transition](#protected-mode-transition)
4. [Kernel Entry and Initialization](#kernel-entry)
5. [Memory Layout and Linking](#memory-layout)
6. [Hardware Drivers](#hardware-drivers)
7. [Interrupts and the IDT](#interrupts)
8. [Complete Boot Flow](#complete-boot-flow)
9. [Conclusion](#conclusion)

---

## <a name="stage-1-bootloader"></a>The Boot Process: Stage 1 Bootloader

### The First 512 Bytes That Matter

When you power on a computer, the BIOS (Basic Input/Output System) performs a Power-On Self-Test (POST), then searches for bootable devices. When it finds one, it loads the first 512 bytes (the **boot sector**) from the disk into memory at address `0x7C00` and jumps to it.

These 512 bytes are precious real estate. They must:
1. Set up the execution environment
2. Load the next stage from disk
3. Transfer control to stage 2

Here's the stage 1 bootloader (`boot/stage1.s`):

```assembly
[BITS 16]           ; CPU starts in 16-bit real mode
[ORG 0x7C00]        ; BIOS loads us at address 0x7C00

start:
    ; Save boot drive number (BIOS passes it in DL register)
    mov [boot_drive], dl

    ; Initialize segment registers
    ; In real mode: physical_address = segment * 16 + offset
    xor ax, ax
    mov ds, ax      ; Data segment = 0
    mov es, ax      ; Extra segment = 0
    mov ss, ax      ; Stack segment = 0
    mov sp, 0x7C00  ; Stack grows downward from 0x7C00
```

### Understanding Real Mode Segmentation

In 16-bit real mode, the 8086 processor can only address 1MB of memory (20 address lines). To access memory beyond 64KB with 16-bit registers, it uses **segmentation**:

```
Physical Address = (Segment × 16) + Offset
Example: 0x1000:0x0500 = (0x1000 × 16) + 0x0500 = 0x10500
```

We set all segments to 0 for simplicity (flat memory model in real mode).

### Loading Stage 2 from Disk

The bootloader uses BIOS interrupt `0x13` to read sectors from disk:

```assembly
    ; Reset disk system first (some BIOSes require this)
    mov ah, 0x00
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Load Stage 2 from disk
    mov ah, 0x02        ; BIOS function: Read sectors
    mov al, 16          ; Number of sectors to read (16 sectors = 8KB)
    mov ch, 0           ; Cylinder 0
    mov cl, 2           ; Start from sector 2 (sector 1 is this boot sector)
    mov dh, 0           ; Head 0
    mov dl, [boot_drive]; Boot drive number
    mov bx, 0x7E00      ; Load to address 0x7E00 (right after boot sector)
    int 0x13            ; Call BIOS disk service

    jc disk_error       ; Jump if carry flag is set (error occurred)

    ; Success! Jump to stage 2
    mov dl, [boot_drive]
    jmp 0x7E00
```

### The CHS Addressing System

Early hard drives used **Cylinder-Head-Sector (CHS)** addressing:
- **Cylinder**: Concentric circles on the disk platter
- **Head**: Read/write head (one per disk surface)
- **Sector**: Smallest addressable unit (usually 512 bytes)

Our disk layout:
```
Sector 0:      Stage 1 bootloader (512 bytes)
Sectors 1-16:  Stage 2 bootloader (8KB)
Sectors 17+:   Kernel binary
```

### Boot Signature

Every valid boot sector must end with the magic number `0xAA55`:

```assembly
times 510-($-$$) db 0   ; Pad to 510 bytes
dw 0xAA55               ; Boot signature (little-endian)
```

This tells the BIOS: "Yes, I'm a bootable sector, execute me!"

---

## <a name="stage-2-bootloader"></a>Stage 2: The Heavy Lifter

Stage 2 has more breathing room (8KB) and handles the complex tasks:

```assembly
[BITS 16]
[ORG 0x7E00]        ; We're now at 0x7E00

stage2_start:
    mov [boot_drive], dl
    mov si, msg_stage2
    call print_string

    ; Three critical tasks:
    call enable_a20     ; Enable A20 line
    call load_kernel    ; Load kernel from disk
    ; Then: setup GDT and enter protected mode
```

### The A20 Line Mystery

This is one of computing's most infamous backward-compatibility hacks.

**The Problem:**
- The 8086 processor (1978) had 20 address lines → 1MB addressable memory
- Addresses wrapped around at 1MB (address 0x100000 became 0x00000)
- Some software relied on this wrapping behavior
- When the 80286 came out with 24 address lines, IBM had to maintain compatibility

**The Solution:**
IBM connected address line 20 (A20) to a keyboard controller output pin. By default, it's disabled, forcing the old wrapping behavior. To access memory above 1MB, we must enable it.

```assembly
enable_a20:
    ; Method: Keyboard Controller (8042 chip)

    ; 1. Disable keyboard
    call a20_wait_1
    mov al, 0xAD
    out 0x64, al            ; Command port

    ; 2. Read current output port value
    call a20_wait_1
    mov al, 0xD0            ; Read output port command
    out 0x64, al

    call a20_wait_2
    in al, 0x60             ; Read data port
    push ax                 ; Save current value

    ; 3. Write modified value with A20 enabled
    call a20_wait_1
    mov al, 0xD1            ; Write output port command
    out 0x64, al

    call a20_wait_1
    pop ax
    or al, 2                ; Set bit 1 (A20 enable)
    out 0x60, al            ; Write to data port

    ; 4. Re-enable keyboard
    call a20_wait_1
    mov al, 0xAE
    out 0x64, al
    ret

a20_wait_1:
    in al, 0x64             ; Read status register
    test al, 2              ; Test bit 1 (input buffer full)
    jnz a20_wait_1          ; Loop until empty
    ret

a20_wait_2:
    in al, 0x64
    test al, 1              ; Test bit 0 (output buffer full)
    jz a20_wait_2           ; Loop until ready
    ret
```

### Loading the Kernel

We load the kernel to a temporary location (0x10000) because we're still in real mode with segment:offset addressing:

```assembly
load_kernel:
    ; Reset disk system
    mov ah, 0x00
    mov dl, [boot_drive]
    int 0x13
    jc kernel_error

    ; Load kernel to 0x10000 (segment 0x1000, offset 0)
    mov ah, 0x02            ; Read sectors
    mov al, 32              ; Read 32 sectors (16KB)
    mov ch, 0               ; Cylinder 0
    mov cl, 18              ; Sector 18 (after boot + stage2)
    mov dh, 0               ; Head 0
    mov dl, [boot_drive]
    mov bx, 0x1000          ; ES = 0x1000
    mov es, bx
    xor bx, bx              ; BX = 0 (ES:BX = 0x1000:0x0000 = 0x10000)
    int 0x13

    jc kernel_error
    ret
```

---

## <a name="protected-mode-transition"></a>Protected Mode Transition: The Big Switch

### Understanding the Global Descriptor Table (GDT)

Protected mode uses **descriptors** instead of simple segment values. Each descriptor defines:
- **Base address**: Where the segment starts in physical memory
- **Limit**: Size of the segment
- **Access rights**: Readable, writable, executable, privilege level

```assembly
gdt_start:
    ; Null descriptor (required by Intel specification)
    dd 0x0
    dd 0x0

    ; Code segment descriptor
    dw 0xFFFF       ; Limit (bits 0-15)
    dw 0x0          ; Base (bits 0-15)
    db 0x0          ; Base (bits 16-23)
    db 10011010b    ; Access byte
    db 11001111b    ; Flags + Limit (bits 16-19)
    db 0x0          ; Base (bits 24-31)

    ; Data segment descriptor
    dw 0xFFFF       ; Limit (bits 0-15)
    dw 0x0          ; Base (bits 0-15)
    db 0x0          ; Base (bits 16-23)
    db 10010010b    ; Access byte
    db 11001111b    ; Flags + Limit (bits 16-19)
    db 0x0          ; Base (bits 24-31)

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Size of GDT - 1
    dd gdt_start                 ; Address of GDT

CODE_SEG equ 0x08       ; Offset of code segment (8 bytes from start)
DATA_SEG equ 0x10       ; Offset of data segment (16 bytes from start)
```

### Decoding the Access Byte (Code Segment: 10011010b)

```
Bit 7:    Present (1 = valid segment)
Bit 6-5:  DPL (00 = ring 0, kernel privilege)
Bit 4:    Descriptor type (1 = code/data segment)
Bit 3:    Executable (1 = code segment)
Bit 2:    Direction/Conforming (0 = grows up)
Bit 1:    Readable (1 = can read code)
Bit 0:    Accessed (0 = not accessed yet)
```

### Decoding the Flags Byte (11001111b)

```
Bit 7:    Granularity (1 = limit in 4KB blocks)
Bit 6:    Size (1 = 32-bit segment)
Bit 5:    Reserved (0)
Bit 4:    Available (0)
Bits 3-0: Limit bits 16-19 (1111 = max limit)
```

With granularity=1 and limit=0xFFFFF, the segment size is:
```
0xFFFFF * 4KB = 4GB (entire 32-bit address space)
```

### Making the Switch

```assembly
    cli                     ; Disable interrupts (critical!)
    lgdt [gdt_descriptor]   ; Load GDT

    ; Set bit 0 of CR0 (Control Register 0) to enable protected mode
    mov eax, cr0
    or eax, 1               ; Set Protection Enable bit
    mov cr0, eax

    ; Far jump to flush CPU pipeline and load CS with code segment
    jmp dword CODE_SEG:protected_mode
```

**Why `jmp dword`?**

The `dword` keyword is crucial here. Without it, NASM generates a 16-bit far jump, which uses a 16-bit offset. With `dword`, it generates a 32-bit far jump. This:
1. Flushes the CPU's instruction pipeline (which still contains 16-bit instructions)
2. Loads CS with the new code segment selector (0x08)
3. Jumps to the 32-bit code

### Now in Protected Mode

```assembly
[BITS 32]           ; Assembler now generates 32-bit code

protected_mode:
    ; Update all segment registers with data segment selector
    mov ax, DATA_SEG    ; 0x10
    mov ds, ax          ; Data segment
    mov ss, ax          ; Stack segment
    mov es, ax          ; Extra segment
    mov fs, ax          ; General purpose
    mov gs, ax          ; General purpose

    ; Setup stack
    mov ebp, 0x90000
    mov esp, ebp        ; Stack grows downward from 0x90000

    ; Copy kernel from temporary location to final location
    call copy_kernel

    ; Jump to kernel entry point
    jmp 0x100000
```

### The Kernel Copy

```assembly
copy_kernel:
    mov esi, 0x10000    ; Source: temporary location
    mov edi, 0x100000   ; Destination: 1MB mark
    mov ecx, 4096       ; Copy 4096 dwords (16KB)
    rep movsd           ; Repeat: move dword [ESI] to [EDI], increment both
    ret
```

The `rep movsd` instruction is beautifully efficient:
- `rep`: Repeat while ECX > 0
- `movsd`: Move 32-bit dword from [ESI] to [EDI], increment ESI and EDI
- Copies 16KB in ~4096 CPU cycles

---

## <a name="kernel-entry"></a>Kernel Entry and Initialization

### The Assembly Entry Point

```assembly
; kernel/entry.s
[BITS 32]

global _start           ; Export symbol for linker
extern kmain            ; Import C function

section .text
_start:
    ; Setup kernel stack
    mov esp, kernel_stack_top

    ; Call kernel main function
    call kmain

    ; If kmain returns (it shouldn't), halt forever
    cli                 ; Disable interrupts
.hang:
    hlt                 ; Halt CPU (low power mode)
    jmp .hang           ; Loop forever

section .bss
align 16                ; Align to 16-byte boundary (CPU optimization)
kernel_stack_bottom:
    resb 16384          ; Reserve 16KB (uninitialized)
kernel_stack_top:
```

**Why the halt loop?**
- `kmain()` should never return (it runs forever)
- If it does return (bug), we halt the CPU gracefully
- `hlt` puts CPU in low-power state until next interrupt
- Since interrupts are disabled (`cli`), this effectively freezes the system

### The C Kernel Main

```c
// kernel/kmain.c
#include "framebuffer.h"
#include "idt.h"
#include "keyboard.h"
#include "shell.h"

void kmain(void) {
    /* Initialize framebuffer (VGA text mode driver) */
    fb_init();

    /* Initialize IDT (interrupt handling) */
    idt_init();

    /* Initialize keyboard driver */
    keyboard_init();

    /* Run interactive shell */
    shell_run();

    /* Should never reach here */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
```

This is the heart of your OS. Everything starts here.

---

## <a name="memory-layout"></a>Memory Layout and Linking

### The Linker Script

```ld
/* link.ld */
ENTRY(_start)           /* Entry point is the _start symbol */

SECTIONS {
    . = 0x100000;       /* Start kernel at 1MB */

    .text ALIGN(4K) : { /* Code section */
        *(.text)        /* All .text sections from all object files */
    }

    .rodata ALIGN(4K) : { /* Read-only data */
        *(.rodata)
    }

    .data ALIGN(4K) : {   /* Initialized global variables */
        *(.data)
    }

    .bss ALIGN(4K) : {    /* Uninitialized data (zeroed by loader) */
        *(COMMON)
        *(.bss)
    }
}
```

**Why 1MB (0x100000)?**

The first megabyte of x86 memory is a minefield:

```
0x00000000 - 0x000003FF:  Real Mode IVT (Interrupt Vector Table)
0x00000400 - 0x000004FF:  BIOS Data Area
0x00000500 - 0x00007BFF:  Free conventional memory
0x00007C00 - 0x00007DFF:  Bootloader stage 1
0x00007E00 - 0x00009FFF:  Bootloader stage 2
0x0000A000 - 0x0009FFFF:  Extended BIOS Data Area
0x000A0000 - 0x000BFFFF:  VGA video memory
0x000C0000 - 0x000FFFFF:  BIOS ROM
0x00100000+:              Free for kernel!
```

### Section Alignment

Each section is aligned to 4KB (page size on x86). This is important for:
1. **Memory protection**: Pages are the smallest unit of memory protection
2. **Virtual memory**: When you implement paging, pages must be aligned
3. **Performance**: CPU cache lines and TLB work better with aligned data

### From ELF to Flat Binary

The build process creates an ELF executable first, then converts it:

```makefile
$(KERNEL_BIN): $(ALL_OBJECTS)
    @echo "Linking kernel..."
    $(LD) $(LDFLAGS) $(ALL_OBJECTS) -o $(BUILD)/kernel.elf
    @echo "Converting to flat binary..."
    objcopy -O binary $(BUILD)/kernel.elf $@
```

**Why this two-step process?**

- **ELF format** includes headers, symbol tables, debugging info (good for debugging with GDB)
- **Flat binary** is just the raw machine code (what the bootloader expects)

Without `objcopy`, the bootloader would try to execute ELF headers as code!

---

## <a name="hardware-drivers"></a>Hardware Drivers: Talking to the Machine

### Port I/O: The Hardware Interface

```assembly
; drivers/io.s
global outb
global inb

; outb(port, data) - Send a byte to an I/O port
outb:
    mov al, [esp + 8]    ; data (second argument)
    mov dx, [esp + 4]    ; port (first argument)
    out dx, al           ; Send AL to port DX
    ret

; inb(port) - Read a byte from an I/O port
inb:
    mov dx, [esp + 4]    ; port
    in al, dx            ; Read from port DX into AL
    ret                  ; AL contains return value
```

**Understanding I/O Ports:**

I/O ports are like mailboxes for hardware devices. Each device has one or more port numbers:

```
0x20, 0x21:  Master PIC (Programmable Interrupt Controller)
0xA0, 0xA1:  Slave PIC
0x60:        PS/2 Keyboard data
0x64:        PS/2 Keyboard command/status
0x3D4, 0x3D5: VGA cursor control
```

The `out` and `in` instructions are privileged (only work in ring 0/kernel mode).

### VGA Text Mode Driver

```c
// drivers/framebuffer.c
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5
#define FB_WIDTH 80
#define FB_HEIGHT 25

/* VGA text mode framebuffer at 0xB8000 */
static char *fb = (char *)0xB8000;
static unsigned int cursor_pos = 0;
```

**VGA Text Mode Memory Map:**

```
Address 0xB8000: Character cell (0, 0)
Address 0xB8002: Character cell (0, 1)
...
Address 0xB8F9E: Character cell (24, 79) - last cell

Each cell = 2 bytes:
  [Offset + 0]: ASCII character
  [Offset + 1]: Attribute byte

Attribute byte format:
  Bits 7-4: Background color (0-15)
  Bits 3-0: Foreground color (0-15)
```

**Color Palette (0-15):**
```
0: Black        8: Dark Gray
1: Blue         9: Light Blue
2: Green        A: Light Green
3: Cyan         B: Light Cyan
4: Red          C: Light Red
5: Magenta      D: Light Magenta
6: Brown        E: Yellow
7: Light Gray   F: White
```

### Writing to the Framebuffer

```c
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg) {
    fb[i] = c;                                  // Character byte
    fb[i + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F); // Attribute byte
}
```

**Example:** Write 'A' in green text on red background at position (5, 10):

```c
unsigned int pos = (5 * 80 + 10) * 2;  // Row 5, Column 10, 2 bytes per cell
fb_write_cell(pos, 'A', 2, 4);         // fg=2 (green), bg=4 (red)

Result:
  fb[pos]   = 'A'  (0x41)
  fb[pos+1] = 0x42 (0100 0010 binary)
                     ││││ ││││
                     ││││ └┴┴┴── Foreground: 0010 = 2 (green)
                     └┴┴┴─────── Background: 0100 = 4 (red)
```

### Moving the Hardware Cursor

```c
void fb_move_cursor(unsigned short pos) {
    /* VGA cursor is 16-bit position, sent in two 8-bit parts */
    outb(FB_COMMAND_PORT, 14);                  // Select high byte register
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);      // Send high byte
    outb(FB_COMMAND_PORT, 15);                  // Select low byte register
    outb(FB_DATA_PORT, pos & 0xFF);             // Send low byte
}
```

The VGA controller has internal registers:
- Register 14: Cursor location high byte
- Register 15: Cursor location low byte

To write a register: send register number to command port (0x3D4), then send value to data port (0x3D5).

---

## <a name="interrupts"></a>Interrupts and the IDT

### What Are Interrupts?

Interrupts are events that cause the CPU to temporarily stop what it's doing and jump to a handler function. They can be:

- **Hardware interrupts**: Keyboard press, timer tick, network packet arrival
- **Software interrupts**: System calls (int 0x80 on Linux)
- **Exceptions**: Divide by zero, page fault, invalid opcode

### The Interrupt Descriptor Table (IDT)

```c
// kernel/idt.c

/* IDT entry structure (8 bytes) */
struct idt_entry {
    unsigned short base_low;    /* Handler address bits 0-15 */
    unsigned short selector;    /* Code segment selector */
    unsigned char zero;         /* Always 0 */
    unsigned char flags;        /* Type and attributes */
    unsigned short base_high;   /* Handler address bits 16-31 */
} __attribute__((packed));

/* IDT pointer structure */
struct idt_ptr {
    unsigned short limit;       /* Size of IDT - 1 */
    unsigned int base;          /* Address of IDT */
} __attribute__((packed));

struct idt_entry idt[256];      /* 256 possible interrupts */
struct idt_ptr idtp;
```

### Setting Up an IDT Entry

```c
void idt_set_gate(unsigned char num, unsigned int handler) {
    idt[num].base_low = handler & 0xFFFF;
    idt[num].base_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = 0x08;    /* Kernel code segment */
    idt[num].zero = 0;
    idt[num].flags = 0x8E;       /* Present, ring 0, 32-bit interrupt gate */
}
```

**Flags byte (0x8E = 10001110):**
```
Bit 7:    Present (1 = entry is valid)
Bits 6-5: DPL (00 = ring 0, kernel only)
Bit 4:    Storage segment (0 = interrupt gate)
Bits 3-0: Gate type (1110 = 32-bit interrupt gate)
```

### The PIC Remapping Problem

By default, the 8259 PIC (Programmable Interrupt Controller) maps hardware IRQs to interrupts 0-15. But Intel reserves interrupts 0-31 for CPU exceptions!

```
Default mapping (bad):
  IRQ 0 (Timer)    → INT 0  (Divide by zero exception) ❌
  IRQ 1 (Keyboard) → INT 1  (Debug exception) ❌

Remapped (good):
  IRQ 0 (Timer)    → INT 32 ✓
  IRQ 1 (Keyboard) → INT 33 ✓
```

### PIC Remapping Code

```c
static void pic_remap(void) {
    /* Save current masks */
    unsigned char mask1 = inb(0x21);
    unsigned char mask2 = inb(0xA1);

    /* Initialize both PICs */
    outb(0x20, 0x11);    /* ICW1: Begin initialization */
    outb(0xA0, 0x11);

    /* Set vector offsets */
    outb(0x21, 0x20);    /* ICW2: Master PIC offset to 32 */
    outb(0xA1, 0x28);    /* ICW2: Slave PIC offset to 40 */

    /* Configure cascade mode */
    outb(0x21, 0x04);    /* ICW3: Slave on IRQ 2 */
    outb(0xA1, 0x02);    /* ICW3: Slave cascade identity */

    /* Set 8086 mode */
    outb(0x21, 0x01);    /* ICW4: 8086 mode */
    outb(0xA1, 0x01);

    /* Restore masks */
    outb(0x21, mask1);
    outb(0xA1, mask2);
}
```

### Interrupt Handler (Assembly)

```assembly
; kernel/idt_asm.s
global irq1
extern keyboard_handler

irq1:
    pusha               ; Push all general-purpose registers
                        ; (EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI)

    call keyboard_handler  ; Call C handler function

    ; Send End of Interrupt (EOI) to PIC
    mov al, 0x20
    out 0x20, al        ; Tell PIC we're done

    popa                ; Pop all registers
    iret                ; Return from interrupt (pops EIP, CS, EFLAGS)
```

**Why EOI?**

The PIC won't send another interrupt until you acknowledge the current one by sending 0x20 to port 0x20.

### Keyboard Driver

```c
// drivers/keyboard.c
#define KEYBOARD_DATA_PORT 0x60

static char keyboard_buffer[128];
static int buffer_start = 0;
static int buffer_end = 0;

/* Scancode to ASCII translation table */
static const char scancode_to_ascii[] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '-', '=', '\b', '\t', 'q', 'w', 'e', 'r',
    't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
    '\'', '`', 0, '\\', 'z', 'x', 'c', 'v', 'b', 'n',
    'm', ',', '.', '/', 0, '*', 0, ' '
};

void keyboard_handler(void) {
    unsigned char scancode = inb(KEYBOARD_DATA_PORT);

    /* Check if key release (bit 7 set) */
    if (scancode & 0x80) {
        /* Handle shift release, etc. */
        return;
    }

    /* Translate scancode to ASCII */
    if (scancode < sizeof(scancode_to_ascii)) {
        char ascii = scancode_to_ascii[scancode];
        if (ascii != 0) {
            /* Add to circular buffer */
            keyboard_buffer[buffer_end] = ascii;
            buffer_end = (buffer_end + 1) % 128;
        }
    }
}
```

---

## <a name="complete-boot-flow"></a>Complete Boot Flow: Putting It All Together

```
┌─────────────────────────────────────────────────────────────┐
│ HARDWARE POWER-ON                                           │
├─────────────────────────────────────────────────────────────┤
│ 1. CPU reset vector → 0xFFFF:0x0000 (BIOS entry point)     │
│ 2. BIOS POST (Power-On Self-Test)                          │
│ 3. BIOS searches for bootable devices                      │
│ 4. BIOS loads sector 0 → 0x7C00                            │
│ 5. BIOS verifies signature (0xAA55)                        │
│ 6. BIOS jumps to 0x7C00                                    │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ STAGE 1 BOOTLOADER (512 bytes at 0x7C00)                   │
├─────────────────────────────────────────────────────────────┤
│ • CPU in 16-bit real mode                                   │
│ • Setup segments: DS=ES=SS=0, SP=0x7C00                    │
│ • Save boot drive number (from DL register)                │
│ • Load stage 2 (sectors 2-17) to 0x7E00 using INT 0x13    │
│ • Jump to 0x7E00                                           │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ STAGE 2 BOOTLOADER (8KB at 0x7E00)                         │
├─────────────────────────────────────────────────────────────┤
│ • Still in 16-bit real mode                                 │
│ • Enable A20 line via keyboard controller                   │
│   (allows access to memory above 1MB)                      │
│ • Load kernel (sectors 18+) to 0x10000 using INT 0x13     │
│ • Setup GDT with flat memory model:                        │
│   - Code segment: base=0, limit=4GB, executable           │
│   - Data segment: base=0, limit=4GB, writable             │
│ • Disable interrupts (CLI)                                 │
│ • Load GDT register (LGDT)                                 │
│ • Set CR0 bit 0 (enable protected mode)                    │
│ • Far jump to flush pipeline: JMP 0x08:protected_mode      │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ PROTECTED MODE (32-bit)                                     │
├─────────────────────────────────────────────────────────────┤
│ • CPU now in 32-bit protected mode                          │
│ • Update segment registers: DS=ES=SS=FS=GS=0x10           │
│ • Setup stack: ESP=EBP=0x90000                             │
│ • Copy kernel: 0x10000 → 0x100000 (using REP MOVSD)        │
│ • Jump to kernel entry: JMP 0x100000                       │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ KERNEL ENTRY (_start in kernel/entry.s)                     │
├─────────────────────────────────────────────────────────────┤
│ • Running at 0x100000                                       │
│ • Setup kernel stack: ESP=kernel_stack_top                 │
│ • Call kmain()                                             │
│ • If kmain returns: CLI, HLT loop                          │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ KERNEL MAIN (kmain in kernel/kmain.c)                       │
├─────────────────────────────────────────────────────────────┤
│ 1. fb_init()                                               │
│    • Clear VGA framebuffer (0xB8000)                       │
│    • Set all cells to spaces with default color            │
│    • Initialize cursor position                            │
│                                                             │
│ 2. idt_init()                                              │
│    • Clear IDT (256 entries)                               │
│    • Remap PIC (IRQs 0-15 → INTs 32-47)                    │
│    • Setup interrupt handlers                              │
│    • Load IDT register (LIDT)                              │
│    • Enable interrupts (STI)                               │
│                                                             │
│ 3. keyboard_init()                                         │
│    • Setup IRQ1 handler for keyboard                       │
│    • Initialize keyboard buffer                            │
│                                                             │
│ 4. shell_run()                                             │
│    • Enter main loop                                       │
│    • Read input from keyboard buffer                       │
│    • Parse and execute commands                            │
│    • Display output to framebuffer                         │
└─────────────────────────────────────────────────────────────┘
                         ↓
┌─────────────────────────────────────────────────────────────┐
│ RUNNING SYSTEM                                              │
├─────────────────────────────────────────────────────────────┤
│ • Kernel running in ring 0                                  │
│ • Interrupts enabled                                        │
│ • Hardware IRQs handled:                                    │
│   - IRQ0 (Timer) → INT 32                                  │
│   - IRQ1 (Keyboard) → INT 33                               │
│ • Display: VGA text mode (80x25 at 0xB8000)                │
│ • Input: PS/2 keyboard via interrupts                      │
│ • Shell: Interactive command interpreter                   │
└─────────────────────────────────────────────────────────────┘
```

### Example: User Presses 'A' Key

```
1. USER ACTION
   ↓ [Presses 'A' key]

2. KEYBOARD HARDWARE
   ↓ • Generates scancode 0x1E for 'A'
   ↓ • Sends to keyboard controller
   ↓ • Places scancode in output buffer (port 0x60)
   ↓ • Raises IRQ1 signal

3. PIC (8259)
   ↓ • Receives IRQ1 on input pin
   ↓ • Checks interrupt mask (is IRQ1 enabled?)
   ↓ • Sends INT 33 to CPU (IRQ1 remapped to 32+1)

4. CPU
   ↓ • Receives interrupt 33
   ↓ • Saves current state: PUSH EFLAGS, PUSH CS, PUSH EIP
   ↓ • Looks up INT 33 in IDT → finds irq1 handler address
   ↓ • Jumps to irq1 handler

5. IRQ1 HANDLER (idt_asm.s)
   ↓ • PUSHA (save all general registers)
   ↓ • Call keyboard_handler()

6. KEYBOARD_HANDLER (keyboard.c)
   ↓ • scancode = inb(0x60)  → reads 0x1E
   ↓ • ascii = scancode_to_ascii[0x1E] → 'a'
   ↓ • if (shift_pressed) ascii = 'A'
   ↓ • keyboard_buffer[buffer_end++] = ascii
   ↓ • return

7. IRQ1 HANDLER CLEANUP
   ↓ • outb(0x20, 0x20)  → Send EOI to PIC
   ↓ • POPA (restore all registers)
   ↓ • IRET (return from interrupt: POP EIP, POP CS, POP EFLAGS)

8. SHELL (shell.c)
   ↓ • Polling or waiting for input
   ↓ • c = keyboard_getchar() → reads from buffer → 'A'
   ↓ • fb_write_string(&c, FG_WHITE, BG_BLACK)

9. FRAMEBUFFER (framebuffer.c)
   ↓ • pos = cursor_pos * 2
   ↓ • fb[pos] = 'A'
   ↓ • fb[pos+1] = 0x0F  (white on black)
   ↓ • cursor_pos++
   ↓ • fb_move_cursor(cursor_pos)

10. VGA HARDWARE
    ↓ • Continuously scans memory at 0xB8000
    ↓ • Finds 'A' character with attribute 0x0F
    ↓ • Displays white 'A' on black background on screen
    ✓ User sees 'A' appear!
```

---

## Memory Map: The Complete Picture

```
0x00000000 ┌──────────────────────────────────────────────┐
           │ Real Mode IVT (Interrupt Vector Table)       │ 1KB
0x00000400 ├──────────────────────────────────────────────┤
           │ BIOS Data Area (BDA)                         │ 256B
0x00000500 ├──────────────────────────────────────────────┤
           │                                              │
           │ Free Conventional Memory                     │
           │                                              │
0x00007C00 ├──────────────────────────────────────────────┤
           │ Stage 1 Bootloader (512 bytes)               │
0x00007E00 ├──────────────────────────────────────────────┤
           │ Stage 2 Bootloader (8KB)                     │
0x00010000 ├──────────────────────────────────────────────┤
           │ Kernel (temporary, loaded by BIOS)           │
           │ (Later copied to 0x100000)                   │
0x00090000 ├──────────────────────────────────────────────┤
           │ Bootloader Stack (grows downward)            │
0x000A0000 ├══════════════════════════════════════════════┤
           │ VGA Video Memory (Graphics Mode)             │
0x000B8000 ├──────────────────────────────────────────────┤
           │ VGA Text Mode (80x25x2 = 4000 bytes)         │ ← fb pointer
           │   Cell 0: char + attr                        │
           │   Cell 1: char + attr                        │
           │   ...                                        │
           │   Cell 1999: char + attr                     │
0x000C0000 ├──────────────────────────────────────────────┤
           │ VGA BIOS                                     │
0x000F0000 ├──────────────────────────────────────────────┤
           │ System BIOS ROM                              │
0x00100000 ├══════════════════════════════════════════════┤
           │ KERNEL BASE ADDRESS (1MB)                    │
           │                                              │
           │ .text Section (Code)                         │
           │   ├─ _start (entry point)                   │
           │   ├─ kmain                                   │
           │   ├─ fb_init, fb_write_string               │
           │   ├─ idt_init, keyboard_init                │
           │   └─ ... (all kernel functions)             │
           │                                              │
           │ .rodata Section (Read-only data)             │
           │   ├─ String literals                        │
           │   └─ Constant data                          │
           │                                              │
           │ .data Section (Initialized globals)          │
           │   ├─ fb pointer (0xB8000)                   │
           │   ├─ cursor_pos                             │
           │   └─ ... (initialized variables)            │
           │                                              │
           │ .bss Section (Uninitialized, zeroed)         │
           │   ├─ idt[256]                               │
           │   ├─ keyboard_buffer[128]                   │
           │   ├─ kernel_stack_bottom                    │
           │   │  [16KB stack space]                     │
           │   └─ kernel_stack_top ← ESP                 │
           │                                              │
           ├──────────────────────────────────────────────┤
           │                                              │
           │ Free Memory (for future use)                 │
           │ • Dynamic allocations                        │
           │ • Page tables                                │
           │ • User programs                              │
           │                                              │
0xFFFFFFFF └──────────────────────────────────────────────┘
```

---

## <a name="conclusion"></a>Conclusion

Building an operating system from scratch is one of the most rewarding experiences in computer science. You've now seen:

1. **The boot process**: From BIOS to bootloader to kernel
2. **Mode transitions**: Real mode → Protected mode
3. **Memory management**: Segmentation, GDT, linker scripts
4. **Hardware interaction**: I/O ports, memory-mapped I/O
5. **Interrupt handling**: IDT, PIC, keyboard driver
6. **Low-level programming**: Assembly and C working together

### Key Takeaways

**Every abstraction has a foundation.**
When you type on your keyboard, you're triggering a chain of events from hardware signals to interrupt handlers to application code. Understanding this stack makes you a better programmer at every level.

**Backward compatibility is hard.**
The A20 line hack is a perfect example of how one design decision (8086 memory wrapping) can haunt us for decades. Modern x86_64 systems still deal with this!

**Simplicity is powerful.**
VGA text mode is incredibly simple: write characters to memory, and they appear on screen. No GPU drivers, no complex rendering pipelines. Sometimes the simplest solutions are the best.

**Assembly is beautiful.**
While high-level languages are great for productivity, nothing beats assembly for understanding what the CPU actually does. Every `mov`, every `jmp`, every `int` has a purpose.

### What's Next?

If you want to extend CLOS, here are some ideas:

1. **Memory Management**: Implement paging for virtual memory
2. **Process Scheduling**: Add multitasking with a timer interrupt
3. **File System**: Implement a simple filesystem (FAT12 or custom)
4. **User Mode**: Setup privilege levels (ring 3) for user programs
5. **System Calls**: Implement a syscall interface (int 0x80 style)
6. **Networking**: Add a simple network stack (Ethernet, IP, TCP)

### Resources

- **Intel Software Developer Manuals**: The bible of x86 architecture
- **OSDev Wiki**: Comprehensive OS development tutorials
- **James Molloy's Kernel Tutorial**: Classic tutorial series
- **Linux 0.01 Source Code**: See how Linus did it in 1991

### Final Thoughts

Every time you use a computer, you're standing on the shoulders of giants who figured out these intricate details. BIOS developers who created the boot protocol. Intel engineers who designed the x86 architecture. OS developers who built abstractions on top of bare metal.

Now you're one of them. You've built an OS from scratch. You've written a bootloader. You've switched CPU modes. You've handled interrupts. You've talked directly to hardware.

That's pretty amazing.

Happy hacking! 🚀

---

*Written by someone who believes that understanding how computers work at the lowest level makes you appreciate the abstractions we use every day.*

*CLOS - Custom Lightweight Operating System*
*"Because sometimes you need to build it yourself to truly understand it."*
