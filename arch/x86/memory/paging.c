#include "paging.h"
#include "mm.h"

#define RAM_SIZE 128000000
void vmm_init(void) {
    uint32_t pd_addr = pmm_alloc_page();
    page_directory_t *page_directory = (page_directory_t *)pd_addr;
    for(int i=0; i < 1024; ++i) {
        page_directory->entries[i].present = 0;


    }
}

