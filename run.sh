#!/bin/bash
# CLOS Run Script
# Runs the OS in QEMU

set -e  # Exit on error

DISK_IMG="clos.img"

# Check if disk image exists
if [ ! -f "$DISK_IMG" ]; then
    echo "Error: $DISK_IMG not found!"
    echo "Run ./build.sh first to build the OS."
    exit 1
fi

# Check for debug flag
if [ "$1" == "debug" ]; then
    echo "======================================"
    echo "  CLOS - Debug Mode"
    echo "======================================"
    echo ""
    echo "QEMU is waiting for GDB connection on port 1234"
    echo ""
    echo "In another terminal, run:"
    echo "  gdb build/kernel.bin"
    echo "  (gdb) target remote :1234"
    echo "  (gdb) break kmain"
    echo "  (gdb) continue"
    echo ""
    echo "======================================"
    echo ""
    qemu-system-i386 -drive file=$DISK_IMG,format=raw -s -S
elif [ "$1" == "monitor" ]; then
    echo "======================================"
    echo "  CLOS - Monitor Mode"
    echo "======================================"
    echo ""
    echo "QEMU monitor available on stdio"
    echo "Useful commands:"
    echo "  info registers - Show CPU state"
    echo "  info mem       - Show memory mappings"
    echo "  x/10i \$eip     - Disassemble at EIP"
    echo ""
    echo "======================================"
    echo ""
    qemu-system-i386 -drive file=$DISK_IMG,format=raw -monitor stdio
else
    echo "======================================"
    echo "  CLOS Operating System"
    echo "======================================"
    echo ""
    echo "Booting from $DISK_IMG..."
    echo ""
    echo "Usage:"
    echo "  ./run.sh         - Normal run"
    echo "  ./run.sh monitor - Run with QEMU monitor"
    echo "  ./run.sh debug   - Run in debug mode (wait for GDB)"
    echo ""
    echo "======================================"
    echo ""
    qemu-system-i386 -drive file=$DISK_IMG,format=raw
fi
