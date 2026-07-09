#ifndef __PAGING_H__
#define __PAGING_H__

/**
 * @file paging.h
 * @brief x86 32-bit virtual memory: page directory/table layout and the
 *        vmm_* API for mapping virtual addresses to physical frames.
 */

#include "types.h"

// Page Allocation Flags
#define VMM_PRESENT    0x01
#define VMM_WRITABLE   0x02
#define VMM_USER       0x04

/** @brief x86 page directory/table entry (same layout for both) */
typedef struct {
    uint32_t present    : 1;   // Page present in memory
    uint32_t rw         : 1;   // Read/write permission
    uint32_t user       : 1;   // User/supervisor mode
    uint32_t pwt        : 1;   // Page write-through
    uint32_t pcd        : 1;   // Page cache disabled
    uint32_t accessed   : 1;   // Has been accessed
    uint32_t zero       : 1;   // Reserved (0)
    uint32_t page_size  : 1;   // Page size (0=4KB, 1=4MB)
    uint32_t ignored    : 1;   // Ignored
    uint32_t available  : 3;   // Available for OS use
    uint32_t frame      : 20;  // Physical frame address (shifted right 12 bits)
} __attribute__((packed)) pde_t;

typedef pde_t pte_t;

/** @brief A page directory: 1024 entries, each pointing at a page table */
typedef struct {
    pde_t entries[1024];
} page_directory_t ;

/**
 * @brief Allocate a page directory, identity-map low memory, and enable
 *        paging (CR0/CR3). Must run after pmm_init().
 */
void vmm_init(void);

/**
 * @brief Map a virtual page to a physical frame in the current directory
 * @param virtual_addr Page-aligned virtual address
 * @param physical_addr Page-aligned physical address
 * @param flags Bitwise OR of VMM_PRESENT / VMM_WRITABLE / VMM_USER
 */
void vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags);

/**
 * @brief Remove a virtual page's mapping in the current directory
 * @param virtual_addr Page-aligned virtual address
 */
void vmm_unmap_page(uint32_t virtual_addr);

/**
 * @brief Resolve a virtual address to its mapped physical address
 * @param virtual_addr Virtual address (any byte offset within the page)
 * @return Physical address, or 0 if unmapped
 */
uint32_t vmm_get_physical_addr(uint32_t virtual_addr);

/**
 * @brief Switch the active page directory (loads CR3)
 * @param dir Page directory to switch to
 */
void vmm_switch_directory(page_directory_t *dir);

#endif
