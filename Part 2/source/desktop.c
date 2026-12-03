#include "desktop.h"
#include "desktop_apps.h"
#include "scheduler.h"
#include "pmm.h"
#include "kernel.h"

#include "../drivers/graphics.h"
#include "../drivers/mouse.h"
#include "../drivers/keyboard.h"
#include "../drivers/timer.h"

#define WHITE RGB(234, 242, 252)
#define CYAN  RGB(54, 210, 230)
#define GREEN RGB(65, 220, 145)
#define MUTED RGB(148, 170, 190)
#define PANEL RGB(23, 36, 53)
#define DARK  RGB(12, 20, 32)
#define EDGE  RGB(62, 85, 110)

#define APP_COUNT 5
#define TASKBAR_Y 448
#define GRAPH_SAMPLES 24

enum window_state {
    WINDOW_CLOSED,
    WINDOW_VISIBLE,
    WINDOW_MINIMISED
};

struct window {
    const char *title;
    int x, y, w, h;
    enum window_state state;
};

static struct window windows[APP_COUNT] = {
    {"Task Manager", 152, 48, 470, 374, WINDOW_VISIBLE},
    {"System Information", 16, 208, 278, 216, WINDOW_CLOSED},
    {"Terminal", 130, 10, 364, 246, WINDOW_CLOSED},
    {"Calculator", 390, 265, 240, 180, WINDOW_CLOSED},
    {"Memory Lab", 10, 255, 290, 185, WINDOW_CLOSED}
};

static int front = 0;
static int z_order[APP_COUNT] = {0, 1, 2, 3, 4};
static int dragging = -1;
static int drag_x;
static int drag_y;

static unsigned int cpu_history[GRAPH_SAMPLES];
static unsigned int history_count;

static int inside(int px, int py,
                  int x, int y, int w, int h)
{
    return px >= x && py >= y &&
           px < x + w && py < y + h;
}

static int clamp(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;

    if (value > maximum)
        return maximum;

    return value;
}

