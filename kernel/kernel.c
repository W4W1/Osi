#include "drivers/display/framebuffer.h"
#include "kernel/mm/pmm.h"
#include "kernel/fs/fs.h"
#include "kernel/shell/shell.h"

__attribute__((section(".text.entry")))
void kernel_main(void) {
    fb_init(1920, 1080, 32);
    pmm_init();
    fs_init();

    const uint8_t sample_txt[] = "OSI RAMFS READY";
    const uint8_t sample_png[] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
    fs_create("HELLO.TXT", sample_txt, sizeof(sample_txt) - 1);
    fs_create("ICON.BIN", sample_png, sizeof(sample_png));

    shell_run();
}
