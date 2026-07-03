// AArch64 Boot Code for Raspberry Pi 4B
// The GPU bootloader loads kernel8.img at 0x80000 and starts all 4 cores
// We need to:
// 1. Halt cores 1-3 (keep only core 0 running)
// 2. Setup stack
// 3. Clear BSS
// 4. Jump to kernel main

.section ".text.boot"

.global _start

_start:
    // Read CPU ID from MPIDR_EL1 register
    mrs     x0, mpidr_el1
    and     x0, x0, #3          // Get CPU ID (bits 0-1)
    cbz     x0, core0_init      // If CPU 0, continue; else hang

    // Cores 1-3: Infinite loop (halt)
core_hang:
    wfe                         // Wait For Event (low power)
    b       core_hang

core0_init:
    // Set up exception level (we should be in EL2 on RPi4)
    // Drop to EL1 (kernel mode)

    // Configure EL1 for AArch64
    mov     x0, #(1 << 31)      // EL1 uses AArch64
    msr     hcr_el2, x0

    // Configure SPSR_EL2 for EL1h mode (using SP_EL1)
    mov     x0, #0x3c5          // EL1h mode, disable interrupts
    msr     spsr_el2, x0

    // Set EL1 entry point
    adr     x0, el1_entry
    msr     elr_el2, x0

    eret                        // Return to EL1

el1_entry:
    // Now in EL1 (kernel mode)

    // Set up stack pointer
    // Stack grows downward from 0x80000
    ldr     x0, =_start
    mov     sp, x0

    // Clear BSS section
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end

clear_bss:
    cmp     x0, x1
    b.ge    clear_bss_done
    str     xzr, [x0], #8       // Store zero, increment by 8
    b       clear_bss

clear_bss_done:
    // Jump to kernel main (C code)
    bl      kmain

    // If kmain returns, hang
hang:
    wfe
    b       hang
