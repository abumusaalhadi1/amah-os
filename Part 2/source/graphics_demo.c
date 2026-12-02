#include "graphics_demo.h"
#include "scheduler.h"
#include "pmm.h"
#include "kernel.h"

#include "../drivers/graphics.h"
#include "../drivers/timer.h"

#define BG RGB(12, 20, 32)
#define PANEL RGB(25, 38, 56)
#define WHITE RGB(230, 240, 250)
#define CYAN RGB(54, 210, 230)
#define GREEN RGB(65, 220, 145)
#define MUTED RGB(140, 160, 180)

static void draw_number(int x, int y,
                        unsigned int number,
                        unsigned int colour)
{
    char reversed[10];
    char output[11];

    unsigned int count = 0;
    unsigned int i;

    do {
        reversed[count++] =
            (char)('0' + number % 10);

        number /= 10;
    } while (number);

    for (i = 0; i < count; i++)
        output[i] = reversed[count - i - 1];

    output[count] = '\0';

    gfx_text(x, y, output, colour, 1);
}

static void draw_panel(int x, int y, int w, int h)
{
    gfx_rect(x, y, w, h, PANEL);
    gfx_border(x, y, w, h, RGB(50, 70, 90));
}

static void draw_bar(int x, int y, int width,
                     unsigned int percent,
                     unsigned int colour)
{
    if (percent > 100)
        percent = 100;

    gfx_rect(x, y, width, 12, BG);

    gfx_rect(x, y, width * (int)percent / 100,
             12, colour);
}

static void draw_demo(void)
{
    struct scheduler_snapshot snapshot;
    struct pmm_stats memory;

    unsigned int memory_percent = 0;
    unsigned int i;

    scheduler_get_snapshot(&snapshot);
    pmm_get_stats(&memory);

    if (memory.managed)
        memory_percent =
            memory.allocated * 100 / memory.managed;

    gfx_clear(BG);

    gfx_rect(0, 0, 640, 65, PANEL);

    gfx_text(18, 10, "AMAH OS v2.0", CYAN, 2);

    gfx_text(20, 45,
             "Pixel graphics engine | 640 x 480",
             MUTED, 1);

    draw_panel(20, 85, 290, 125);
    draw_panel(330, 85, 290, 125);

    gfx_text(35, 100, "CPU UTILISATION", CYAN, 1);
    draw_number(35, 130, snapshot.cpu_percent, WHITE);
    gfx_text(65, 130, "%", WHITE, 1);

    draw_bar(35, 165, 260,
             snapshot.cpu_percent, CYAN);

    gfx_text(345, 100, "ALLOCATED MEMORY", GREEN, 1);
    draw_number(345, 130, memory.allocated * 4, WHITE);
    gfx_text(410, 130, "KiB", WHITE, 1);

    draw_bar(345, 165, 260,
             memory_percent, GREEN);

    draw_panel(20, 230, 290, 200);

    gfx_text(35, 245, "GRAPHICS PRIMITIVES", WHITE, 1);

    for (i = 0; i < 6; i++) {
        gfx_rect(
            35 + (int)i * 40, 280, 30, 40,
            RGB(40 + i * 35, 190 - i * 22, 230)
        );
    }

    gfx_border(35, 340, 100, 65, CYAN);

    gfx_line(35, 340, 134, 404, GREEN);
    gfx_line(35, 404, 134, 340, GREEN);

    gfx_rect(165, 340, 125, 65, RGB(45, 90, 160));

    gfx_text(180, 364, "RGB", WHITE, 2);

    draw_panel(330, 230, 290, 200);

    gfx_text(345, 245, "LIVE KERNEL DATA", WHITE, 1);

    gfx_text(345, 280, "Uptime (seconds)", MUTED, 1);

    draw_number(345, 300,
                timer_get_seconds(), CYAN);

    gfx_text(345, 330, "Context switches", MUTED, 1);

    draw_number(345, 350,
                snapshot.switches, GREEN);

    gfx_text(345, 395,
             "Scheduler active", GREEN, 1);

    gfx_rect(0, 450, 640, 30, PANEL);

    gfx_text(15, 457,
             "Graphics engine active | Live kernel data",
             WHITE, 1);

    gfx_present();
}

void graphics_demo_run(void)
{
    struct scheduler_snapshot snapshot;

    if (!scheduler_get_snapshot(&snapshot)) {
        kprintf("Graphics demo requires the scheduler.\n");
        return;
    }

    if (!gfx_init()) {
        kprintf("Compatible graphics adapter unavailable.\n");
        return;
    }

    for (;;) {
        draw_demo();
        scheduler_sleep(TIMER_FREQUENCY);
    }
}
