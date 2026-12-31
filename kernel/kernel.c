#include "drivers/display/framebuffer.h"
#include "kernel/mm/pmm.h"

__attribute__((section(".text.entry")))
void kernel_main(void) {
    fb_init(1920, 1080, 32);
    fb_clear(0x0010141CU);
    pmm_init();
    uint64_t frame = pmm_alloc_frame();
    fb_draw_string(64, 64, "OSI ONLINE", 3, 0x004ADE80U);
    fb_draw_string(64, 112, "FREE FRAMES", 3, 0x00E2E8F0U);
    fb_draw_u64(388, 112, pmm_free_frame_count(), 3, 0x0038BDF8U);
    pmm_free_frame(frame);
    for (;;) {
        __asm__ volatile ("hlt");
    }
}
