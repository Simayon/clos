/**
 * @file paging.c
 * @brief x86 32-bit virtual memory: page directory/table management,
 *        identity mapping, and enabling paging via CR0/CR3.
 */

#include "paging.h"
#include "mm.h"

#define PAGE_SIZE       4096
#define ENTRIES_PER_DIR 1024
#define IDENTITY_MAP_END 0x400000  // Identity-map the first 4MB (kernel + PMM bitmap + early page tables)

static page_directory_t *current_directory = 0;

static inline void invlpg(uint32_t addr) {
    __asm__ __volatile__("invlpg (%0)" :: "r"(addr) : "memory");
}

/**
 * @brief Look up (or, if create is set, allocate and zero) the page table
 *        for a directory index
 * @return The page table, or NULL if absent and create is 0, or on OOM
 */
static pte_t *get_page_table(page_directory_t *dir, uint32_t dir_index, int create) {
    if (dir->entries[dir_index].present) {
        return (pte_t *)(dir->entries[dir_index].frame << 12);
    }

    if (!create) return 0;

    uint32_t table_addr = pmm_alloc_page();
    if (!table_addr) return 0;

    pte_t *table = (pte_t *)table_addr;
    for (int i = 0; i < ENTRIES_PER_DIR; ++i) {
        *(uint32_t *)&table[i] = 0;
    }

    dir->entries[dir_index].present = 1;
    dir->entries[dir_index].rw = 1;
    dir->entries[dir_index].user = 0;
    dir->entries[dir_index].frame = table_addr >> 12;

    return table;
}

void vmm_map_page(uint32_t virtual_addr, uint32_t physical_addr, uint32_t flags) {
    uint32_t dir_index = virtual_addr >> 22;
    uint32_t table_index = (virtual_addr >> 12) & 0x3FF;

    pte_t *table = get_page_table(current_directory, dir_index, 1);
    if (!table) return;

    pte_t *entry = &table[table_index];
    *(uint32_t *)entry = 0;
    entry->present = (flags & VMM_PRESENT) ? 1 : 0;
    entry->rw      = (flags & VMM_WRITABLE) ? 1 : 0;
    entry->user    = (flags & VMM_USER) ? 1 : 0;
    entry->frame   = physical_addr >> 12;

    invlpg(virtual_addr);
}

void vmm_unmap_page(uint32_t virtual_addr) {
    uint32_t dir_index = virtual_addr >> 22;
    uint32_t table_index = (virtual_addr >> 12) & 0x3FF;

    pte_t *table = get_page_table(current_directory, dir_index, 0);
    if (!table) return;

    *(uint32_t *)&table[table_index] = 0;
    invlpg(virtual_addr);
}

uint32_t vmm_get_physical_addr(uint32_t virtual_addr) {
    uint32_t dir_index = virtual_addr >> 22;
    uint32_t table_index = (virtual_addr >> 12) & 0x3FF;
    uint32_t offset = virtual_addr & 0xFFF;

    pte_t *table = get_page_table(current_directory, dir_index, 0);
    if (!table || !table[table_index].present) return 0;

    return (table[table_index].frame << 12) | offset;
}

void vmm_switch_directory(page_directory_t *dir) {
    current_directory = dir;
    __asm__ __volatile__("mov %0, %%cr3" :: "r"(dir) : "memory");
}

/** @brief Set the CR0 PG bit to turn on paging */
static void enable_paging(void) {
    uint32_t cr0;
    __asm__ __volatile__("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000; // PG bit
    __asm__ __volatile__("mov %0, %%cr0" :: "r"(cr0));
}

void vmm_init(void) {
    uint32_t pd_addr = pmm_alloc_page();
    page_directory_t *page_directory = (page_directory_t *)pd_addr;

    for (int i = 0; i < ENTRIES_PER_DIR; ++i) {
        *(uint32_t *)&page_directory->entries[i] = 0;
    }

    current_directory = page_directory;

    // Identity-map the low memory the kernel is already running in, since
    // execution must not fault the instant paging turns on.
    for (uint32_t addr = 0; addr < IDENTITY_MAP_END; addr += PAGE_SIZE) {
        vmm_map_page(addr, addr, VMM_PRESENT | VMM_WRITABLE);
    }

    vmm_switch_directory(page_directory);
    enable_paging();
}
