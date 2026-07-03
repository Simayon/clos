# CLOS Makefile - Build bootloader and kernel

# Tools
AS = nasm
CC = gcc
LD = ld

# Flags
ASFLAGS = -f elf32
CFLAGS = -m32 -g -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c -Iinclude
LDFLAGS = -T link.ld -melf_i386

# Build directories
BUILD = build

# Bootloader
BOOT_STAGE1 = boot/stage1.s
BOOT_STAGE2 = boot/stage2.s

# Kernel sources
KERNEL_SOURCES = kernel/entry.s kernel/kmain.c kernel/string.c kernel/idt.c kernel/idt_asm.s kernel/shell.c
DRIVER_SOURCES = drivers/io.s drivers/framebuffer.c drivers/keyboard.c

# Object files
KERNEL_OBJECTS = $(BUILD)/entry.o $(BUILD)/kmain.o $(BUILD)/string.o $(BUILD)/idt.o $(BUILD)/idt_asm.o $(BUILD)/shell.o
DRIVER_OBJECTS = $(BUILD)/io.o $(BUILD)/framebuffer.o $(BUILD)/keyboard.o
ALL_OBJECTS = $(KERNEL_OBJECTS) $(DRIVER_OBJECTS)

# Output files
KERNEL_BIN = $(BUILD)/kernel.bin
DISK_IMG = clos.img

.PHONY: all clean run debug code-lsp

all: $(DISK_IMG)

# Build disk image with bootloader and kernel
$(DISK_IMG): $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(KERNEL_BIN)
	@echo "Creating disk image..."
	dd if=/dev/zero of=$(DISK_IMG) bs=512 count=2880 2>/dev/null
	dd if=$(BUILD)/stage1.bin of=$(DISK_IMG) conv=notrunc bs=512 seek=0 count=1 2>/dev/null
	dd if=$(BUILD)/stage2.bin of=$(DISK_IMG) conv=notrunc bs=512 seek=1 count=16 2>/dev/null
	dd if=$(KERNEL_BIN) of=$(DISK_IMG) conv=notrunc bs=512 seek=17 2>/dev/null
	@echo "Disk image created: $(DISK_IMG)"

# Build kernel binary
$(KERNEL_BIN): $(ALL_OBJECTS)
	@echo "Linking kernel..."
	$(LD) $(LDFLAGS) $(ALL_OBJECTS) -o $(BUILD)/kernel.elf
	@echo "Converting to flat binary..."
	objcopy -O binary $(BUILD)/kernel.elf $@

# Build stage 1 bootloader (16-bit binary)
$(BUILD)/stage1.bin: $(BOOT_STAGE1) | $(BUILD)
	@echo "Assembling stage 1 bootloader..."
	$(AS) -f bin $(BOOT_STAGE1) -o $@

# Build stage 2 bootloader (16-bit binary)
$(BUILD)/stage2.bin: $(BOOT_STAGE2) | $(BUILD)
	@echo "Assembling stage 2 bootloader..."
	$(AS) -f bin $(BOOT_STAGE2) -o $@

# Kernel assembly files
$(BUILD)/entry.o: kernel/entry.s | $(BUILD)
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD)/idt_asm.o: kernel/idt_asm.s | $(BUILD)
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS) $< -o $@

# Driver assembly files
$(BUILD)/io.o: drivers/io.s | $(BUILD)
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS) $< -o $@

# Kernel C files
$(BUILD)/kmain.o: kernel/kmain.c | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/string.o: kernel/string.c include/string.h | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/idt.o: kernel/idt.c include/idt.h | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/shell.o: kernel/shell.c include/shell.h | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

# Driver C files
$(BUILD)/framebuffer.o: drivers/framebuffer.c include/framebuffer.h include/io.h | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/keyboard.o: drivers/keyboard.c include/keyboard.h include/io.h include/idt.h | $(BUILD)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) $< -o $@

# Create build directory
$(BUILD):
	mkdir -p $(BUILD)

# Run in QEMU
run: $(DISK_IMG)
	qemu-system-i386 -drive file=$(DISK_IMG),format=raw -monitor stdio

# Debug with QEMU (wait for GDB)
debug: $(DISK_IMG)
	qemu-system-i386 -drive file=$(DISK_IMG),format=raw -s -S

# Clean build artifacts
clean:
	rm -rf $(BUILD) $(DISK_IMG)
	@echo "Cleaned build artifacts"

# Generate compile_commands.json for LSP (clangd, etc.)
code-lsp:
	@echo "Generating compile_commands.json for LSP..."
	@echo '[' > compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) kernel/kmain.c -o build/kmain.o",' >> compile_commands.json
	@echo '    "file": "kernel/kmain.c"' >> compile_commands.json
	@echo '  },' >> compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) kernel/string.c -o build/string.o",' >> compile_commands.json
	@echo '    "file": "kernel/string.c"' >> compile_commands.json
	@echo '  },' >> compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) kernel/idt.c -o build/idt.o",' >> compile_commands.json
	@echo '    "file": "kernel/idt.c"' >> compile_commands.json
	@echo '  },' >> compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) kernel/shell.c -o build/shell.o",' >> compile_commands.json
	@echo '    "file": "kernel/shell.c"' >> compile_commands.json
	@echo '  },' >> compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) drivers/framebuffer.c -o build/framebuffer.o",' >> compile_commands.json
	@echo '    "file": "drivers/framebuffer.c"' >> compile_commands.json
	@echo '  },' >> compile_commands.json
	@echo '  {' >> compile_commands.json
	@echo '    "directory": "$(shell pwd)",' >> compile_commands.json
	@echo '    "command": "$(CC) $(CFLAGS) drivers/keyboard.c -o build/keyboard.o",' >> compile_commands.json
	@echo '    "file": "drivers/keyboard.c"' >> compile_commands.json
	@echo '  }' >> compile_commands.json
	@echo ']' >> compile_commands.json
	@echo "Created compile_commands.json"
