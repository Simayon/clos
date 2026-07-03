# CLOS - ARM Edition (Raspberry Pi 4B)

This is the ARM AArch64 port of CLOS, targeting the Raspberry Pi 4B.

## Architecture

- **Target**: Raspberry Pi 4B
- **CPU**: ARM Cortex-A72 (ARMv8-A)
- **Architecture**: AArch64 (64-bit ARM)
- **Boot**: GPU bootloader → kernel8.img

## Key Differences from x86 Version

### Boot Process

**x86 (BIOS)**:
```
BIOS → Stage 1 bootloader → Stage 2 bootloader → Kernel
```

**ARM (Raspberry Pi)**:
```
GPU Bootloader → kernel8.img (directly at 0x80000)
```

No custom bootloader needed! The GPU firmware loads `kernel8.img` directly.

### Memory Map

```
0x00000000 - 0x0007FFFF: GPU/VideoCore (reserved)
0x00080000:              Kernel entry point
0xFE000000 - 0xFEFFFFFF: Peripherals (UART, GPIO, etc.)
```

### Console Output

- **x86**: VGA text mode at 0xB8000
- **ARM**: UART (Mini UART) via GPIO pins 14/15

### Exception Levels

ARM has privilege levels called Exception Levels (EL):

- **EL0**: User mode (applications)
- **EL1**: Kernel mode (OS) ← We run here
- **EL2**: Hypervisor mode (virtualization)
- **EL3**: Secure monitor (TrustZone)

The GPU bootloader starts us in EL2, and we drop to EL1.

## Building

### Prerequisites

Install ARM cross-compiler and QEMU:

```bash
sudo apt install gcc-aarch64-linux-gnu qemu-system-arm
```

Check installation:

```bash
make -f Makefile.arm check
```

### Build Commands

```bash
# Build kernel8.img
make -f Makefile.arm

# Clean build
make -f Makefile.arm clean

# Run in QEMU
make -f Makefile.arm run

# Debug with GDB
make -f Makefile.arm debug
```

## Running on Real Hardware

### SD Card Setup

1. Format SD card as FAT32
2. Download Raspberry Pi firmware files:
   - `bootcode.bin`
   - `start4.elf`
   - `fixup4.dat`
3. Copy `kernel8.img` to SD card
4. Insert SD card into Raspberry Pi 4B
5. Connect USB-Serial adapter to GPIO 14/15
6. Open serial terminal at 115200 baud
7. Power on!

### Serial Connection

```
Raspberry Pi GPIO:
Pin 8  (GPIO 14) → TXD → RX on USB-Serial
Pin 10 (GPIO 15) → RXD → TX on USB-Serial
Pin 6  (GND)     → GND on USB-Serial
```

Serial settings: **115200 baud, 8N1, no flow control**

```bash
# Linux
screen /dev/ttyUSB0 115200

# Or
minicom -D /dev/ttyUSB0 -b 115200
```

## Project Structure

```
clos/
├── boot/
│   └── boot.S              # AArch64 boot code
├── kernel/
│   ├── entry_arm.S         # ARM assembly entry
│   └── kmain_arm.c         # Kernel main
├── drivers/
│   └── uart.c              # Mini UART driver
├── include/
│   └── uart.h              # UART header
├── link_arm.ld             # ARM linker script
├── Makefile.arm            # ARM build system
└── README_ARM.md           # This file
```

## Code Differences

### Boot Code

**x86 boot/stage2.s**:
```assembly
mov eax, cr0
or eax, 1           ; Enter protected mode
mov cr0, eax
jmp CODE_SEG:protected_mode
```

**ARM boot/boot.S**:
```assembly
mrs x0, mpidr_el1   ; Get CPU ID
cbz x0, core0_init  ; Only core 0 continues
// Drop from EL2 to EL1
mov x0, #0x3c5
msr spsr_el2, x0
adr x0, el1_entry
msr elr_el2, x0
eret                ; Enter EL1
```

### I/O Operations

**x86 (Port I/O)**:
```c
outb(0x3D4, 14);    // VGA cursor control
```

**ARM (Memory-Mapped I/O)**:
```c
*(volatile unsigned int *)0xFE215040 = 'A';  // UART transmit
```

### Calling Convention

**x86 (32-bit cdecl)**:
- Arguments on stack
- Return value in EAX
- Caller cleans stack

**ARM (AArch64 AAPCS)**:
- First 8 args in X0-X7 registers
- Return value in X0
- Callee-saved: X19-X29

## Hardware Differences

### Interrupts

- **x86**: 8259 PIC (Programmable Interrupt Controller)
- **ARM**: GIC-400 (Generic Interrupt Controller)

### Timers

- **x86**: PIT (Programmable Interval Timer) at 1.193182 MHz
- **ARM**: System Timer at 1 MHz

### GPIO

ARM has general-purpose I/O pins directly accessible:
- 54 GPIO pins on BCM2711
- Configurable function select (UART, SPI, I2C, PWM, etc.)
- Pull-up/down resistors

## Current Features

✅ Boot on single core (core 0)
✅ Drop from EL2 to EL1
✅ UART output
✅ Exception level detection
✅ BSS clearing

## Planned Features

- [ ] Interrupt handling (GIC)
- [ ] Timer driver
- [ ] Keyboard/USB input
- [ ] Framebuffer (HDMI output)
- [ ] Multi-core support
- [ ] MMU (Memory Management Unit)
- [ ] Device tree parsing

## Resources

- [ARM Architecture Reference Manual (ARMv8)](https://developer.arm.com/documentation)
- [BCM2711 Peripherals Guide](https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf)
- [Raspberry Pi Bare Metal](https://github.com/bztsrc/raspi3-tutorial)
- [OSDev Wiki - Raspberry Pi](https://wiki.osdev.org/Raspberry_Pi)

## Differences Summary

| Feature           | x86 Version            | ARM Version                  |
|-------------------|------------------------|------------------------------|
| **Architecture**  | x86 (32-bit)           | ARMv8-A AArch64 (64-bit)     |
| **Boot**          | Custom 2-stage         | GPU bootloader               |
| **Console**       | VGA (0xB8000)          | UART (GPIO 14/15)            |
| **Memory**        | Segments (GDT)         | Flat (with MMU later)        |
| **Interrupts**    | 8259 PIC               | GIC-400                      |
| **I/O**           | Port I/O (IN/OUT)      | Memory-mapped                |
| **Privilege**     | Ring 0-3               | EL0-3                        |
| **Registers**     | EAX, EBX, etc. (8)     | X0-X30 (31)                  |

---

**Next Steps**: Run `make -f Makefile.arm run` to test in QEMU!
