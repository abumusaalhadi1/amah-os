#include "graphics.h"
#include "../source/io.h"

#define PCI_ADDRESS 0xCF8
#define PCI_DATA 0xCFC

#define VBE_INDEX 0x1CE
#define VBE_DATA 0x1CF

static volatile unsigned int *video;
static unsigned int pitch;

static unsigned int backbuffer[GFX_WIDTH * GFX_HEIGHT];
static unsigned char font[128][16];

/* Extended x86 port access. */

static void outw(unsigned short port, unsigned short value)
{
    __asm__ volatile ("outw %0, %1"
                      : : "a"(value), "Nd"(port));
}

static unsigned short inw(unsigned short port)
{
    unsigned short value;

    __asm__ volatile ("inw %1, %0"
                      : "=a"(value) : "Nd"(port));

    return value;
}

static void outl(unsigned short port, unsigned int value)
{
    __asm__ volatile ("outl %0, %1"
                      : : "a"(value), "Nd"(port));
}

static unsigned int inl(unsigned short port)
{
    unsigned int value;

    __asm__ volatile ("inl %1, %0"
                      : "=a"(value) : "Nd"(port));

    return value;
}

/* PCI configuration space access. */

static unsigned int pci_read(unsigned int device,
                             unsigned int function,
                             unsigned int offset)
{
    unsigned int address =
        0x80000000u |
        (device << 11) |
        (function << 8) |
        (offset & 0xFCu);

    outl(PCI_ADDRESS, address);

    return inl(PCI_DATA);
}

static unsigned int find_framebuffer(void)
{
    unsigned int device;
    unsigned int function;

    for (device = 0; device < 32; device++) {
        for (function = 0; function < 8; function++) {
            unsigned int id =
                pci_read(device, function, 0);

            if (id == 0x11111234u) {
                unsigned int bar =
                    pci_read(device, function, 0x10);

                unsigned int command =
                    pci_read(device, function, 4);

                if ((bar & 1u) || (bar & 6u))
                    return 0;

                if (!(command & 2u))
                    return 0;

                return bar & 0xFFFFFFF0u;
            }
        }
    }

    return 0;
}

/* VBE display registers. */

static void vbe_write(unsigned short index,
                      unsigned short value)
{
    outw(VBE_INDEX, index);
    outw(VBE_DATA, value);
}

static unsigned short vbe_read(unsigned short index)
{
    outw(VBE_INDEX, index);
    return inw(VBE_DATA);
}

/* Preserve the existing VGA bitmap font. */

static unsigned char indexed_read(unsigned short port,
                                  unsigned char index)
{
    outb(port, index);
    return inb(port + 1);
}

static void indexed_write(unsigned short port,
                          unsigned char index,
                          unsigned char value)
{
    outb(port, index);
    outb(port + 1, value);
}

static void font_load(void)
{
    volatile unsigned char *memory =
        (volatile unsigned char *)0xA0000;

    unsigned char seq2 = indexed_read(0x3C4, 2);
    unsigned char seq4 = indexed_read(0x3C4, 4);

    unsigned char gc4 = indexed_read(0x3CE, 4);
    unsigned char gc5 = indexed_read(0x3CE, 5);
    unsigned char gc6 = indexed_read(0x3CE, 6);

    unsigned int ch;
    unsigned int row;

    indexed_write(0x3C4, 2, 4);
    indexed_write(0x3C4, 4, 6);

    indexed_write(0x3CE, 4, 2);
    indexed_write(0x3CE, 5, 0);
    indexed_write(0x3CE, 6, 4);

    /* VGA plane 2 uses 32 bytes per character. */

    for (ch = 0; ch < 128; ch++)
        for (row = 0; row < 16; row++)
            font[ch][row] = memory[ch * 32 + row];

    indexed_write(0x3C4, 2, seq2);
    indexed_write(0x3C4, 4, seq4);

    indexed_write(0x3CE, 4, gc4);
    indexed_write(0x3CE, 5, gc5);
    indexed_write(0x3CE, 6, gc6);
}

