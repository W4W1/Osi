#include <stdint.h>
#include "kernel/shell/shell.h"
#include "drivers/display/framebuffer.h"
#include "kernel/mm/pmm.h"
#include "kernel/fs/fs.h"

#define BG_COLOR     0x0010141CU
#define FG_TEXT      0x00E2E8F0U
#define FG_PROMPT    0x004ADE80U
#define FG_ACCENT    0x0038BDF8U
#define FG_WARN      0x00FACC15U
#define FONT_SCALE   2U
#define CHAR_W       (9U * FONT_SCALE)
#define LINE_H       (11U * FONT_SCALE)
#define MARGIN_X     32U
#define MARGIN_Y     32U
#define MAX_COLS     96U
#define MAX_ROWS     44U
#define CMD_MAX      80U

static uint32_t g_col = 0;
static uint32_t g_row = 0;
static uint8_t g_shift = 0;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static const char sc_normal[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' '
};

static const char sc_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' '
};

static void ps2_wait_write(void) {
    for (uint32_t i = 0; i < 4096U; i++) {
        if ((inb(0x64) & 0x02U) == 0) {
            return;
        }
        __asm__ volatile ("pause");
    }
}

static void ps2_init_kbd(void) {
    for (uint32_t i = 0; i < 64U; i++) {
        uint8_t st = inb(0x64);
        if (st == 0xFFU || (st & 0x01U) == 0) {
            break;
        }
        (void)inb(0x60);
    }
    ps2_wait_write();
    outb(0x64, 0xAE);
    ps2_wait_write();
    outb(0x60, 0xF4);
    for (uint32_t i = 0; i < 4096U; i++) {
        uint8_t st = inb(0x64);
        if (st == 0xFFU) {
            break;
        }
        if ((st & 0x01U) != 0) {
            (void)inb(0x60);
            break;
        }
        __asm__ volatile ("pause");
    }
}

static void draw_cursor(uint8_t visible) {
    uint32_t px = MARGIN_X + g_col * CHAR_W;
    uint32_t py = MARGIN_Y + g_row * LINE_H;
    fb_fill_rect(px, py, CHAR_W - 2U, LINE_H - 4U, visible ? FG_PROMPT : BG_COLOR);
}

static void con_clear(void) {
    fb_clear(BG_COLOR);
    g_col = 0;
    g_row = 0;
}

static void con_newline(void) {
    draw_cursor(0);
    g_col = 0;
    g_row++;
    if (g_row >= MAX_ROWS) {
        con_clear();
    }
}

static void con_putc(char c, uint32_t color) {
    if (c == '\n') {
        con_newline();
        return;
    }
    if (g_col >= MAX_COLS) {
        con_newline();
    }
    uint32_t px = MARGIN_X + g_col * CHAR_W;
    uint32_t py = MARGIN_Y + g_row * LINE_H;
    fb_fill_rect(px, py, CHAR_W, LINE_H, BG_COLOR);
    fb_draw_char(px, py, c, FONT_SCALE, color);
    g_col++;
}

static void con_print(const char *s, uint32_t color) {
    for (uint64_t i = 0; s[i] != '\0'; i++) {
        con_putc(s[i], color);
    }
}

static void con_print_u64(uint64_t v, uint32_t color) {
    char buf[21];
    uint32_t len = 0;
    if (v == 0) {
        buf[len++] = '0';
    } else {
        char rev[21];
        uint32_t rlen = 0;
        while (v > 0) {
            rev[rlen++] = (char)('0' + (v % 10));
            v /= 10;
        }
        while (rlen > 0) {
            buf[len++] = rev[--rlen];
        }
    }
    buf[len] = '\0';
    con_print(buf, color);
}

static void con_backspace(uint32_t min_col) {
    if (g_col <= min_col) {
        return;
    }
    draw_cursor(0);
    g_col--;
    uint32_t px = MARGIN_X + g_col * CHAR_W;
    uint32_t py = MARGIN_Y + g_row * LINE_H;
    fb_fill_rect(px, py, CHAR_W, LINE_H, BG_COLOR);
    draw_cursor(1);
}

