#!/bin/bash
# CLOS Build Script
# Builds the bootloader and kernel

set -e  # Exit on error

echo "======================================"
echo "  CLOS Build Script"
echo "======================================"
echo ""

# Clean previous build
echo "[1/2] Cleaning previous build..."
make clean

echo ""
echo "[2/2] Building bootloader and kernel..."
make

echo ""
echo "======================================"
echo "  Build Complete!"
echo "======================================"
echo ""
echo "Disk image: clos.img"
echo ""
echo "To run: ./run.sh"
echo "To debug: ./run.sh debug"
