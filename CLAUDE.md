# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

CLOS is a bare-metal x86 operating system kernel written from scratch. It features a **custom two-stage bootloader** (no GRUB dependency) that loads the kernel, switches to 32-bit protected mode, and transfers control to the kernel. The kernel currently implements basic framebuffer I/O for text display.

## Project Structure

```
clos/
├── boot/                   # Custom bootloader
│   ├── stage1.s           # Boot sector (512 bytes, loads stage 2)
│   └── stage2.s           # Second stage (A20, GDT, protected mode)
├── kernel/                 # Kernel code
│   ├── entry.s            # Kernel entry point (sets up stack)
│   └── kmain.c            # Kernel main function
├── drivers/                # Device drivers
│   ├── io.s               # Port I/O functions (outb, inb)
│   └── framebuffer.c      # VGA text mode driver
├── include/                # Header files
│   ├── io.h
│   └── framebuffer.h
├── build/                  # Build output (generated)
├── iso/                    # Legacy ISO structure (unused with custom bootloader)
├── Makefile               # Build system
├── link.ld                # Kernel linker script
├── CLAUDE.md              # This file
└── TODO                   # Development roadmap
```

## Build System

### Build Commands

```bash
# Build everything (bootloader + kernel + disk image)
make

# Clean all build artifacts
make clean

# Build and run in QEMU
make run

# Build and run with GDB debugging (QEMU waits for GDB)
make debug
```

### Build Process

The build creates a raw disk image (`clos.img`) with the following layout:

```
Sector 0:      Stage 1 bootloader (512 bytes)
Sectors 1-16:  Stage 2 bootloader (8KB)
Sectors 17+:   Kernel binary
```

**Build stages:**
1. **Bootloader:**
   - Stage 1 assembled with NASM (-f bin) → `build/stage1.bin`
   - Stage 2 assembled with NASM (-f bin) → `build/stage2.bin`

2. **Kernel:**
   - Assembly files (`.s`) → NASM (-f elf32) → object files
   - C files (`.c`) → GCC (freestanding, 32-bit) → object files
   - Link with custom script → `build/kernel.bin`

3. **Disk image:**
   - Create 1.44MB floppy image
   - Write stage 1 at sector 0
   - Write stage 2 at sector 1
   - Write kernel at sector 17

**Critical compiler flags:**
- `-m32`: 32-bit x86 target
- `-nostdlib -nostdinc -fno-builtin -nostartfiles -nodefaultlibs`: Freestanding environment
- `-fno-stack-protector`: No stack canaries (not available in kernel mode)
- `-Iinclude`: Include header directory

## Boot Process

### Stage 1 Bootloader (boot/stage1.s)

1. Loaded by BIOS at `0x7C00` in real mode (16-bit)
2. Sets up segment registers and stack
3. Loads stage 2 from disk (sectors 2-17) to `0x7E00` using BIOS INT 13h
4. Jumps to stage 2

### Stage 2 Bootloader (boot/stage2.s)

1. Enables A20 line (keyboard controller method) to access >1MB RAM
2. Loads kernel from disk to `0x10000` using BIOS INT 13h
3. Sets up GDT with flat code/data segments
4. Switches to 32-bit protected mode
5. Copies kernel from `0x10000` to `0x100000` (1MB)
6. Jumps to kernel entry point at `0x100000`

### Kernel Entry (kernel/entry.s)

1. Sets up 16KB kernel stack
2. Calls `kmain()` in C
3. Halts if kmain returns

### Kernel Main (kernel/kmain.c)

1. Initializes framebuffer driver
2. Displays welcome message
3. Enters infinite halt loop

## Memory Layout

From `link.ld`:
- **Kernel base:** `0x100000` (1MB)
- **Section alignment:** 4KB
- **Order:** `.text` → `.rodata` → `.data` → `.bss`

## Code Architecture

### Framebuffer Driver (drivers/framebuffer.c)

**VGA text mode:**
- Memory-mapped at `0xB8000`
- 80x25 character grid
- Each cell: 2 bytes (character + color attribute)
- Color format: `(bg << 4) | fg` (4-bit bg, 4-bit fg)

**Functions:**
- `fb_init()`: Clear screen and reset cursor
- `fb_clear()`: Fill screen with spaces
- `fb_write_cell()`: Write single character with color
- `fb_write_string()`: Write null-terminated string with newline support
- `fb_move_cursor()`: Update hardware cursor via ports 0x3D4/0x3D5

### I/O Driver (drivers/io.s)

**Port I/O functions:**
- `outb(port, data)`: Send byte to I/O port
- `inb(port)`: Read byte from I/O port

Required for hardware interaction (framebuffer cursor, future keyboard/timer drivers).

## Development Workflow

### Adding New C Code

1. Create source file in appropriate directory (`kernel/`, `drivers/`)
2. Create header in `include/` if needed
3. Add object file to Makefile (`KERNEL_OBJECTS` or `DRIVER_OBJECTS`)
4. No standard library available - implement everything from scratch

### Adding New Drivers

1. Create `drivers/driver_name.c` and `include/driver_name.h`
2. Use `outb()`/`inb()` for port I/O
3. Memory-mapped hardware can be accessed via pointers
4. Update Makefile dependencies

### Debugging

**QEMU monitor commands:**
- `info registers`: Show CPU registers
- `info mem`: Show memory mappings
- `x/10i $eip`: Disassemble 10 instructions at current EIP

**GDB debugging:**
```bash
make debug              # In terminal 1 (QEMU waits)
gdb build/kernel.bin    # In terminal 2
(gdb) target remote :1234
(gdb) break kmain
(gdb) continue
```

## Custom Bootloader vs GRUB

**Advantages of custom bootloader:**
- Complete control over boot process
- No multiboot dependency
- Smaller disk image
- Educational value

**What the bootloader handles:**
- Loading kernel from disk
- A20 line enablement
- GDT setup
- Protected mode switch
- Kernel relocation to 1MB

**What GRUB would provide but custom bootloader doesn't (yet):**
- Multiboot info structure (memory map, command line)
- BIOS/UEFI abstraction
- Filesystem parsing (loads from raw sectors instead)

## Common Patterns

**Hardware I/O:**
```c
outb(port, value);      // Write to port
value = inb(port);      // Read from port
```

**Memory-mapped I/O:**
```c
char *device = (char *)0xB8000;  // VGA framebuffer
device[0] = 'A';                 // Write directly
```

**Assembly-C interface:**
- Functions in `.s` files use `global` directive
- Declare in C headers with `void funcname(args);`
- 32-bit cdecl calling convention (args on stack, right-to-left)

## Next Steps

See `TODO` file for development roadmap. Priority features:
1. Serial port driver (debugging)
2. Interrupt handling (IDT)
3. Timer (PIT)
4. Keyboard driver
5. Memory management
