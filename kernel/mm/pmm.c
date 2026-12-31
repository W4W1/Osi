#include "kernel/mm/pmm.h"

static uint8_t g_bitmap[PMM_TOTAL_FRAMES / 8];
static uint64_t g_free_frames = 0;

static void bitmap_set(uint64_t frame) {
    g_bitmap[frame / 8] |= (uint8_t)(1U << (frame % 8));
}

static void bitmap_clear(uint64_t frame) {
    g_bitmap[frame / 8] &= (uint8_t)~(1U << (frame % 8));
}

static uint8_t bitmap_test(uint64_t frame) {
    return (uint8_t)((g_bitmap[frame / 8] >> (frame % 8)) & 1U);
}

void pmm_init(void) {
    for (uint64_t i = 0; i < sizeof(g_bitmap); i++) {
        g_bitmap[i] = 0;
    }
    g_free_frames = PMM_TOTAL_FRAMES;
    for (uint64_t frame = 0; frame < 256; frame++) {
        bitmap_set(frame);
        g_free_frames--;
    }
}

uint64_t pmm_alloc_frame(void) {
    for (uint64_t frame = 256; frame < PMM_TOTAL_FRAMES; frame++) {
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            g_free_frames--;
            return frame * PMM_FRAME_SIZE;
        }
    }
    return 0;
}

void pmm_free_frame(uint64_t addr) {
    uint64_t frame = addr / PMM_FRAME_SIZE;
    if (frame < 256 || frame >= PMM_TOTAL_FRAMES) {
        return;
    }
    if (bitmap_test(frame)) {
        bitmap_clear(frame);
        g_free_frames++;
    }
}

uint64_t pmm_free_frame_count(void) {
    return g_free_frames;
}
