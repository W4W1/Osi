#include "kernel/fs/formats.h"

static const uint8_t MAGIC_PNG[4] = { 0x89, 0x50, 0x4E, 0x47 };
static const uint8_t MAGIC_MP4[4] = { 0x66, 0x74, 0x79, 0x70 };
static const uint8_t MAGIC_ID3[3] = { 0x49, 0x44, 0x33 };
static const uint8_t MAGIC_ELF[4] = { 0x7F, 0x45, 0x4C, 0x46 };
static const uint8_t MAGIC_PE[2]  = { 0x4D, 0x5A };

static const osi_format_entry_t FORMAT_REGISTRY[] = {
    { FMT_IMAGE_PNG,  ".png",  "PNG IMAGE",  MAGIC_PNG, 4 },
    { FMT_VIDEO_MP4,  ".mp4",  "MP4 VIDEO",  MAGIC_MP4, 4 },
    { FMT_AUDIO_MP3,  ".mp3",  "MP3 AUDIO",  MAGIC_ID3, 3 },
    { FMT_BINARY,     ".bin",  "BINARY",     MAGIC_ELF, 4 },
    { FMT_BINARY,     ".exe",  "BINARY",     MAGIC_PE,  2 },
    { FMT_TEXT,       ".txt",  "TEXT",       0,         0 },
    { FMT_SRC_C,      ".c",    "C SOURCE",   0,         0 },
    { FMT_SRC_CPP,    ".cpp",  "CPP SOURCE", 0,         0 },
    { FMT_SRC_CS,     ".cs",   "CS SOURCE",  0,         0 },
    { FMT_SRC_HEADER, ".h",    "HEADER",     0,         0 },
    { FMT_SRC_HEADER, ".hpp",  "HEADER",     0,         0 },
    { FMT_SRC_PYTHON, ".py",   "PYTHON",     0,         0 },
    { FMT_SRC_JAVA,   ".java", "JAVA",       0,         0 },
    { FMT_SRC_JS,     ".js",   "JAVASCRIPT", 0,         0 }
};

static const osi_format_entry_t FORMAT_FALLBACK = {
    FMT_UNKNOWN, "", "UNKNOWN", 0, 0
};

static char to_lower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + 32);
    }
    return c;
}

static uint64_t str_len(const char *s) {
    uint64_t n = 0;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static int ends_with_ci(const char *name, const char *ext) {
    uint64_t nlen = str_len(name);
    uint64_t elen = str_len(ext);
    if (elen == 0 || nlen < elen) {
        return 0;
    }
    for (uint64_t i = 0; i < elen; i++) {
        if (to_lower(name[nlen - elen + i]) != to_lower(ext[i])) {
            return 0;
        }
    }
    return 1;
}

static int match_bytes(const uint8_t *buf, const uint8_t *pat, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        if (buf[i] != pat[i]) {
            return 0;
        }
    }
    return 1;
}

const osi_format_entry_t *format_detect(const char *name, const uint8_t *data, uint64_t size) {
    uint64_t count = sizeof(FORMAT_REGISTRY) / sizeof(FORMAT_REGISTRY[0]);
    if (data != 0 && size >= 8) {
        if (match_bytes(data + 4, MAGIC_MP4, 4)) {
            return &FORMAT_REGISTRY[1];
        }
        for (uint64_t i = 0; i < count; i++) {
            if (FORMAT_REGISTRY[i].magic != 0 && FORMAT_REGISTRY[i].id != FMT_VIDEO_MP4) {
                if (size >= FORMAT_REGISTRY[i].magic_len &&
                    match_bytes(data, FORMAT_REGISTRY[i].magic, FORMAT_REGISTRY[i].magic_len)) {
                    return &FORMAT_REGISTRY[i];
                }
            }
        }
    }
    for (uint64_t i = 0; i < count; i++) {
        if (ends_with_ci(name, FORMAT_REGISTRY[i].ext)) {
            return &FORMAT_REGISTRY[i];
        }
    }
    return &FORMAT_FALLBACK;
}
