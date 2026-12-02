#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

void fb_move(unsigned int x, unsigned int y);
void fb_set_colour(unsigned char fg, unsigned char bg);
void fb_clear(void);
unsigned char fb_get_colour(void);
void fb_put_at(unsigned int x, unsigned int y, char ch,
               unsigned char fg, unsigned char bg);
void fb_write(const char *buf, unsigned int len);
void fb_write_number(int number);
void fb_backspace(void);

#endif
