# CLOS - Unified Makefile for Multi-Architecture Support
# Supports: x86 (32-bit) and ARM (AArch64/Raspberry Pi 4B)
#
# Usage:
#   make ARCH=x86              # Build for x86
#   make ARCH=arm              # Build for ARM
#   make ARCH=x86 run          # Build and run x86 in QEMU
#   make ARCH=arm run          # Build and run ARM in QEMU
#   make clean                 # Clean all architectures
#   make help                  # Show this help

# Default architecture
ARCH ?= x86

# Build directory
BUILD_DIR = build/$(ARCH)

# Common directories
COMMON_INCLUDE = common/include
COMMON_KERNEL = common/kernel

# Architecture-specific paths
ARCH_DIR = arch/$(ARCH)
ARCH_BOOT = $(ARCH_DIR)/boot
ARCH_KERNEL = $(ARCH_DIR)/kernel
ARCH_DRIVERS = $(ARCH_DIR)/drivers
ARCH_MEMORY = $(ARCH_DIR)/memory
ARCH_LINK = $(ARCH_DIR)/link$(if $(filter arm,$(ARCH)),_arm,).ld

# Common source files (only string.c for now - shell.c is x86-specific)
COMMON_SOURCES = $(COMMON_KERNEL)/string.c
COMMON_OBJECTS = $(patsubst $(COMMON_KERNEL)/%.c,$(BUILD_DIR)/common_%.o,$(COMMON_SOURCES))

#==============================================================================
# Architecture-specific configuration
#==============================================================================

ifeq ($(ARCH),x86)
    # x86 32-bit configuration
    CC = gcc
    AS = nasm
    LD = ld
    OBJCOPY = objcopy

    CFLAGS = -m32 -g -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
             -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -I$(COMMON_INCLUDE)

    ASFLAGS_NASM = -f elf32
    ASFLAGS_BIN = -f bin

    LDFLAGS = -T $(ARCH_LINK) -melf_i386

    # x86 sources
    BOOT_SOURCES = $(ARCH_BOOT)/stage1.s $(ARCH_BOOT)/stage2.s
    KERNEL_ASM = $(ARCH_KERNEL)/entry.s $(ARCH_KERNEL)/idt_asm.s
    KERNEL_C = $(ARCH_KERNEL)/kmain.c $(ARCH_KERNEL)/idt.c
    MEMORY_C = $(ARCH_MEMORY)/pmm.c $(ARCH_MEMORY)/paging.c
    DRIVER_ASM = $(ARCH_DRIVERS)/io.s
    DRIVER_C = $(ARCH_DRIVERS)/framebuffer.c $(ARCH_DRIVERS)/keyboard.c

    # x86 objects
    BOOT1_BIN = $(BUILD_DIR)/stage1.bin
    BOOT2_BIN = $(BUILD_DIR)/stage2.bin
    KERNEL_ASM_OBJ = $(BUILD_DIR)/entry.o $(BUILD_DIR)/idt_asm.o
    KERNEL_C_OBJ = $(BUILD_DIR)/kmain.o $(BUILD_DIR)/idt.o
    DRIVER_ASM_OBJ = $(BUILD_DIR)/io.o
    DRIVER_C_OBJ = $(BUILD_DIR)/framebuffer.o $(BUILD_DIR)/keyboard.o
    MEMORY_C_OBJ = $(BUILD_DIR)/pmm.o $(BUILD_DIR)/paging.o

    # x86-specific common objects (includes shell)
    X86_COMMON_OBJ = $(BUILD_DIR)/common_shell.o

    ALL_OBJECTS = $(KERNEL_ASM_OBJ) $(KERNEL_C_OBJ) $(DRIVER_ASM_OBJ) \
                  $(DRIVER_C_OBJ) $(X86_COMMON_OBJ) $(COMMON_OBJECTS) \
                  $(MEMORY_C_OBJ)

    KERNEL_BIN = $(BUILD_DIR)/kernel.bin
    KERNEL_ELF = $(BUILD_DIR)/kernel.elf
    TARGET = clos_x86.img

    # QEMU command
    QEMU = qemu-system-i386
    QEMU_FLAGS = -drive file=$(TARGET),format=raw -monitor stdio

