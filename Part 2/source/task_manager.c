#include "task_manager.h"
#include "scheduler.h"
#include "pmm.h"
#include "kernel.h"

#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"
#include "../drivers/timer.h"

#define SCREEN_WIDTH 80u
#define HISTORY_LENGTH 20u
#define DEMO_LIMIT 16u

struct screen_row {
    char text[SCREEN_WIDTH];
    unsigned int position;
};

struct monitor {
    unsigned int history[HISTORY_LENGTH];
    unsigned int history_next;
    unsigned int history_count;

    void *frames[DEMO_LIMIT];
    unsigned int frame_count;

    const char *notice;
};

/* ============================================
 * Screen drawing utilities
 * ============================================ */

static void row_begin(struct screen_row *row)
{
    unsigned int i;

    for (i = 0; i < SCREEN_WIDTH; i++)
        row->text[i] = ' ';

    row->position = 0;
}

static void row_char(struct screen_row *row, char ch)
{
    if (row->position < SCREEN_WIDTH)
        row->text[row->position++] = ch;
}

static void row_text(struct screen_row *row,
                     const char *text)
{
    while (*text && row->position < SCREEN_WIDTH)
        row_char(row, *text++);
}

static void row_uint(struct screen_row *row,
                     unsigned int value)
{
    char digits[10];
    unsigned int count = 0;

    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);

    while (count)
        row_char(row, digits[--count]);
}

static void row_column(struct screen_row *row,
                       unsigned int column)
{
    if (column < SCREEN_WIDTH)
        row->position = column;
}

static void row_bar(struct screen_row *row,
                    unsigned int percent,
                    unsigned int width)
{
    unsigned int i;
    unsigned int filled;

    if (percent > 100)
        percent = 100;

    filled = percent * width / 100;

    row_char(row, '[');

    for (i = 0; i < width; i++)
        row_char(row, i < filled ? '#' : '-');

    row_char(row, ']');
}

static void row_flush(struct screen_row *row,
                      unsigned int y,
                      unsigned char fg,
                      unsigned char bg)
{
    unsigned int x;

    for (x = 0; x < SCREEN_WIDTH; x++)
        fb_put_at(x, y, row->text[x], fg, bg);
}

static void draw_text(unsigned int y,
                      const char *text,
                      unsigned char fg,
                      unsigned char bg)
{
    struct screen_row row;

    row_begin(&row);
    row_text(&row, text);
    row_flush(&row, y, fg, bg);
}

/* ============================================
 * CPU activity history
 * ============================================ */

static void history_add(struct monitor *monitor,
                        unsigned int cpu)
{
    monitor->history[monitor->history_next] = cpu;

    monitor->history_next =
        (monitor->history_next + 1) % HISTORY_LENGTH;

    if (monitor->history_count < HISTORY_LENGTH)
        monitor->history_count++;
}

static void draw_history(const struct monitor *monitor)
{
    struct screen_row row;
    unsigned int level;
    unsigned int i;
    unsigned int index;
    unsigned int threshold;

    draw_text(16,
              " CPU HISTORY - Up to 20 one-second samples",
              11, 0);

    for (level = 0; level < 4; level++) {
        row_begin(&row);

        threshold = 100 - level * 25;

        row_uint(&row, threshold);
        row_text(&row, "% | ");

        row_column(&row, 8);

        for (i = 0; i < HISTORY_LENGTH; i++) {
            if (i < HISTORY_LENGTH - monitor->history_count) {
                row_text(&row, "   ");
                continue;
            }

            index = (
                monitor->history_next +
                HISTORY_LENGTH -
                monitor->history_count +
                i -
                (HISTORY_LENGTH - monitor->history_count)
            ) % HISTORY_LENGTH;

            if (monitor->history[index] >= threshold)
                row_text(&row, "## ");
            else if (level == 3 &&
                     monitor->history[index] > 0)
                row_text(&row, ".. ");
            else
                row_text(&row, "   ");
        }

        row_flush(&row, 17 + level, 10, 0);
    }
}

