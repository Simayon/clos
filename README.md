# CLOS - Custom Lightweight Operating System

A bare-metal operating system kernel supporting multiple architectures:
- **x86** (32-bit) - PC/QEMU with custom bootloader
- **ARM** (AArch64) - Raspberry Pi 4B

## Quick Start

```bash
# Build for x86 (default)
make

# Build for ARM
make ARCH=arm

# Run in QEMU
make run              # x86
make ARCH=arm run     # ARM

# Get help
make help
```

## What You Should See

When you run the OS, you should see:

```
CLOS Stage 1...
Loading Stage 2...
Stage 2 loaded
Enabling A20...
Loading kernel...
Kernel loaded OK
Entering protected mode...
Protected mode active. Starting kernel...
```

Then the screen should clear and show:

```
CLOS Operating System v0.1
==========================

Kernel loaded successfully!
Custom bootloader: OK
Protected mode: ACTIVE
Framebuffer: INITIALIZED

Welcome to CLOS!
```

## Troubleshooting

### "Disk read error!" at Stage 1
- The bootloader couldn't read Stage 2 from disk
- Try rebuilding: `./build.sh`

### "Kernel load error!" at Stage 2
- The bootloader couldn't read the kernel from disk
- Check that `clos.img` exists and is complete

### Hangs at "Loading kernel..."
- This means the kernel read is failing silently
- Added debug: should now see "Kernel loaded OK" if successful
- If still hanging, the BIOS disk read might be timing out

### No output after "Entering protected mode..."
- Protected mode switch successful but kernel isn't executing
- Could be kernel memory copy issue or wrong entry point
- Should see "Protected mode active. Starting kernel..." in top-left

### Black screen / no output
- Framebuffer might not be initialized correctly
- Try running with: `./run.sh monitor` to see QEMU output

## Project Structure

```
clos/
├── arch/              # Architecture-specific code
│   ├── x86/
│   │   ├── boot/      # Two-stage bootloader
│   │   ├── kernel/    # x86 kernel code (entry, IDT, kmain)
│   │   └── drivers/   # VGA framebuffer, keyboard, I/O ports
│   └── arm/
│       ├── boot/      # ARM boot code (GPU→EL1 transition)
│       ├── kernel/    # ARM kernel code (entry, kmain)
│       └── drivers/   # UART serial driver
├── common/            # Shared code
│   ├── kernel/        # String functions, shell (future)
│   └── include/       # Header files for all architectures
├── build/             # Build output (arch-specific subdirs)
│   ├── x86/
│   └── arm/
└── Makefile           # Unified build system
```

## Architecture Features

### x86
✅ Custom two-stage bootloader (no GRUB)
✅ Protected mode transition
✅ VGA text mode display (0xB8000)
✅ PS/2 keyboard driver
✅ Interrupt handling (IDT + 8259 PIC)
✅ Interactive shell

### ARM (Raspberry Pi 4B)
✅ GPU bootloader support
✅ Exception Level transitions (EL2→EL1)
✅ UART serial output (Mini UART)
✅ Multi-core aware (runs on core 0)
✅ BCM2711 peripheral access

## Building

### Prerequisites

**For x86:**
```bash
sudo apt install build-essential nasm qemu-system-x86
```

**For ARM:**
```bash
sudo apt install gcc-aarch64-linux-gnu qemu-system-arm
```

### Build Commands

```bash
# Build for x86 (default)
make            # or make ARCH=x86

# Build for ARM
make ARCH=arm

# Clean all builds
make clean

# Check environment
make check ARCH=x86
make check ARCH=arm
```

## Development

See `CLAUDE.md` for detailed development documentation.
See `README_ARM.md` for ARM-specific details.
See `TODO` for roadmap.
