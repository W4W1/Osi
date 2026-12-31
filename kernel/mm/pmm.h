#ifndef OSI_PMM_H
#define OSI_PMM_H

#include <stdint.h>

#define PMM_FRAME_SIZE 4096ULL
#define PMM_TOTAL_FRAMES 16384ULL

void pmm_init(void);
uint64_t pmm_alloc_frame(void);
void pmm_free_frame(uint64_t addr);
uint64_t pmm_free_frame_count(void);

#endif
