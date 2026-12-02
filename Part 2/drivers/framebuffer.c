#include "framebuffer.h"

#define FB_ADDRESS 0x000B8000
#define FB_WIDTH 80
#define FB_HEIGHT 25

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

extern void outb(unsigned short port, unsigned char data);

static volatile unsigned char *framebuffer =
    (volatile unsigned char *)FB_ADDRESS;

static unsigned int cursor_position = 0;
static unsigned char colour = 0x07;

static void fb_update_cursor(void)
{
    outb(FB_COMMAND_PORT, 14);
    outb(FB_DATA_PORT, (unsigned char)(cursor_position >> 8));

    outb(FB_COMMAND_PORT, 15);
    outb(FB_DATA_PORT, (unsigned char)(cursor_position & 0xFF));
}

static void fb_scroll(void)
{
    unsigned int i;

    for (i = 0; i < (FB_HEIGHT - 1) * FB_WIDTH * 2; i++)
        framebuffer[i] = framebuffer[i + FB_WIDTH * 2];

    for (i = (FB_HEIGHT - 1) * FB_WIDTH;
         i < FB_HEIGHT * FB_WIDTH; i++)
    {
        framebuffer[i * 2] = ' ';
        framebuffer[i * 2 + 1] = colour;
    }

    cursor_position = (FB_HEIGHT - 1) * FB_WIDTH;
}

void fb_move(unsigned int x, unsigned int y)
{
    if (x >= FB_WIDTH || y >= FB_HEIGHT)
        return;

    cursor_position = y * FB_WIDTH + x;
    fb_update_cursor();
}

void fb_set_colour(unsigned char fg, unsigned char bg)
{
    colour = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_clear(void)
{
    unsigned int i;

    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++)
    {
        framebuffer[i * 2] = ' ';
        framebuffer[i * 2 + 1] = colour;
    }

    cursor_position = 0;
    fb_update_cursor();
}

void fb_write(const char *buf, unsigned int len)
{
    unsigned int i;

    for (i = 0; i < len; i++)
    {
        if (buf[i] == '\n')
        {
            cursor_position =
                ((cursor_position / FB_WIDTH) + 1) * FB_WIDTH;
        }
        else
        {
            framebuffer[cursor_position * 2] = (unsigned char)buf[i];
            framebuffer[cursor_position * 2 + 1] = colour;
            cursor_position++;
        }

        if (cursor_position >= FB_WIDTH * FB_HEIGHT)
            fb_scroll();
    }

    fb_update_cursor();
}

void fb_write_number(int number)
{
    char digits[11];
    unsigned int value;
    unsigned int count = 0;
    unsigned int i;

    if (number < 0)
    {
        fb_write("-", 1);
        value = 0u - (unsigned int)number;
    }
    else
    {
        value = (unsigned int)number;
    }

    do
    {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    }
    while (value > 0);

    for (i = 0; i < count / 2; i++)
    {
        char temp = digits[i];
        digits[i] = digits[count - 1 - i];
        digits[count - 1 - i] = temp;
    }

    fb_write(digits, count);
}

void fb_backspace(void)
{
    if (cursor_position == 0)
        return;

    cursor_position--;

    framebuffer[cursor_position * 2] = ' ';
    framebuffer[cursor_position * 2 + 1] = colour;

    fb_update_cursor();
}


unsigned char fb_get_colour(void)
{
    return colour;
}

void fb_put_at(unsigned int x, unsigned int y, char ch,
               unsigned char fg, unsigned char bg)
{
    unsigned int position;

    if (x >= FB_WIDTH || y >= FB_HEIGHT)
        return;

    position = (y * FB_WIDTH + x) * 2;

    framebuffer[position] = (unsigned char)ch;
    framebuffer[position + 1] =
        ((bg & 15) << 4) | (fg & 15);
}
