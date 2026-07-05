#ifndef __PAGE_MEM_H__
#define __PAGE_MEM_H__

#include <types.h>

void paging_init();

void pmm_init(uint32_t mem_size);
uint32_t pmm_alloc_page(void);
void pmm_free_page(uint32_t addr);

int set_frame(uint32_t frame_num);
int clear_frame(uint32_t frame_num);
int test_frame(uint32_t frame_num);
int find_free_frame();

// Getter functions for PMM statistics
uint32_t pmm_get_total_frames(void);
uint32_t pmm_get_used_frames(void);
uint32_t pmm_get_free_frames(void);

#endif
