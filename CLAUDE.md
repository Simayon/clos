# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a bare-metal x86 operating system kernel (CLOS) written from scratch. It boots via GRUB using multiboot specification and runs in 32-bit protected mode. The kernel currently implements basic framebuffer I/O and stack management.

## Build System

### Build Commands

```bash
# Build the kernel ELF
make

# Create bootable ISO image
make clos.iso

# Build and run in QEMU emulator
make run

# Clean build artifacts
make clean
```

### Build Architecture

The build process follows this flow:
1. **Assembly files** (`*.s`) → NASM → object files (`*.o`)
2. **C files** (`*.c`) → GCC with freestanding flags → object files (`*.o`)
3. **Linking** → Custom linker script (`link.ld`) → `kernel.elf`
4. **ISO creation** → Copy kernel to `iso/boot/` → genisoimage → `clos.iso`

**Critical build flags:**
- `-m32`: 32-bit x86 target
- `-nostdlib -nostdinc -fno-builtin -nostartfiles -nodefaultlibs`: Freestanding environment (no C standard library)
- `-fno-stack-protector`: No stack canaries (not available in kernel mode)
- Linker script (`link.ld`): Loads kernel at `0x0010000` with 4KB-aligned sections

## Code Architecture

### Boot Process

1. **loader.s**: Entry point with multiboot header
   - Sets up 4KB kernel stack (`kernel_stack`)
   - ESP points to `kernel_stack + KERNEL_STACK_SIZE`
   - Calls into C code (`sum_of_three` in `init.c`)
   - Infinite loop after initialization

2. **init.c**: Main kernel initialization
   - Currently contains test function `sum_of_three`
   - Demonstrates framebuffer I/O integration

### I/O Subsystem

**Assembly-C interface** (`io.s` + `io.h`):
- `outb()`: Assembly function for port I/O (required for hardware access)
- Called from C code to interact with VGA framebuffer controller

**Framebuffer** (`init.c`):
- Memory-mapped at `0x000B8000` (VGA text mode)
- Current pointer offset: `0x000B8010` (fb variable)
- `fb_write_cell()`: Writes character + color attributes
- `fb_move_cursor()`: Controls hardware cursor via ports 0x3D4/0x3D5

### Memory Layout

From `link.ld`:
- Kernel base: `0x0010000` (64KB)
- Section alignment: 4KB (0x1000)
- Order: `.text` → `.rodata` → `.data` → `.bss`

## Development Workflow

### Running the Kernel

```bash
make run
```

This builds `clos.iso` and launches QEMU with:
- 32-bit x86 emulation
- ISO as CD-ROM
- Monitor interface on stdio (for debugging commands)

### Debugging

The build includes debug symbols (`-g` flag in both NASM and GCC). You can attach GDB to QEMU for source-level debugging.

### Common Patterns

**Adding new C code:**
1. Add source file (e.g., `newfile.c`)
2. Add `newfile.o` to `OBJECTS` in Makefile
3. Include headers as needed (no standard library headers available)

**Hardware I/O:**
- Always use `outb()` from `io.s` for port I/O
- Define port constants in relevant C file
- VGA framebuffer is directly memory-mapped

**Assembly-C integration:**
- Use `extern` in assembly, declare in C header
- Stack-based calling convention (cdecl)
- 32-bit registers only
