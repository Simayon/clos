#ifndef __PAGE_MEM_H__
#define __PAGE_MEM_H__

/**
 * @file mm.h
 * @brief Physical memory manager (bitmap-based page frame allocator)
 */

#include <types.h>

/**
 * @brief Set up the frame bitmap and reserve the kernel + bitmap frames
 * @param mem_size Total usable RAM in bytes
 */
void pmm_init(uint32_t mem_size);

/**
 * @brief Allocate one free physical page
 * @return Physical address of the page, or 0 if out of memory
 */
uint32_t pmm_alloc_page(void);

/**
 * @brief Free a previously allocated physical page
 * @param addr Physical address returned by pmm_alloc_page()
 */
void pmm_free_page(uint32_t addr);

/**
 * @brief Mark a frame as used in the bitmap
 * @param frame_num Frame index (physical address / page size)
 * @return 0 always
 */
int set_frame(uint32_t frame_num);

/**
 * @brief Mark a frame as free in the bitmap
 * @param frame_num Frame index (physical address / page size)
 * @return 0 always
 */
int clear_frame(uint32_t frame_num);

/**
 * @brief Check whether a frame is marked used
 * @param frame_num Frame index (physical address / page size)
 * @return 1 if used, 0 if free
 */
int test_frame(uint32_t frame_num);

/**
 * @brief Scan the bitmap for the first free frame
 * @return Frame index, or -1 if none free
 */
int find_free_frame();

/** @brief Total number of physical frames tracked by the bitmap */
uint32_t pmm_get_total_frames(void);

/** @brief Number of frames currently allocated */
uint32_t pmm_get_used_frames(void);

/** @brief Number of frames still free */
uint32_t pmm_get_free_frames(void);

#endif