/* ============================================
 * Main dashboard rendering
 * ============================================ */

static void draw_dashboard(
    const struct monitor *monitor,
    const struct scheduler_snapshot *snapshot
)
{
    struct screen_row row;
    struct pmm_stats memory;

    unsigned int percent = 0;
    unsigned int elapsed = timer_get_seconds();
    unsigned int i;

    pmm_get_stats(&memory);

    if (memory.managed)
        percent =
            memory.allocated * 100 / memory.managed;

    draw_text(
        0,
        " AMAH OS v2.0                  REAL-TIME TASK MANAGER",
        15, 1
    );

    draw_text(
        1,
        " Live kernel statistics | Refresh: approximately 1 second",
        7, 0
    );

    row_begin(&row);
    row_text(&row, " Uptime: ");
    row_uint(&row, elapsed / 3600);
    row_text(&row, "h ");
    row_uint(&row, (elapsed / 60) % 60);
    row_text(&row, "m ");
    row_uint(&row, elapsed % 60);
    row_text(&row, "s");

    row_column(&row, 44);
    row_text(&row, "Timer: 100 Hz");
    row_flush(&row, 3, 11, 0);

    row_begin(&row);
    row_text(&row, " CPU usage: ");
    row_uint(&row, snapshot->cpu_percent);
    row_text(&row, "% ");

    if (!snapshot->sample_ready)
        row_text(&row, "(initial sample) ");

    row_column(&row, 40);
    row_bar(&row, snapshot->cpu_percent, 30);
    row_flush(&row, 4, 11, 0);

    row_begin(&row);
    row_text(&row, " RAM allocated: ");
    row_uint(&row, memory.allocated * 4);
    row_text(&row, " KiB");

    row_column(&row, 40);
    row_bar(&row, percent, 30);
    row_flush(&row, 5, 10, 0);

    row_begin(&row);
    row_text(&row, " Managed RAM: ");
    row_uint(&row, memory.managed * 4);
    row_text(&row, " KiB");

    row_column(&row, 40);
    row_text(&row, "Free: ");
    row_uint(&row, memory.available * 4);
    row_text(&row, " KiB");
    row_flush(&row, 6, 10, 0);

    row_begin(&row);
    row_text(&row, " Context switches: ");
    row_uint(&row, snapshot->switches);

    row_column(&row, 40);
    row_text(&row, "Ticks: ");
    row_uint(&row, snapshot->ticks);
    row_flush(&row, 7, 7, 0);

    row_begin(&row);
    row_text(&row, " Idle/waiting samples: ");
    row_uint(&row, snapshot->idle_ticks);
    row_flush(&row, 8, 7, 0);

    row_begin(&row);
    row_text(&row, " ID");
    row_column(&row, 5);
    row_text(&row, "TASK");
    row_column(&row, 17);
    row_text(&row, "STATE");
    row_column(&row, 32);
    row_text(&row, "TICKS");
    row_column(&row, 45);
    row_text(&row, "SWITCHES");
    row_column(&row, 58);
    row_text(&row, "WORK");
    row_flush(&row, 10, 15, 1);

    for (i = 0; i < SCHEDULER_TASK_COUNT; i++) {
        const struct task_snapshot *task =
            &snapshot->tasks[i];

        row_begin(&row);

        row_column(&row, 1);
        row_uint(&row, i);

        row_column(&row, 5);
        row_text(&row, task->name);

        row_column(&row, 17);
        row_text(&row, task->state);

        row_column(&row, 32);
        row_uint(&row, task->runtime);

        row_column(&row, 45);
        row_uint(&row, task->switches);

        row_column(&row, 58);
        row_uint(&row, task->work);

        row_flush(&row, 11 + i, 7, 0);
    }

    draw_history(monitor);

    row_begin(&row);
    row_text(&row, " Demo allocation: ");
    row_uint(&row, monitor->frame_count * 4);
    row_text(&row, " KiB | ");
    row_text(&row, monitor->notice);
    row_flush(&row, 21, 14, 0);

    draw_text(
        22,
        " [A] Allocate 4 KiB  [F] Free 4 KiB  [Q] Exit",
        15, 1
    );

    draw_text(
        23,
        " CPU usage is sampled; RAM statistics cover allocator-managed frames.",
        8, 0
    );
}