int gfx_init(void)
{
    unsigned int address = find_framebuffer();
    unsigned short id = vbe_read(0);
    unsigned int row;
    unsigned int glyph = 0;

    if (!address || id < 0xB0C0 || id > 0xB0C5)
        return 0;

    font_load();

    for (row = 0; row < 16; row++)
        glyph |= font['A'][row];

    if (!glyph)
        return 0;

    vbe_write(4, 0);
    vbe_write(1, GFX_WIDTH);
    vbe_write(2, GFX_HEIGHT);
    vbe_write(3, 32);

    /* Enable graphics and linear framebuffer. */
    vbe_write(4, 0x41);

    vbe_write(6, GFX_WIDTH);
    vbe_write(8, 0);
    vbe_write(9, 0);

    pitch = vbe_read(6);

    if (vbe_read(1) != GFX_WIDTH ||
        vbe_read(2) != GFX_HEIGHT ||
        vbe_read(3) != 32 ||
        pitch < GFX_WIDTH || pitch > 4096) {

        vbe_write(4, 0);
        return 0;
    }

    video = (volatile unsigned int *)address;

    gfx_clear(0);
    gfx_present();

    return 1;
}

void gfx_pixel(int x, int y, unsigned int colour)
{
    if (x < 0 || y < 0 ||
        x >= GFX_WIDTH || y >= GFX_HEIGHT)
        return;

    backbuffer[y * GFX_WIDTH + x] = colour;
}

void gfx_clear(unsigned int colour)
{
    unsigned int i;

    for (i = 0; i < GFX_WIDTH * GFX_HEIGHT; i++)
        backbuffer[i] = colour;
}

void gfx_rect(int x, int y, int w, int h,
              unsigned int colour)
{
    int left = x < 0 ? 0 : x;
    int top = y < 0 ? 0 : y;
    int right = x + w;
    int bottom = y + h;
    int px;
    int py;

    if (w <= 0 || h <= 0)
        return;

    if (right > GFX_WIDTH)
        right = GFX_WIDTH;

    if (bottom > GFX_HEIGHT)
        bottom = GFX_HEIGHT;

    for (py = top; py < bottom; py++)
        for (px = left; px < right; px++)
            backbuffer[py * GFX_WIDTH + px] = colour;
}

void gfx_border(int x, int y, int w, int h,
                unsigned int colour)
{
    if (w <= 0 || h <= 0)
        return;

    gfx_rect(x, y, w, 1, colour);
    gfx_rect(x, y + h - 1, w, 1, colour);
    gfx_rect(x, y, 1, h, colour);
    gfx_rect(x + w - 1, y, 1, h, colour);
}

/* Integer-only Bresenham line drawing. */

void gfx_line(int x0, int y0, int x1, int y1,
              unsigned int colour)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0;

    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;

    for (;;) {
        int e2;

        gfx_pixel(x0, y0, colour);

        if (x0 == x1 && y0 == y1)
            break;

        e2 = 2 * error;

        if (e2 >= dy) {
            error += dy;
            x0 += sx;
        }

        if (e2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

void gfx_text(int x, int y, const char *text,
              unsigned int colour, unsigned int scale)
{
    unsigned int row;
    unsigned int col;

    if (!text || scale < 1 || scale > 4)
        return;

    while (*text) {
        unsigned char ch = (unsigned char)*text++;

        if (ch >= 128)
            ch = '?';

        for (row = 0; row < 16; row++) {
            for (col = 0; col < 8; col++) {
                if (font[ch][row] & (0x80u >> col)) {
                    gfx_rect(
                        x + (int)(col * scale),
                        y + (int)(row * scale),
                        (int)scale, (int)scale,
                        colour
                    );
                }
            }
        }

        x += (int)(8 * scale);
    }
}

void gfx_present(void)
{
    unsigned int x;
    unsigned int y;

    if (!video)
        return;

    for (y = 0; y < GFX_HEIGHT; y++)
        for (x = 0; x < GFX_WIDTH; x++)
            video[y * pitch + x] =
                backbuffer[y * GFX_WIDTH + x];
}
