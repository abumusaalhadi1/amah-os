#ifndef GRAPHICS_H
#define GRAPHICS_H

#define GFX_WIDTH 640
#define GFX_HEIGHT 480

#define RGB(r,g,b) \
    (((unsigned int)(r) << 16) | \
     ((unsigned int)(g) << 8) | \
      (unsigned int)(b))

int gfx_init(void);

void gfx_pixel(int x, int y, unsigned int colour);
void gfx_clear(unsigned int colour);

void gfx_rect(int x, int y, int w, int h,
              unsigned int colour);

void gfx_border(int x, int y, int w, int h,
                unsigned int colour);

void gfx_line(int x0, int y0, int x1, int y1,
              unsigned int colour);

void gfx_text(int x, int y, const char *text,
              unsigned int colour, unsigned int scale);

void gfx_present(void);

#endif
