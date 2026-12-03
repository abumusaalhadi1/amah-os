
#include "keyboard.h"
#include "../source/cpu.h"
#include "../source/scheduler.h"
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
    static u8int extended = 0;
    static u8int pause_remaining = 0;
    u8int code;

    if (pause_remaining) {
        pause_remaining--;
        return 0;
    }

    if (scan_code == 0xE1) {
        pause_remaining = 5;
        extended = 0;
        return 0;
    }

    if (scan_code == 0xE0) {
        extended = 1;
        return 0;
    }

    if (extended) {
        extended = 0;

        if (scan_code & 0x80)
            return 0;

        switch (scan_code) {
            case 0x48: return KEY_UP;
            case 0x50: return KEY_DOWN;
            default: return 0;
        }
    }

    code = scan_code & 0x7F;

    if (code == 0x2A || code == 0x36)
    {
        int mask = (code == 0x2A) ? 1 : 2;

        if (scan_code & 0x80)
            shift_pressed &= ~mask;
        else
            shift_pressed |= mask;
        return 0;
    }

    if (scan_code & 0x80)
        return 0;

    char character = 0;

    switch (code)
    {
        case 0x3B: return KEY_F1;
        case 0x3C: return KEY_F2;
        case 0x3D: return KEY_F3;
        case 0x3E: return KEY_F4;
        case 0x3F: return KEY_F5;
        case 0x40: return KEY_F6;
        case 0x41: return KEY_F7;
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
        case 0x0F: character = '\t'; break;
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
    scheduler_wake_keyboard();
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
        scheduler_wait_keyboard();
        __asm__ volatile ("sti; hlt" ::: "memory");
    }
}

/* Required getc() API. */
char getc(void)
{
    return keyboard_getc();
}


#define HISTORY_SIZE 8u
#define HISTORY_LINE_SIZE 128u

static char history[HISTORY_SIZE][HISTORY_LINE_SIZE];
static unsigned int history_next = 0;
static unsigned int history_count = 0;

static completion_function complete_line = 0;

void keyboard_set_completion(completion_function function)
{
    complete_line = function;
}

unsigned int keyboard_history_count(void)
{
    return history_count;
}

const char *keyboard_history_get(unsigned int index)
{
    unsigned int slot;

    if (index >= history_count)
        return 0;

    slot = (history_next + HISTORY_SIZE
            - history_count + index) % HISTORY_SIZE;

    return history[slot];
}

static unsigned int copy_line(char *destination,
                              const char *source,
                              unsigned int capacity)
{
    unsigned int i = 0;

    while (source[i] && i < capacity - 1) {
        destination[i] = source[i];
        i++;
    }

    destination[i] = '\0';
    return i;
}

static void history_record(const char *line)
{
    if (!line[0])
        return;

    copy_line(history[history_next],
              line, HISTORY_LINE_SIZE);

    history_next = (history_next + 1) % HISTORY_SIZE;

    if (history_count < HISTORY_SIZE)
        history_count++;
}

static unsigned int replace_line(char *buffer,
                                 unsigned int capacity,
                                 unsigned int length,
                                 const char *replacement)
{
    while (length > 0) {
        fb_backspace();
        length--;
    }

    length = copy_line(buffer, replacement, capacity);

    fb_write(buffer, length);

    return length;
}

int readline(char *buffer, u32int capacity)
{
    unsigned int length = 0;
    unsigned int history_position = history_count;
    char draft[HISTORY_LINE_SIZE];

    if (!buffer || capacity < 2)
        return -1;

    buffer[0] = '\0';
    draft[0] = '\0';

    while (1) {
        char character = getc();

        if (character == '\n') {
            buffer[length] = '\0';

            history_record(buffer);

            fb_write("\n", 1);
            return (int)length;
        }

        if (character == KEY_UP) {
            if (history_position > 0) {
                if (history_position == history_count)
                    copy_line(draft, buffer,
                              HISTORY_LINE_SIZE);

                history_position--;

                length = replace_line(
                    buffer, capacity, length,
                    keyboard_history_get(history_position)
                );
            }

            continue;
        }

        if (character == KEY_DOWN) {
            if (history_position < history_count) {
                history_position++;

                const char *replacement =
                    history_position == history_count
                    ? draft
                    : keyboard_history_get(history_position);

                length = replace_line(
                    buffer, capacity, length, replacement
                );
            }

            continue;
        }

        if (character == '\t') {
            if (complete_line && length > 0) {
                const char *match = complete_line(buffer);

                if (match) {
                    while (match[length] &&
                           length < capacity - 1) {
                        buffer[length] = match[length];
                        fb_write(&buffer[length], 1);
                        length++;
                    }

                    buffer[length] = '\0';
                }
            }

            continue;
        }

        if (character == '\b') {
            if (length > 0) {
                length--;
                buffer[length] = '\0';
                fb_backspace();
            }
        }
        else if (character >= ' ' && character <= '~') {
            if (length < capacity - 1) {
                buffer[length++] = character;
                buffer[length] = '\0';
                fb_write(&character, 1);
            }
        }
    }
}


int keyboard_try_getc(char *character)
{
    unsigned int flags;

    if (!character)
        return 0;

    flags = irq_save();

    if (buffer_tail == buffer_head) {
        irq_restore(flags);
        return 0;
    }

    *character = keyboard_buffer[buffer_tail];

    buffer_tail =
        (buffer_tail + 1) % KEYBOARD_BUFFER_SIZE;

    irq_restore(flags);
    return 1;
}
