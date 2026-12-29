#include <stdint.h>

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void) {
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x03);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}

static void serial_write(const char *str) {
    for (uint64_t i = 0; str[i] != '\0'; i++) {
        while ((inb(0x3FD) & 0x20) == 0) {
        }
        outb(0x3F8, (uint8_t)str[i]);
    }
}

static void vga_write(const char *str, uint8_t color) {
    volatile uint16_t *vga = (volatile uint16_t *)0xB8000;
    for (uint64_t i = 0; str[i] != '\0'; i++) {
        vga[i] = ((uint16_t)color << 8) | (uint8_t)str[i];
    }
}

__attribute__((section(".text.entry")))
void kernel_main(void) {
    const char *msg = "x86-64 custom bootloader + kernel online";
    serial_init();
    serial_write(msg);
    serial_write("\r\n");
    vga_write(msg, 0x0A);
    for (;;) {
        __asm__ volatile ("hlt");
    }
}
