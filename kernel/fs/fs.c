#include "kernel/fs/fs.h"
#include "kernel/mm/pmm.h"

static fs_node_t g_nodes[FS_MAX_FILES];
static uint64_t g_count = 0;

static char lower_ch(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + 32);
    }
    return c;
}

static int names_equal(const char *a, const char *b) {
    uint64_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (lower_ch(a[i]) != lower_ch(b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

void fs_init(void) {
    for (uint64_t i = 0; i < FS_MAX_FILES; i++) {
        g_nodes[i].used = 0;
        g_nodes[i].name[0] = '\0';
        g_nodes[i].frame_addr = 0;
        g_nodes[i].size = 0;
        g_nodes[i].format = 0;
    }
    g_count = 0;
}

int fs_create(const char *name, const uint8_t *data, uint64_t size) {
    if (name[0] == '\0' || size > PMM_FRAME_SIZE || fs_find(name) != 0) {
        return -1;
    }
    for (uint64_t i = 0; i < FS_MAX_FILES; i++) {
        if (!g_nodes[i].used) {
            uint64_t frame = pmm_alloc_frame();
            if (frame == 0) {
                return -2;
            }
            uint8_t *dst = (uint8_t *)frame;
            for (uint64_t b = 0; b < size; b++) {
                dst[b] = data[b];
            }
            uint64_t n = 0;
            while (name[n] != '\0' && n + 1 < FS_NAME_MAX) {
                g_nodes[i].name[n] = name[n];
                n++;
            }
            g_nodes[i].name[n] = '\0';
            g_nodes[i].frame_addr = frame;
            g_nodes[i].size = size;
            g_nodes[i].format = format_detect(name, dst, size);
            g_nodes[i].used = 1;
            g_count++;
            return 0;
        }
    }
    return -3;
}

const fs_node_t *fs_find(const char *name) {
    for (uint64_t i = 0; i < FS_MAX_FILES; i++) {
        if (g_nodes[i].used && names_equal(g_nodes[i].name, name)) {
            return &g_nodes[i];
        }
    }
    return 0;
}

const fs_node_t *fs_at(uint64_t index) {
    uint64_t seen = 0;
    for (uint64_t i = 0; i < FS_MAX_FILES; i++) {
        if (g_nodes[i].used) {
            if (seen == index) {
                return &g_nodes[i];
            }
            seen++;
        }
    }
    return 0;
}

uint64_t fs_file_count(void) {
    return g_count;
}
