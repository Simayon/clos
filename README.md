# CLOS - Custom Operating System

A bare-metal x86 operating system kernel with a custom two-stage bootloader.

## Quick Start

```bash
# Build the OS
./build.sh

# Run in QEMU
./run.sh

# Or use make
make run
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
boot/       - Two-stage bootloader (stage1.s, stage2.s)
kernel/     - Kernel entry and main function
drivers/    - I/O and framebuffer drivers
include/    - Header files
build/      - Build artifacts (generated)
```

## Build Details

- **Stage 1**: 512 bytes (boot sector)
- **Stage 2**: ~8KB (16 sectors)
- **Kernel**: ~16KB (32 sectors)
- **Total disk image**: 1.44MB floppy format

## Development

See `CLAUDE.md` for detailed development documentation and `TODO` for roadmap.