else ifeq ($(ARCH),arm)
    # ARM AArch64 configuration
    CROSS = aarch64-linux-gnu-
    CC = $(CROSS)gcc
    AS = $(CROSS)as
    LD = $(CROSS)ld
    OBJCOPY = $(CROSS)objcopy
    OBJDUMP = $(CROSS)objdump

    CFLAGS = -Wall -Wextra -Werror -O2 -ffreestanding -nostdinc -nostdlib \
             -mcpu=cortex-a53 -mtune=cortex-a53 -I$(COMMON_INCLUDE)

    LDFLAGS = -T $(ARCH_LINK) -nostdlib

    # ARM sources
    BOOT_SOURCES = $(ARCH_BOOT)/boot.S
    KERNEL_ASM = $(ARCH_KERNEL)/entry_arm.S
    KERNEL_C = $(ARCH_KERNEL)/kmain_arm.c
    DRIVER_C = $(ARCH_DRIVERS)/uart.c

    # ARM objects
    BOOT_OBJ = $(BUILD_DIR)/boot.o
    KERNEL_ASM_OBJ = $(BUILD_DIR)/entry_arm.o
    KERNEL_C_OBJ = $(BUILD_DIR)/kmain_arm.o
    DRIVER_C_OBJ = $(BUILD_DIR)/uart.o

    ALL_OBJECTS = $(BOOT_OBJ) $(KERNEL_ASM_OBJ) $(KERNEL_C_OBJ) \
                  $(DRIVER_C_OBJ) $(COMMON_OBJECTS)

    KERNEL_ELF = $(BUILD_DIR)/kernel8.elf
    TARGET = kernel8.img

    # QEMU command
    QEMU = qemu-system-aarch64
    QEMU_FLAGS = -M raspi3b -kernel $(TARGET) -serial vc

else
    $(error Unknown architecture: $(ARCH). Use ARCH=x86 or ARCH=arm)
endif

#==============================================================================
# Build rules
#==============================================================================

.PHONY: all clean run debug help check compile_commands.json

all: $(TARGET) compile_commands.json

help:
	@echo "CLOS Multi-Architecture Build System"
	@echo ""
	@echo "Usage:"
	@echo "  make ARCH=x86              Build for x86 (default)"
	@echo "  make ARCH=arm              Build for ARM (Raspberry Pi 4B)"
	@echo "  make ARCH=x86 run          Build and run x86 in QEMU"
	@echo "  make ARCH=arm run          Build and run ARM in QEMU"
	@echo "  make compile_commands.json Generate LSP compilation database"
	@echo "  make clean                 Clean all build artifacts"
	@echo "  make help                  Show this help"
	@echo ""
	@echo "Current configuration:"
	@echo "  ARCH = $(ARCH)"
	@echo "  BUILD_DIR = $(BUILD_DIR)"
	@echo "  TARGET = $(TARGET)"

# Generate compile_commands.json for LSP/clangd
compile_commands.json:
	@echo "Generating compile_commands.json for $(ARCH)..."
	@echo '[' > compile_commands.json
	@first=true; \
	for file in $(KERNEL_C) $(DRIVER_C) $(COMMON_SOURCES); do \
		if [ "$$first" = true ]; then \
			first=false; \
		else \
			echo ',' >> compile_commands.json; \
		fi; \
		echo '  {' >> compile_commands.json; \
		echo "    \"directory\": \"$$(pwd)\"," >> compile_commands.json; \
		echo "    \"command\": \"$(CC) $(CFLAGS) -c $$file\"," >> compile_commands.json; \
		echo "    \"file\": \"$$(pwd)/$$file\"" >> compile_commands.json; \
		echo -n '  }' >> compile_commands.json; \
	done
	@echo '' >> compile_commands.json
	@echo ']' >> compile_commands.json
	@echo "✓ compile_commands.json generated"

