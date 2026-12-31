#include "drivers/display/framebuffer.h"

static volatile uint32_t *g_fb = 0;
static uint32_t g_width = 0;
static uint32_t g_height = 0;

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline void outl(uint16_t port, uint32_t value) {
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t inl(uint16_t port) {
    uint32_t value;
    __asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static uint32_t pci_read32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t addr = (1U << 31) | ((uint32_t)bus << 16) | ((uint32_t)slot << 11) | ((uint32_t)func << 8) | (offset & 0xFC);
    outl(0xCF8, addr);
    return inl(0xCFC);
}

static uint32_t find_vbe_lfb(void) {
    uint32_t fallback = 0;
    for (uint8_t slot = 0; slot < 32; slot++) {
        for (uint8_t func = 0; func < 8; func++) {
            uint32_t id = pci_read32(0, slot, func, 0x00);
            if (id == 0xFFFFFFFFU) {
                if (func == 0) {
                    break;
                }
                continue;
            }
            if (id == 0x11111234U) {
                uint32_t bar0 = pci_read32(0, slot, func, 0x10);
                if ((bar0 & 1U) == 0 && (bar0 & 0xFFFFFFF0U) != 0) {
                    return bar0 & 0xFFFFFFF0U;
                }
            }
            uint32_t class_reg = pci_read32(0, slot, func, 0x08);
            if ((class_reg >> 24) == 0x03U && fallback == 0) {
                for (uint8_t bar = 0x10; bar <= 0x24; bar += 4) {
                    uint32_t val = pci_read32(0, slot, func, bar);
                    if ((val & 1U) == 0 && (val & 0xFFFFFFF0U) >= 0x80000000U) {
                        fallback = val & 0xFFFFFFF0U;
                        break;
                    }
                }
            }
        }
    }
    return fallback != 0 ? fallback : 0xFD000000U;
}

static void vbe_write(uint16_t reg, uint16_t val) {
    outw(0x01CE, reg);
    outw(0x01CF, val);
}

void fb_init(uint16_t width, uint16_t height, uint16_t bpp) {
    uint32_t lfb = find_vbe_lfb();
    vbe_write(4, 0x00);
    vbe_write(1, width);
    vbe_write(2, height);
    vbe_write(3, bpp);
    vbe_write(5, 0x00);
    vbe_write(6, width);
    vbe_write(8, 0x00);
    vbe_write(9, 0x00);
    vbe_write(4, 0x41);
    g_fb = (volatile uint32_t *)(uint64_t)lfb;
    g_width = width;
    g_height = height;
}

void fb_clear(uint32_t color) {
    volatile uint32_t *dst = g_fb;
    uint32_t count = g_width * g_height;
    __asm__ volatile (
        "cld\n\t"
        "rep stosl"
        : "+D"(dst), "+c"(count)
        : "a"(color)
        : "memory"
    );
}

void fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color) {
    for (uint32_t row = 0; row < h; row++) {
        uint32_t py = y + row;
        if (py >= g_height) {
            break;
        }
        for (uint32_t col = 0; col < w; col++) {
            uint32_t px = x + col;
            if (px >= g_width) {
                break;
            }
            g_fb[py * g_width + px] = color;
        }
    }
}

static const uint8_t font8x8_upper[26][8] = {
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    {0x7E,0x60,0x60,0x78,0x60,0x60,0x7E,0x00},
    {0x7E,0x60,0x60,0x78,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00},
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
    {0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00},
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x0E,0x00},
    {0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00},
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}
};

static const uint8_t font8x8_digit[10][8] = {
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
    {0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00},
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    {0x0C,0x1C,0x2C,0x4C,0x7E,0x0C,0x0C,0x00},
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    {0x3C,0x60,0x7C,0x66,0x66,0x66,0x3C,0x00},
    {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00},
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
    {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}
};

static const uint8_t glyph_at[8]    = {0x3C,0x66,0x6E,0x6A,0x6E,0x60,0x3C,0x00};
static const uint8_t glyph_tilde[8] = {0x00,0x32,0x4C,0x00,0x00,0x00,0x00,0x00};
static const uint8_t glyph_hash[8]  = {0x24,0x24,0x7E,0x24,0x7E,0x24,0x24,0x00};
static const uint8_t glyph_dot[8]   = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00};
static const uint8_t glyph_dash[8]  = {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00};
static const uint8_t glyph_slash[8] = {0x02,0x04,0x08,0x10,0x20,0x40,0x00,0x00};
static const uint8_t glyph_colon[8] = {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00};
static const uint8_t glyph_under[8] = {0x00,0x00,0x00,0x00,0x00,0x00,0x7E,0x00};

static const uint8_t *lookup_glyph(char c) {
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 32);
    }
    if (c >= 'A' && c <= 'Z') {
        return font8x8_upper[c - 'A'];
    }
    if (c >= '0' && c <= '9') {
        return font8x8_digit[c - '0'];
    }
    if (c == '@') {
        return glyph_at;
    }
    if (c == '~') {
        return glyph_tilde;
    }
    if (c == '#') {
        return glyph_hash;
    }
    if (c == '.') {
        return glyph_dot;
    }
    if (c == '-') {
        return glyph_dash;
    }
    if (c == '/') {
        return glyph_slash;
    }
    if (c == ':') {
        return glyph_colon;
    }
    if (c == '_') {
        return glyph_under;
    }
    return 0;
}

void fb_draw_char(uint32_t x, uint32_t y, char c, uint32_t scale, uint32_t fg) {
    const uint8_t *glyph = lookup_glyph(c);
    if (glyph == 0) {
        return;
    }
    for (uint32_t row = 0; row < 8; row++) {
        for (uint32_t col = 0; col < 8; col++) {
            if ((glyph[row] & (0x80U >> col)) != 0) {
                for (uint32_t sy = 0; sy < scale; sy++) {
                    for (uint32_t sx = 0; sx < scale; sx++) {
                        uint32_t px = x + col * scale + sx;
                        uint32_t py = y + row * scale + sy;
                        if (px < g_width && py < g_height) {
                            g_fb[py * g_width + px] = fg;
                        }
                    }
                }
            }
        }
    }
}

void fb_draw_string(uint32_t x, uint32_t y, const char *str, uint32_t scale, uint32_t fg) {
    uint32_t cx = x;
    for (uint64_t i = 0; str[i] != '\0'; i++) {
        fb_draw_char(cx, y, str[i], scale, fg);
        cx += 9 * scale;
    }
}

void fb_draw_u64(uint32_t x, uint32_t y, uint64_t val, uint32_t scale, uint32_t fg) {
    char buf[21];
    uint32_t len = 0;
    if (val == 0) {
        buf[len++] = '0';
    } else {
        char rev[21];
        uint32_t rlen = 0;
        while (val > 0) {
            rev[rlen++] = (char)('0' + (val % 10));
            val /= 10;
        }
        while (rlen > 0) {
            buf[len++] = rev[--rlen];
        }
    }
    buf[len] = '\0';
    fb_draw_string(x, y, buf, scale, fg);
}
