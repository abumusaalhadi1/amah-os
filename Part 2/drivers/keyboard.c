
#include "keyboard.h"
#include "framebuffer.h"
#include "../source/io.h"

#define KEYBOARD_BUFFER_SIZE 128

static char keyboard_buffer[KEYBOARD_BUFFER_SIZE];
static volatile u32int buffer_head = 0;
static volatile u32int buffer_tail = 0;

static int shift_pressed = 0;

u8int keyboard_read_scan_code(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

char keyboard_scan_code_to_ascii(u8int scan_code)
{
    u8int code = scan_code & 0x7F;

    if (code == 0x2A || code == 0x36)
    {
        shift_pressed = (scan_code & 0x80) == 0;
        return 0;
    }

    if (scan_code & 0x80)
        return 0;

    char character = 0;

    switch (code)
    {
        case 0x02: character = '1'; break;
        case 0x03: character = '2'; break;
        case 0x04: character = '3'; break;
        case 0x05: character = '4'; break;
        case 0x06: character = '5'; break;
        case 0x07: character = '6'; break;
        case 0x08: character = '7'; break;
        case 0x09: character = '8'; break;
        case 0x0A: character = '9'; break;
        case 0x0B: character = '0'; break;

        case 0x10: character = 'q'; break;
        case 0x11: character = 'w'; break;
        case 0x12: character = 'e'; break;
        case 0x13: character = 'r'; break;
        case 0x14: character = 't'; break;
        case 0x15: character = 'y'; break;
        case 0x16: character = 'u'; break;
        case 0x17: character = 'i'; break;
        case 0x18: character = 'o'; break;
        case 0x19: character = 'p'; break;

        case 0x1E: character = 'a'; break;
        case 0x1F: character = 's'; break;
        case 0x20: character = 'd'; break;
        case 0x21: character = 'f'; break;
        case 0x22: character = 'g'; break;
        case 0x23: character = 'h'; break;
        case 0x24: character = 'j'; break;
        case 0x25: character = 'k'; break;
        case 0x26: character = 'l'; break;

        case 0x2C: character = 'z'; break;
        case 0x2D: character = 'x'; break;
        case 0x2E: character = 'c'; break;
        case 0x2F: character = 'v'; break;
        case 0x30: character = 'b'; break;
        case 0x31: character = 'n'; break;
        case 0x32: character = 'm'; break;

        case 0x0C: character = '-'; break;
        case 0x0D: character = '='; break;
        case 0x1A: character = '['; break;
        case 0x1B: character = ']'; break;
        case 0x27: character = ';'; break;
        case 0x28: character = '\''; break;
        case 0x29: character = '`'; break;
        case 0x2B: character = '\\'; break;
        case 0x33: character = ','; break;
        case 0x34: character = '.'; break;
        case 0x35: character = '/'; break;
        case 0x39: character = ' '; break;
        case 0x0E: character = '\b'; break;
        case 0x1C: character = '\n'; break;

        default: return 0;
    }

    if (shift_pressed)
    {
        if (character >= 'a' && character <= 'z')
            return (char)(character - 'a' + 'A');

        switch (character)
        {
            case '1': return '!';
            case '2': return '@';
            case '3': return '#';
            case '4': return '$';
            case '5': return '%';
            case '6': return '^';
            case '7': return '&';
            case '8': return '*';
            case '9': return '(';
            case '0': return ')';
            case '-': return '_';
            case '=': return '+';
            case '[': return '{';
            case ']': return '}';
            case ';': return ':';
            case '\'': return '"';
            case '`': return '~';
            case '\\': return '|';
            case ',': return '<';
            case '.': return '>';
            case '/': return '?';
            default: break;
        }
    }

    return character;
}

/* Called by the keyboard interrupt to add a character. */
void keyboard_buffer_put(char character)
{
    u32int next = (buffer_head + 1) % KEYBOARD_BUFFER_SIZE;

    /* Drop the new character if the buffer is full. */
    if (next == buffer_tail)
        return;

    keyboard_buffer[buffer_head] = character;
    buffer_head = next;
}

/* Retrieve one character, waiting if the buffer is empty. */
char keyboard_getc(void)
{
    char character;

    while (1)
    {
        __asm__ volatile ("cli" ::: "memory");

        if (buffer_tail != buffer_head)
        {
            character = keyboard_buffer[buffer_tail];
            buffer_tail = (buffer_tail + 1) % KEYBOARD_BUFFER_SIZE;

            __asm__ volatile ("sti" ::: "memory");
            return character;
        }

        /* Atomically enable interrupts and wait for the next one. */
        __asm__ volatile ("sti; hlt" ::: "memory");
    }
}

/* Required getc() API. */
char getc(void)
{
    return keyboard_getc();
}

/* Read a complete line into the caller's buffer. */
int readline(char *buffer, u32int capacity)
{
    u32int length = 0;

    if (buffer == 0 || capacity < 2)
        return -1;

    while (1)
    {
        char character = getc();

        if (character == '\n')
        {
            buffer[length] = '\0';
            fb_write("\n", 1);
            return (int)length;
        }
        else if (character == '\b')
        {
            if (length > 0)
            {
                length--;
                buffer[length] = '\0';
                fb_backspace();
            }
        }
        else if (character >= ' ' && character <= '~')
        {
            if (length < capacity - 1)
            {
                buffer[length++] = character;
                fb_write(&character, 1);
            }
        }
    }
}
