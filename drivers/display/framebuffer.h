#ifndef OSI_FRAMEBUFFER_H
#define OSI_FRAMEBUFFER_H

#include <stdint.h>

void fb_init(uint16_t width, uint16_t height, uint16_t bpp);
void fb_clear(uint32_t color);
void fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void fb_draw_char(uint32_t x, uint32_t y, char c, uint32_t scale, uint32_t fg);
void fb_draw_string(uint32_t x, uint32_t y, const char *str, uint32_t scale, uint32_t fg);
void fb_draw_u64(uint32_t x, uint32_t y, uint64_t val, uint32_t scale, uint32_t fg);

#endif