static void number(int x, int y,
                   unsigned int value,
                   unsigned int colour)
{
    char reversed[10];
    char text[11];

    unsigned int count = 0;
    unsigned int i;

    do {
        reversed[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);

    for (i = 0; i < count; i++)
        text[i] = reversed[count - i - 1];

    text[count] = '\0';

    gfx_text(x, y, text, colour, 1);
}

static void progress(int x, int y, int width,
                     unsigned int percent,
                     unsigned int colour)
{
    if (percent > 100)
        percent = 100;

    gfx_rect(x, y, width, 10, DARK);

    gfx_rect(x, y, width * (int)percent / 100,
             10, colour);
}

static void sample_cpu(unsigned int value)
{
    unsigned int i;

    if (value > 100)
        value = 100;

    if (history_count < GRAPH_SAMPLES) {
        cpu_history[history_count++] = value;
        return;
    }

    for (i = 1; i < GRAPH_SAMPLES; i++)
        cpu_history[i - 1] = cpu_history[i];

    cpu_history[GRAPH_SAMPLES - 1] = value;
}

static void update_front(void)
{
    int i;

    front = -1;

    for (i = APP_COUNT - 1; i >= 0; i--) {
        if (windows[z_order[i]].state == WINDOW_VISIBLE) {
            front = z_order[i];
            return;
        }
    }
}

static void open_window(int id)
{
    int i;
    int position = 0;

    windows[id].state = WINDOW_VISIBLE;

    for (i = 0; i < APP_COUNT; i++)
        if (z_order[i] == id)
            position = i;

    for (i = position; i < APP_COUNT - 1; i++)
        z_order[i] = z_order[i + 1];

    z_order[APP_COUNT - 1] = id;
    front = id;
}

static void hide_window(int id, enum window_state state)
{
    windows[id].state = state;

    if (dragging == id)
        dragging = -1;

    if (state == WINDOW_CLOSED)
        apps_close(id);

    update_front();
}

static void draw_background(void)
{
    int y;

    for (y = 0; y < TASKBAR_Y; y++) {
        unsigned int blue = 45u + (unsigned int)y / 10u;

        gfx_rect(0, y, GFX_WIDTH, 1,
                 RGB(12, 24 + y / 18, blue));
    }

    gfx_text(18, 10, "AMAH OS", WHITE, 2);
    gfx_text(20, 43, "v2.0", CYAN, 1);
}

static void draw_icon(int y, int id)
{
    static const char *labels[] = {
        "Task Manager", "System Info", "Terminal",
        "Calculator", "Memory Lab"
    };

    static const char *symbols[] = {
        "T", "i", ">", "+", "M"
    };

    gfx_rect(40, y, 48, 40, PANEL);
    gfx_border(40, y, 48, 40, CYAN);

    if (id == 0) {
        gfx_rect(47, y + 24, 7, 10, GREEN);
        gfx_rect(58, y + 15, 7, 19, GREEN);
        gfx_rect(69, y + 6, 7, 28, CYAN);
    } else {
        gfx_text(56, y + 4, symbols[id], CYAN, 2);
    }

    gfx_text(16, y + 44, labels[id], WHITE, 1);
}

static void draw_frame(int id)
{
    struct window *w = &windows[id];

    gfx_rect(w->x + 4, w->y + 4,
             w->w, w->h, DARK);

    gfx_rect(w->x, w->y, w->w, w->h, PANEL);

    gfx_border(w->x, w->y, w->w, w->h,
               front == id ? CYAN : EDGE);

    gfx_rect(w->x + 1, w->y + 1,
             w->w - 2, 27,
             front == id
             ? RGB(36, 85, 125)
             : RGB(40, 55, 72));

    gfx_text(w->x + 10, w->y + 6,
             w->title, WHITE, 1);

    gfx_rect(w->x + w->w - 52,
             w->y + 4, 22, 20, EDGE);

    gfx_text(w->x + w->w - 45,
             w->y + 6, "-", WHITE, 1);

    gfx_rect(w->x + w->w - 26,
             w->y + 4, 22, 20, RGB(160, 52, 64));

    gfx_text(w->x + w->w - 19,
             w->y + 6, "X", WHITE, 1);
}

static void draw_task_manager(
    const struct scheduler_snapshot *s)
{
    struct window *w = &windows[0];

    struct pmm_stats memory;

    unsigned int percent = 0;
    unsigned int i;

    int x = w->x + 12;
    int y = w->y + 37;
    int graph_y = y + 110;

    pmm_get_stats(&memory);

    if (memory.managed)
        percent = memory.allocated * 100 / memory.managed;

    gfx_text(x, y, "CPU usage", CYAN, 1);

    number(x + 104, y, s->cpu_percent, WHITE);
    gfx_text(x + 136, y, "%", WHITE, 1);

    progress(x, y + 23, 208,
             s->cpu_percent, CYAN);

    gfx_text(x + 232, y, "RAM allocated", GREEN, 1);

    number(x + 232, y + 23,
           memory.allocated * 4, WHITE);

    gfx_text(x + 314, y + 23, "KiB", WHITE, 1);

    progress(x + 232, y + 47,
             208, percent, GREEN);

    gfx_text(x, y + 46, "Switches:", MUTED, 1);
    number(x + 80, y + 46, s->switches, WHITE);

    gfx_text(x, y + 70, "Uptime:", MUTED, 1);
    number(x + 64, y + 70,
           timer_get_seconds(), WHITE);

    gfx_text(x + 232, y + 70,
             "Free RAM:", MUTED, 1);

    number(x + 312, y + 70,
           memory.available * 4, WHITE);

    gfx_text(x + 402, y + 70, "KiB", MUTED, 1);

    gfx_text(x, y + 92,
             "CPU history - 24 samples", CYAN, 1);

    gfx_rect(x, graph_y, 440, 62, DARK);
    gfx_border(x, graph_y, 440, 62, EDGE);

    for (i = 1; i < 4; i++) {
        gfx_line(x + 1, graph_y + (int)i * 15,
                 x + 438, graph_y + (int)i * 15,
                 EDGE);
    }

    for (i = 1; i < history_count; i++) {
        int x0 = x + 4 + (int)(i - 1) * 18;
        int x1 = x + 4 + (int)i * 18;

        int y0 = graph_y + 59 -
                 (int)cpu_history[i - 1] * 57 / 100;

        int y1 = graph_y + 59 -
                 (int)cpu_history[i] * 57 / 100;

        gfx_line(x0, y0, x1, y1, CYAN);
    }

    gfx_rect(x, y + 185, 440, 20,
             RGB(36, 85, 125));

    gfx_text(x + 4, y + 187,
             "TASK", WHITE, 1);

    gfx_text(x + 88, y + 187,
             "STATE", WHITE, 1);

    gfx_text(x + 192, y + 187,
             "TICKS", WHITE, 1);

    gfx_text(x + 280, y + 187,
             "SWITCHES", WHITE, 1);

    gfx_text(x + 368, y + 187,
             "WORK", WHITE, 1);

    for (i = 0; i < SCHEDULER_TASK_COUNT; i++) {
        const struct task_snapshot *task =
            &s->tasks[i];

        int row = y + 212 + (int)i * 22;

        gfx_text(x + 4, row, task->name, WHITE, 1);
        gfx_text(x + 88, row, task->state, GREEN, 1);

        number(x + 192, row, task->runtime, WHITE);
        number(x + 280, row, task->switches, WHITE);
        number(x + 368, row, task->work, WHITE);
    }

    gfx_text(x, y + 305,
             "Live sampled kernel measurements", MUTED, 1);
}

static void draw_system_information(
    const struct mouse_state *mouse)
{
    struct window *w = &windows[1];

    int x = w->x + 12;
    int y = w->y + 40;

    gfx_text(x, y, "AMAH OS v2.0", CYAN, 1);

    gfx_text(x, y + 26,
             "32-bit x86 kernel", WHITE, 1);

    gfx_text(x, y + 48,
             "640 x 480 RGB graphics", WHITE, 1);

    gfx_text(x, y + 70,
             "Preemptive multitasking", WHITE, 1);

    gfx_text(x, y + 92,
             "PS/2 mouse input", GREEN, 1);

    gfx_text(x, y + 118,
             "Mouse packets:", MUTED, 1);

    number(x + 120, y + 118,
           mouse->packets, WHITE);

    gfx_text(x, y + 140,
             "Developed from scratch", CYAN, 1);
}

static void draw_window(
    int id,
    const struct scheduler_snapshot *snapshot,
    const struct mouse_state *mouse)
{
    if (windows[id].state != WINDOW_VISIBLE)
        return;

    draw_frame(id);

    if (id == 0)
        draw_task_manager(snapshot);
    else if (id == 1)
        draw_system_information(mouse);
    else
        apps_draw(id, windows[id].x + 12,
                  windows[id].y + 37);
}

static void draw_taskbar(void)
{
    static const char *labels[] = {
        "Tasks", "Sys Info", "Terminal", "Calc", "Memory"
    };

    int i;

    gfx_rect(0, TASKBAR_Y, GFX_WIDTH, 32,
             RGB(15, 24, 37));

    gfx_line(0, TASKBAR_Y, 639, TASKBAR_Y, EDGE);
    gfx_text(10, 456, "AMAH", CYAN, 1);

    for (i = 0; i < APP_COUNT; i++) {
        int x = 64 + i * 114;

        gfx_rect(x, 452, 110, 24,
                 windows[i].state == WINDOW_VISIBLE &&
                 front == i
                 ? RGB(36, 85, 125) : PANEL);

        gfx_border(x, 452, 110, 24, EDGE);
        gfx_text(x + 8, 456, labels[i], WHITE, 1);

        if (windows[i].state != WINDOW_CLOSED)
            gfx_rect(x + 5, 473, 100, 2, CYAN);
    }
}

static void draw_cursor(int x, int y)
{
    int row;

    for (row = 0; row < 15; row++) {
        int width = row < 10 ? row / 2 + 1 : 3;

        gfx_rect(x, y + row, width + 2, 1, DARK);

        if (width > 1)
            gfx_rect(x + 1, y + row,
                     width, 1, WHITE);
    }
}

static void handle_click(int x, int y)
{
    int i;

    if (y >= TASKBAR_Y) {
        for (i = 0; i < APP_COUNT; i++) {
            if (inside(x, y, 64 + i * 114,
                       452, 110, 24)) {

                if (front == i &&
                    windows[i].state == WINDOW_VISIBLE)
                    hide_window(i, WINDOW_MINIMISED);
                else
                    open_window(i);

                return;
            }
        }

        return;
    }

    for (i = APP_COUNT - 1; i >= 0; i--) {
        int id = z_order[i];
        struct window *w = &windows[id];

        if (w->state != WINDOW_VISIBLE ||
            !inside(x, y, w->x, w->y, w->w, w->h))
            continue;

        open_window(id);

        if (inside(x, y, w->x + w->w - 26,
                   w->y + 4, 22, 20)) {
            hide_window(id, WINDOW_CLOSED);
            return;
        }

        if (inside(x, y, w->x + w->w - 52,
                   w->y + 4, 22, 20)) {
            hide_window(id, WINDOW_MINIMISED);
            return;
        }

        if (inside(x, y, w->x, w->y,
                   w->w - 54, 28)) {
            dragging = id;
            drag_x = x - w->x;
            drag_y = y - w->y;
        } else {
            apps_click(id, x - w->x - 12,
                       y - w->y - 37);
        }

        return;
    }

    for (i = 0; i < APP_COUNT; i++) {
        if (inside(x, y, 10, 76 + i * 70,
                   126, 64)) {
            open_window(i);
            return;
        }
    }
}

static void render(
    const struct scheduler_snapshot *snapshot,
    const struct mouse_state *mouse)
{
    int i;

    draw_background();

    for (i = 0; i < APP_COUNT; i++)
        draw_icon(76 + i * 70, i);

    for (i = 0; i < APP_COUNT; i++)
        draw_window(z_order[i], snapshot, mouse);

    draw_taskbar();
    draw_cursor(mouse->x, mouse->y);

    gfx_present();
}

void desktop_run(void)
{
    struct scheduler_snapshot snapshot;
    struct mouse_state mouse;

    unsigned int last_sample;
    unsigned int previous_packets = 0;

    int dirty = 1;
    char key;

    if (!scheduler_get_snapshot(&snapshot)) {
        kprintf("Desktop requires an active scheduler.\n");
        return;
    }

    if (!gfx_init()) {
        kprintf("Graphics adapter unavailable.\n");
        return;
    }

    mouse_reset_position();

    last_sample = timer_get_ticks();

    for (;;) {
        unsigned int now = timer_get_ticks();

        mouse_get_state(&mouse);

        if (mouse.packets != previous_packets) {
            previous_packets = mouse.packets;
            dirty = 1;
        }

        if (mouse.pressed & 1)
            handle_click(mouse.x, mouse.y);

        if (!(mouse.buttons & 1))
            dragging = -1;

        if (dragging >= 0) {
            struct window *w = &windows[dragging];

            w->x = clamp(mouse.x - drag_x,
                         0, GFX_WIDTH - w->w);

            w->y = clamp(mouse.y - drag_y,
                         0, TASKBAR_Y - w->h);

            dirty = 1;
        }

        while (keyboard_try_getc(&key)) {
            if (key >= KEY_F1 && key <= KEY_F5)
                open_window(key - KEY_F1);
            else if (key == KEY_F6 && front >= 0)
                hide_window(front, WINDOW_MINIMISED);
            else if (key == KEY_F7 && front >= 0)
                hide_window(front, WINDOW_CLOSED);
            else if (front >= APP_TERMINAL)
                apps_key(front, key);
            else if (key == '1')
                open_window(0);
            else if (key == '2')
                open_window(1);
            else if (key == 'm' && front >= 0)
                hide_window(front, WINDOW_MINIMISED);
            else if (key == 'x' && front >= 0)
                hide_window(front, WINDOW_CLOSED);

            dirty = 1;
        }

        if ((unsigned int)(now - last_sample)
            >= TIMER_FREQUENCY) {

            last_sample = now;

            scheduler_get_snapshot(&snapshot);

            sample_cpu(snapshot.cpu_percent);

            dirty = 1;
        }

        if (dirty) {
            render(&snapshot, &mouse);
            dirty = 0;
        }

        scheduler_sleep(3);
    }
}