#==============================================================================
# x86-specific rules
#==============================================================================

ifeq ($(ARCH),x86)

$(TARGET): $(BOOT1_BIN) $(BOOT2_BIN) $(KERNEL_BIN)
	@echo "Creating x86 disk image..."
	dd if=/dev/zero of=$(TARGET) bs=512 count=2880 2>/dev/null
	dd if=$(BOOT1_BIN) of=$(TARGET) conv=notrunc bs=512 seek=0 count=1 2>/dev/null
	dd if=$(BOOT2_BIN) of=$(TARGET) conv=notrunc bs=512 seek=1 count=16 2>/dev/null
	dd if=$(KERNEL_BIN) of=$(TARGET) conv=notrunc bs=512 seek=17 2>/dev/null
	@echo "✓ Disk image created: $(TARGET)"

$(KERNEL_BIN): $(KERNEL_ELF)
	@echo "Converting ELF to flat binary..."
	$(OBJCOPY) -O binary $< $@

$(KERNEL_ELF): $(ALL_OBJECTS) | $(BUILD_DIR)
	@echo "Linking x86 kernel..."
	$(LD) $(LDFLAGS) $(ALL_OBJECTS) -o $@

$(BOOT1_BIN): $(ARCH_BOOT)/stage1.s | $(BUILD_DIR)
	@echo "Assembling stage 1 bootloader..."
	$(AS) $(ASFLAGS_BIN) $< -o $@

$(BOOT2_BIN): $(ARCH_BOOT)/stage2.s | $(BUILD_DIR)
	@echo "Assembling stage 2 bootloader..."
	$(AS) $(ASFLAGS_BIN) $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_KERNEL)/%.s | $(BUILD_DIR)
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS_NASM) $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_KERNEL)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_DRIVERS)/%.s | $(BUILD_DIR)
	@echo "Assembling $<..."
	$(AS) $(ASFLAGS_NASM) $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_DRIVERS)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_MEMORY)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

endif

#==============================================================================
# ARM-specific rules
#==============================================================================

ifeq ($(ARCH),arm)

$(TARGET): $(KERNEL_ELF)
	@echo "Creating ARM kernel image..."
	$(OBJCOPY) -O binary $< $@
	@echo "✓ Kernel image created: $(TARGET)"
	@ls -lh $(TARGET)
	@$(OBJDUMP) -d $(KERNEL_ELF) > $(BUILD_DIR)/kernel8.asm

$(KERNEL_ELF): $(ALL_OBJECTS) | $(BUILD_DIR)
	@echo "Linking ARM kernel..."
	$(LD) $(LDFLAGS) $(ALL_OBJECTS) -o $@

$(BUILD_DIR)/boot.o: $(ARCH_BOOT)/boot.S | $(BUILD_DIR)
	@echo "Assembling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_KERNEL)/%.S | $(BUILD_DIR)
	@echo "Assembling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_KERNEL)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ARCH_DRIVERS)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

endif

#==============================================================================
# Common rules
#==============================================================================

$(BUILD_DIR)/common_%.o: $(COMMON_KERNEL)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

run: $(TARGET)
	@echo "Running $(ARCH) in QEMU..."
	$(QEMU) $(QEMU_FLAGS)

debug: $(TARGET)
	@echo "Starting QEMU with GDB server (port 1234)..."
	$(QEMU) $(QEMU_FLAGS) -s -S

clean:
	@echo "Cleaning build artifacts..."
	rm -rf build/ *.img kernel8.img *.elf compile_commands.json
	@echo "✓ Clean complete"

check:
	@echo "Checking build environment for $(ARCH)..."
	@which $(CC) || echo "ERROR: $(CC) not found"
	@which $(LD) || echo "ERROR: $(LD) not found"
	@which $(QEMU) || echo "ERROR: $(QEMU) not found"
	@echo "✓ Environment check complete"
