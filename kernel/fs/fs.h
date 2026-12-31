#ifndef OSI_FS_H
#define OSI_FS_H

#include <stdint.h>
#include "kernel/fs/formats.h"

#define FS_MAX_FILES 32
#define FS_NAME_MAX  32

typedef struct {
    uint8_t used;
    char name[FS_NAME_MAX];
    uint64_t frame_addr;
    uint64_t size;
    const osi_format_entry_t *format;
} fs_node_t;

void fs_init(void);
int fs_create(const char *name, const uint8_t *data, uint64_t size);
const fs_node_t *fs_find(const char *name);
const fs_node_t *fs_at(uint64_t index);
uint64_t fs_file_count(void);

#endif