/* ============================================
 * Interactive memory demonstration
 * ============================================ */

static void demo_allocate(struct monitor *monitor)
{
    void *address;

    if (monitor->frame_count == DEMO_LIMIT) {
        monitor->notice = "Demo limit reached";
        return;
    }

    address = pmm_alloc();

    if (!address) {
        monitor->notice = "Allocation failed";
        return;
    }

    monitor->frames[monitor->frame_count++] = address;
    monitor->notice = "Physical frame allocated";
}

static void demo_free(struct monitor *monitor)
{
    if (!monitor->frame_count) {
        monitor->notice = "No demo frames to release";
        return;
    }

    if (pmm_free(
        monitor->frames[monitor->frame_count - 1]
    )) {
        monitor->frame_count--;
        monitor->notice = "Physical frame released";
    } else {
        monitor->notice = "Release failed";
    }
}

/* ============================================
 * Task Manager application loop
 * ============================================ */

void task_manager_run(void)
{
    struct monitor monitor;
    struct scheduler_snapshot snapshot;

    unsigned int last_refresh;
    unsigned int refresh;
    unsigned int changed;
    unsigned int now;

    int running = 1;
    unsigned int i;
    unsigned int cleanup_errors = 0;

    unsigned char old_colour = fb_get_colour();
    char key;

    if (!scheduler_get_snapshot(&snapshot)) {
        kprintf("Task Manager requires an active scheduler.\n");
        return;
    }

    monitor.history_next = 0;
    monitor.history_count = 0;
    monitor.frame_count = 0;
    monitor.notice = "Ready";

    for (i = 0; i < HISTORY_LENGTH; i++)
        monitor.history[i] = 0;

    fb_set_colour(7, 0);
    fb_clear();

    fb_move(79, 24);

    last_refresh = timer_get_ticks();

    draw_dashboard(&monitor, &snapshot);

    while (running) {
        changed = 0;

        while (keyboard_try_getc(&key)) {
            if (key == 'q' || key == 'Q') {
                running = 0;
                break;
            }

            if (key == 'a' || key == 'A') {
                demo_allocate(&monitor);
                changed = 1;
            }

            if (key == 'f' || key == 'F') {
                demo_free(&monitor);
                changed = 1;
            }
        }

        if (!running)
            break;

        now = timer_get_ticks();

        refresh =
            (unsigned int)(now - last_refresh)
            >= TIMER_FREQUENCY;

        if (refresh || changed) {
            if (!scheduler_get_snapshot(&snapshot))
                break;

            if (refresh) {
                last_refresh = now;

                if (snapshot.sample_ready)
                    history_add(
                        &monitor,
                        snapshot.cpu_percent
                    );
            }

            draw_dashboard(&monitor, &snapshot);
        }

        /* Sleep between checks instead of busy-waiting. */
        scheduler_sleep(5);
    }

    /* Release every demonstration allocation on exit. */
    while (monitor.frame_count) {
        monitor.frame_count--;

        if (!pmm_free(monitor.frames[monitor.frame_count]))
            cleanup_errors++;
    }

    fb_set_colour(old_colour & 15, old_colour >> 4);
    fb_clear();

    kprintf("Task Manager closed.\n");

    if (cleanup_errors)
        klog(LOG_ERROR, "Demo memory cleanup failed");
    else
        klog(LOG_SUCCESS, "Demo memory released");
}
