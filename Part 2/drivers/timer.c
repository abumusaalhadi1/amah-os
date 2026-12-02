#include "timer.h"
#include "../source/io.h"

#define PIT_INPUT_FREQUENCY 1193182u
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL_ZERO 0x40

static volatile unsigned int ticks = 0;
static volatile unsigned int seconds = 0;
static unsigned int subsecond_ticks = 0;

void timer_init(void)
{
    unsigned int divisor =
        (PIT_INPUT_FREQUENCY + TIMER_FREQUENCY / 2)
        / TIMER_FREQUENCY;

    ticks = 0;
    seconds = 0;
    subsecond_ticks = 0;

    /* Channel 0, low/high bytes, mode 2. */
    outb(PIT_COMMAND_PORT, 0x34);

    outb(PIT_CHANNEL_ZERO,
         (unsigned char)(divisor & 0xFF));

    outb(PIT_CHANNEL_ZERO,
         (unsigned char)((divisor >> 8) & 0xFF));
}

void timer_interrupt(void)
{
    ticks++;
    subsecond_ticks++;

    if (subsecond_ticks >= TIMER_FREQUENCY) {
        seconds++;
        subsecond_ticks = 0;
    }
}

unsigned int timer_get_ticks(void)
{
    return ticks;
}

unsigned int timer_get_seconds(void)
{
    return seconds;
}
