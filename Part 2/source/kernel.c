#include "kernel.h"
#include "../drivers/framebuffer.h"

typedef __builtin_va_list va_list;

static void write_string(const char *text)
{
    unsigned int length = 0;

    if (!text)
        text = "(null)";

    while (text[length])
        length++;

    fb_write(text, length);
}

static void write_unsigned(unsigned int value,
                           unsigned int base)
{
    const char *symbols = "0123456789ABCDEF";
    char digits[32];
    unsigned int count = 0;

    do {
        digits[count++] = symbols[value % base];
        value /= base;
    } while (value);

    while (count)
        fb_write(&digits[--count], 1);
}

void kprintf(const char *format, ...)
{
    va_list args;
    __builtin_va_start(args, format);

    while (*format) {
        if (*format != '%') {
            fb_write(format++, 1);
            continue;
        }

        format++;

        if (!*format) {
            fb_write("%", 1);
            break;
        }

        switch (*format) {
            case 's':
                write_string(__builtin_va_arg(args, const char *));
                break;

            case 'd': {
                int value = __builtin_va_arg(args, int);
                if (value < 0) {
                    fb_write("-", 1);
                    write_unsigned(0u - (unsigned int)value, 10);
                } else {
                    write_unsigned((unsigned int)value, 10);
                }
                break;
            }

            case 'u':
                write_unsigned(__builtin_va_arg(args, unsigned int), 10);
                break;

            case 'x':
                write_unsigned(__builtin_va_arg(args, unsigned int), 16);
                break;

            case 'c': {
                char ch = (char)__builtin_va_arg(args, int);
                fb_write(&ch, 1);
                break;
            }

            case '%':
                fb_write("%", 1);
                break;

            default:
                fb_write("%", 1);
                fb_write(format, 1);
                break;
        }

        format++;
    }

    __builtin_va_end(args);
}

void klog(enum log_level level, const char *message)
{
    static const char *labels[] = {
        "INFO", " OK ", "WARN", "FAIL"
    };

    static const unsigned char colours[] = {
        11, 10, 14, 12
    };

    unsigned char old = fb_get_colour();

    if ((unsigned int)level > LOG_ERROR)
        level = LOG_ERROR;

    fb_set_colour(colours[level], 0);
    kprintf("[%s] ", labels[level]);

    fb_set_colour(old & 15, old >> 4);
    kprintf("%s\n", message);
}

static void cpuid(unsigned int leaf,
                  unsigned int *a,
                  unsigned int *b,
                  unsigned int *c,
                  unsigned int *d)
{
    __asm__ volatile (
        "cpuid"
        : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
        : "0"(leaf), "2"(0u)
    );
}

void cpu_info(void)
{
    unsigned int a, b, c, d;
    unsigned int max_leaf;
    unsigned int i;
    char vendor[13];

    cpuid(0, &a, &b, &c, &d);
    max_leaf = a;

    for (i = 0; i < 4; i++) {
        vendor[i] = (char)(b >> (i * 8));
        vendor[i + 4] = (char)(d >> (i * 8));
        vendor[i + 8] = (char)(c >> (i * 8));
    }

    vendor[12] = '\0';

    kprintf("Architecture: 32-bit x86\n");
    kprintf("CPU vendor: %s\n", vendor);
    kprintf("Maximum CPUID leaf: %u\n", max_leaf);

    if (max_leaf >= 1) {
        cpuid(1, &a, &b, &c, &d);
        kprintf("CPU signature: 0x%x\n", a);
        kprintf("CPU feature flags: 0x%x\n", d);
    }
}

void kernel_panic(unsigned int vector,
                  unsigned int error,
                  unsigned int eip)
{
    __asm__ volatile ("cli" ::: "memory");

    fb_set_colour(15, 4);
    fb_clear();

    kprintf("\n AMAH OS - KERNEL PANIC\n");
    kprintf(" =====================================\n\n");
    kprintf(" CPU exception: %u\n", vector);
    kprintf(" Error code:    0x%x\n", error);
    kprintf(" Instruction:   0x%x\n", eip);

    if (vector == 0)
        kprintf(" Cause: Divide error\n");
    else if (vector == 3)
        kprintf(" Cause: Breakpoint exception\n");
    else if (vector == 6)
        kprintf(" Cause: Invalid opcode\n");
    else if (vector == 13)
        kprintf(" Cause: General protection fault\n");
    else if (vector == 14)
        kprintf(" Cause: Page fault\n");

    kprintf("\n CPU halted to prevent further execution.\n");
    kprintf(" Restart the virtual machine to continue.\n");

    for (;;)
        __asm__ volatile ("hlt");
}