static int str_eq(const char *a, const char *b) {
    uint64_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static int starts_with(const char *s, const char *prefix) {
    uint64_t i = 0;
    while (prefix[i] != '\0') {
        if (s[i] != prefix[i]) {
            return 0;
        }
        i++;
    }
    return 1;
}

static char read_key(void) {
    draw_cursor(1);
    for (;;) {
        uint8_t status = inb(0x64);
        if (status != 0xFFU && (status & 0x01U) != 0) {
            uint8_t sc = inb(0x60);
            if ((status & 0x20U) != 0) {
                continue;
            }
            if (sc == 0xE0 || sc == 0xFA || sc == 0xFE) {
                continue;
            }
            if (sc == 0x2A || sc == 0x36) {
                g_shift = 1;
                continue;
            }
            if (sc == 0xAA || sc == 0xB6) {
                g_shift = 0;
                continue;
            }
            if (sc < 128) {
                char c = g_shift ? sc_shift[sc] : sc_normal[sc];
                if (c != 0) {
                    draw_cursor(0);
                    return c;
                }
            }
        }
        __asm__ volatile ("pause");
    }
}

static void exec_cmd(const char *cmd) {
    if (cmd[0] == '\0') {
        return;
    }
    if (str_eq(cmd, "help")) {
        con_print("COMMANDS: help  ls  cat FILE  touch FILE  mem  clear\n", FG_ACCENT);
        return;
    }
    if (str_eq(cmd, "clear")) {
        con_clear();
        return;
    }
    if (str_eq(cmd, "mem")) {
        con_print("FREE FRAMES: ", FG_TEXT);
        con_print_u64(pmm_free_frame_count(), FG_ACCENT);
        con_print("\n", FG_TEXT);
        return;
    }
    if (str_eq(cmd, "ls")) {
        uint64_t count = fs_file_count();
        for (uint64_t i = 0; i < count; i++) {
            const fs_node_t *node = fs_at(i);
            if (node != 0) {
                con_print(node->name, FG_TEXT);
                con_print("  ", FG_TEXT);
                con_print(node->format->label, FG_WARN);
                con_print("\n", FG_TEXT);
            }
        }
        return;
    }
    if (starts_with(cmd, "touch ")) {
        const char *name = cmd + 6;
        const uint8_t empty[] = "EMPTY";
        if (fs_create(name, empty, sizeof(empty) - 1) == 0) {
            con_print("CREATED ", FG_PROMPT);
            con_print(name, FG_TEXT);
            con_print("\n", FG_TEXT);
        } else {
            con_print("ERR CREATE FAILED\n", FG_WARN);
        }
        return;
    }
    if (starts_with(cmd, "cat ")) {
        const fs_node_t *node = fs_find(cmd + 4);
        if (node == 0) {
            con_print("FILE NOT FOUND\n", FG_WARN);
            return;
        }
        const char *bytes = (const char *)node->frame_addr;
        for (uint64_t i = 0; i < node->size; i++) {
            con_putc(bytes[i], FG_TEXT);
        }
        con_print("\n", FG_TEXT);
        return;
    }
    con_print("UNKNOWN CMD: ", FG_WARN);
    con_print(cmd, FG_TEXT);
    con_print("\n", FG_TEXT);
}

void shell_run(void) {
    char cmd[CMD_MAX];
    con_clear();
    con_print("Osi x86-64 RAMFS ready\n", FG_PROMPT);
    ps2_init_kbd();
    for (;;) {
        con_print("setup@Osi~# ", FG_PROMPT);
        uint32_t prompt_col = g_col;
        uint32_t len = 0;
        cmd[0] = '\0';
        for (;;) {
            char c = read_key();
            if (c == '\n') {
                con_newline();
                cmd[len] = '\0';
                exec_cmd(cmd);
                break;
            }
            if (c == '\b') {
                if (len > 0) {
                    len--;
                    cmd[len] = '\0';
                    con_backspace(prompt_col);
                }
                continue;
            }
            if (len + 1 < CMD_MAX) {
                cmd[len++] = c;
                cmd[len] = '\0';
                con_putc(c, FG_TEXT);
            }
        }
    }
}
