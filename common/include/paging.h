#ifndef __PAGING_H__
#define __PAGING_H__

#include "types.h"

// Page Allocation Flags
#define VMM_PRESENT    0x01
#define VMM_WRITABLE   0x02
#define VMM_USER       0x04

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

typedef struct {
    pde_t entries[1024];
} page_directory_t ;

void vmm_init(void);
void vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags);
void vmm_unmap_page(uint32_t virtual_addr);
uint32_t vmm_get_physical_addr(uint32_t virtual_addr);
void vmm_switch_directory(page_directory_t *dir);

#endif
