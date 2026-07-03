# CLAUDE.md - ARM Edition

This file provides guidance to Claude Code when working with the ARM port of CLOS.

## Project Overview

This is the **ARM AArch64 port** of CLOS for Raspberry Pi 4B. Unlike the x86 version which requires a custom bootloader, this version boots directly via the GPU firmware.

## Build Commands

```bash
# Build for ARM
make -f Makefile.arm

# Clean
make -f Makefile.arm clean

# Run in QEMU
make -f Makefile.arm run

# Debug
make -f Makefile.arm debug
```

## Architecture: ARMv8-A (AArch64)

### Registers

- **General purpose**: X0-X30 (64-bit), W0-W30 (32-bit lower half)
- **Stack pointer**: SP
- **Program counter**: PC (not directly accessible)
- **Link register**: X30 (LR)
- **Zero register**: XZR (always reads as 0)

### Exception Levels

- **EL3**: Secure Monitor (firmware)
- **EL2**: Hypervisor (we start here)
- **EL1**: Kernel (we run here)
- **EL0**: User mode (future)

### System Registers

Access via `MSR` (write) and `MRS` (read):

```assembly
mrs x0, CurrentEL      ; Read current exception level
msr spsr_el2, x0       ; Write to saved program status
```

## Boot Process

```
1. Power On
   ↓
2. GPU Bootloader (VideoCore)
   • Loads from SD card
   • Reads config.txt
   • Loads kernel8.img to 0x80000
   • Starts all 4 cores in EL2
   ↓
3. Boot Code (boot/boot.S)
   • Halt cores 1-3
   • Core 0 drops to EL1
   • Clear BSS
   • Setup stack
   • Jump to kmain
   ↓
4. Kernel Main (kernel/kmain_arm.c)
   • Initialize UART
   • Print welcome message
   • Enter idle loop
```

## Memory Map (BCM2711)

```
Physical Address Range     Description
─────────────────────────────────────────
0x00000000 - 0x0007FFFF   VideoCore/GPU (reserved)
0x00080000                Kernel entry point
0x00080000 - 0x3FFFFFFF   SDRAM (up to 1GB per model)
0xFE000000 - 0xFE00FFFF   System Timer
0xFE100000 - 0xFE10001F   Power Management
0xFE200000 - 0xFE2000B3   GPIO
0xFE201000                UART0 (PL011)
0xFE215000                Mini UART (UART1) ← We use this
0xFE300000                GIC (Interrupt Controller)
```

## UART Driver

Mini UART (AUX UART) is simpler than PL011:

```c
// Base address
#define UART_BASE 0xFE215000

// Key registers
AUX_ENABLES   (UART_BASE + 0x04)  // Enable Mini UART
AUX_MU_IO     (UART_BASE + 0x40)  // Data register
AUX_MU_LSR    (UART_BASE + 0x54)  // Line status
AUX_MU_BAUD   (UART_BASE + 0x68)  // Baud rate

// Write character
while (!(mmio_read(AUX_MU_LSR) & 0x20));  // Wait for ready
mmio_write(AUX_MU_IO, c);                 // Write char
```

## GPIO Configuration

GPIO pins have alternative functions:

```
GPIO 14: TXD1 (UART transmit) - Alt function 5
GPIO 15: RXD1 (UART receive)  - Alt function 5

Configure via GPFSEL1 register:
Bits 12-14: GPIO 14 function (010 = alt5)
Bits 15-17: GPIO 15 function (010 = alt5)
```

## Assembly Syntax

ARM uses different syntax than x86:

### Instruction Format

```assembly
; x86 Intel syntax
mov eax, 5

; ARM syntax
mov x0, #5        ; # prefix for immediate values
```

### Memory Access

```assembly
; Load from address in x0 to x1
ldr x1, [x0]

; Store x1 to address in x0
str x1, [x0]

; Load with post-increment
ldr x1, [x0], #8  ; Load then x0 += 8
```

### Conditional Execution

```assembly
; Compare x0 with 0
cmp x0, #0

; Branch if zero
b.eq label

; Conditional branch variants
b.ne  ; Not equal
b.lt  ; Less than
b.ge  ; Greater or equal
cbz   ; Compare and branch if zero
cbnz  ; Compare and branch if not zero
```

## Common Patterns

### Memory-Mapped I/O

```c
// Write to register
static inline void mmio_write(unsigned long reg, unsigned int val) {
    *(volatile unsigned int *)reg = val;
}

// Read from register
static inline unsigned int mmio_read(unsigned long reg) {
    return *(volatile unsigned int *)reg;
}
```

### Delay Function

```c
static void delay(unsigned int count) {
    for (unsigned int i = 0; i < count; i++) {
        __asm__ volatile("nop");  // No operation
    }
}
```

### Wait For Event

```c
// Low-power idle
while (1) {
    __asm__ volatile("wfe");  // Wait for event
}
```

## Debugging

### QEMU

```bash
# Run with output
make -f Makefile.arm run

# Debug mode (wait for GDB)
make -f Makefile.arm debug

# In another terminal
gdb-multiarch build/kernel8.elf
(gdb) target remote :1234
(gdb) break kmain
(gdb) continue
```

### Check Disassembly

```bash
# After build, check generated assembly
cat build/kernel8.asm

# Or use objdump directly
aarch64-linux-gnu-objdump -d build/kernel8.elf
```

## Adding New Features

### Add a New Driver

1. Create `drivers/mydriver.c` and `include/mydriver.h`
2. Use memory-mapped I/O (check BCM2711 datasheet for addresses)
3. Add to Makefile.arm:
   ```makefile
   DRIVER_OBJ = $(BUILD)/uart.o $(BUILD)/mydriver.o

   $(BUILD)/mydriver.o: drivers/mydriver.c | $(BUILD)
       $(CC) $(CFLAGS) -c $< -o $@
   ```

### Enable Interrupts

Future work - requires:
1. Setup exception vector table
2. Configure GIC-400
3. Implement exception handlers
4. Enable interrupts (`msr daif, x0`)

## Differences from x86

| Aspect           | x86                  | ARM                    |
|------------------|----------------------|------------------------|
| **Syntax**       | Intel/AT&T           | ARM unified            |
| **Registers**    | 8 general (32-bit)   | 31 general (64-bit)    |
| **I/O**          | Port I/O (in/out)    | Memory-mapped          |
| **Stack**        | Grows down           | Grows down             |
| **Endianness**   | Little               | Little (configurable)  |
| **Call conv**    | Args on stack        | Args in X0-X7          |
| **Boot**         | BIOS → bootloader    | GPU firmware           |
| **Console**      | VGA text mode        | UART                   |

## Resources

- **BCM2711 Datasheet**: Official peripheral documentation
- **ARM ARM**: ARM Architecture Reference Manual
- **Cortex-A72 TRM**: Technical Reference Manual
- **Raspberry Pi Forums**: Community support

## Next Steps

Priority features to implement:

1. **Interrupts**: GIC-400 setup and exception handlers
2. **Timers**: System Timer or ARM Generic Timer
3. **Framebuffer**: HDMI output via MailboxProperty interface
4. **Multi-core**: Wake up cores 1-3
5. **MMU**: Virtual memory management
