/**
 * @file pmm.c
 * @brief Physical memory manager (bitmap-based page frame allocator)
 */

#include "mm.h"

#define PAGE_SIZE_BYTES 4096

extern uint32_t kernel_start;
extern uint32_t kernel_end;

static uint32_t *bitmap;
static uint32_t total_frames;
static uint32_t used_frames;
static uint32_t bitmap_page_size;

int set_frame(uint32_t frame_num) {
    uint32_t idx = frame_num / 32;
    uint32_t offset = frame_num % 32;
    bitmap[idx] |= (1 << offset);
    return 0;
}

int clear_frame(uint32_t frame_num) {
    uint32_t idx = frame_num /32;
    uint32_t offset = frame_num % 32;
    bitmap[idx] &= ~(1 << offset);
    return 0;
}

int test_frame(uint32_t frame_num) {
    uint32_t idx = frame_num /32;
    uint32_t offset = frame_num % 32;
    return bitmap[idx] & (1 << offset) ? 1: 0;
}

int find_free_frame() {
    for( uint32_t i = 0; i < total_frames; i++) {
        if(!test_frame(i)) {
            return i;
        }
    }
    return -1;
}

void pmm_init(uint32_t mem_size) {
    bitmap = (uint32_t *)&kernel_end;
    total_frames = mem_size / PAGE_SIZE_BYTES;
    bitmap_page_size = total_frames / 32;
    if (total_frames % 32)
        bitmap_page_size++;

    for (unsigned int i = 0; i < bitmap_page_size; ++i) {
        bitmap[i] = 0;
    }

    // frames 0 to 255 are reserved
    for (unsigned int i = 0; i < 256; ++i) {
        set_frame(i);
    }
    used_frames = 256;

    uint32_t kernel_size = (uint32_t)&kernel_end - (uint32_t)&kernel_start;
    uint32_t kernel_frames = kernel_size / PAGE_SIZE_BYTES;
    for (unsigned int i = 0; i < kernel_frames; ++i) {
        set_frame(i + 256);
    }
    used_frames += kernel_frames;

    uint32_t bitmap_bytes = bitmap_page_size * 4;
    uint32_t bitmap_frames = bitmap_bytes / 4096;
    if (bitmap_bytes % 4096) bitmap_frames++;

    // Bitmap starts right after kernel
    uint32_t bitmap_start_frame = 256 + kernel_frames;
    for (uint32_t i = 0; i < bitmap_frames; i++) {
        set_frame(bitmap_start_frame + i);
    }
    used_frames += bitmap_frames;
}

uint32_t pmm_alloc_page(void) {

    int free_frame = find_free_frame();
    if(free_frame == -1)
        return 0;

    set_frame(free_frame);
    used_frames++;

    return free_frame * PAGE_SIZE_BYTES;

}

void pmm_free_page(uint32_t addr) {
    uint32_t frame = addr / PAGE_SIZE_BYTES;

    // Safety check: don't free frame 0-255 (reserved)
    if (frame < 256) return;

    // Safety check: don't free already-free frames
    if (!test_frame(frame)) return;

    clear_frame(frame);
    used_frames--;

}

// Getter functions for PMM statistics
  uint32_t pmm_get_total_frames(void) {
      return total_frames;
  }

  uint32_t pmm_get_used_frames(void) {
      return used_frames;
  }

  uint32_t pmm_get_free_frames(void) {
      return total_frames - used_frames;
  }
