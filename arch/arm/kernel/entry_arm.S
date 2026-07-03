// ARM AArch64 Kernel Entry Point
// This file provides low-level ARM-specific kernel functions

.global _start
.global _get_el

.section ".text"

// Get current exception level
_get_el:
    mrs     x0, CurrentEL
    lsr     x0, x0, #2          // Shift right to get EL value
    ret

// Hang function
.global hang
hang:
    wfe
    b       hang
