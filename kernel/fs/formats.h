#ifndef OSI_FORMATS_H
#define OSI_FORMATS_H

#include <stdint.h>

typedef enum {
    FMT_UNKNOWN = 0,
    FMT_TEXT,
    FMT_IMAGE_PNG,
    FMT_VIDEO_MP4,
    FMT_AUDIO_MP3,
    FMT_BINARY,
    FMT_SRC_C,
    FMT_SRC_CPP,
    FMT_SRC_CS,
    FMT_SRC_HEADER,
    FMT_SRC_PYTHON,
    FMT_SRC_JAVA,
    FMT_SRC_JS
} osi_format_id_t;

typedef struct {
    osi_format_id_t id;
    const char *ext;
    const char *label;
    const uint8_t *magic;
    uint8_t magic_len;
} osi_format_entry_t;

const osi_format_entry_t *format_detect(const char *name, const uint8_t *data, uint64_t size);

#endif
