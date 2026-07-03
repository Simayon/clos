#ifndef ARCH_H
#define ARCH_H

/**
 * @file arch.h
 * @brief Architecture-specific abstractions
 *
 * This file provides architecture-independent macros for common operations
 * that have different implementations across architectures.
 */

// CPU idle/wait instruction
#if defined(__i386__) || defined(__x86_64__)
    // x86: Halt until next interrupt
    #define CPU_WAIT() __asm__ __volatile__("hlt")
#elif defined(__aarch64__) || defined(__ARM_ARCH)
    // ARM: Wait for event (low power)
    #define CPU_WAIT() __asm__ __volatile__("wfe")
#else
    #error "Unsupported architecture"
#endif

// No operation (delay)
#define CPU_NOP() __asm__ __volatile__("nop")

// Memory barrier
#if defined(__i386__) || defined(__x86_64__)
    #define MEM_BARRIER() __asm__ __volatile__("" ::: "memory")
#elif defined(__aarch64__) || defined(__ARM_ARCH)
    #define MEM_BARRIER() __asm__ __volatile__("dmb sy" ::: "memory")
#else
    #error "Unsupported architecture"
#endif

#endif /* ARCH_H */
