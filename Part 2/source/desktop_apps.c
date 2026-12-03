#include "desktop_apps.h"
#include "scheduler.h"
#include "pmm.h"

#include "../drivers/graphics.h"
#include "../drivers/timer.h"

#define WHITE RGB(234, 242, 252)
#define CYAN RGB(54, 210, 230)
#define GREEN RGB(65, 220, 145)
#define MUTED RGB(148, 170, 190)
#define DARK RGB(12, 20, 32)
#define EDGE RGB(62, 85, 110)
#define RED RGB(240, 95, 105)

/* Shared application utilities. */

static unsigned int length(const char *s)
{
    unsigned int n = 0;

    while (s[n])
        n++;

    return n;
}

static int equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }

    return *a == *b;
}

static int prefix(const char *s, const char *p)
{
    while (*p) {
        if (*s++ != *p++)
            return 0;
    }

    return 1;
}

static void copy(char *out, const char *in,
                 unsigned int capacity)
{
    unsigned int i = 0;

    while (in[i] && i + 1 < capacity) {
        out[i] = in[i];
        i++;
    }

    out[i] = '\0';
}

static void uint_text(char *out, unsigned int value)
{
    char reverse[10];
    unsigned int n = 0;
    unsigned int i;

    do {
        reverse[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);

    for (i = 0; i < n; i++)
        out[i] = reverse[n - i - 1];

    out[n] = '\0';
}

static void int_text(char *out, int value)
{
    if (value < 0) {
        *out++ = '-';
        uint_text(out, 0u - (unsigned int)value);
    } else {
        uint_text(out, (unsigned int)value);
    }
}

static void append(char *out, const char *text,
                   unsigned int capacity)
{
    unsigned int n = length(out);

    if (n < capacity)
        copy(out + n, text, capacity - n);
}

static void number(int x, int y, unsigned int value,
                   unsigned int colour)
{
    char text[11];

    uint_text(text, value);
    gfx_text(x, y, text, colour, 1);
}

static void button(int x, int y, int w, int h,
                   const char *label)
{
    gfx_rect(x, y, w, h, RGB(36, 85, 125));
    gfx_border(x, y, w, h, EDGE);
    gfx_text(x + 8, y + 5, label, WHITE, 1);
}

/* ============================================
 * Graphical terminal
 * ============================================ */

#define TERM_ROWS 7
#define TERM_COLS 42

static char terminal_lines[TERM_ROWS][TERM_COLS + 1];
static char terminal_input[TERM_COLS - 1];

static unsigned int terminal_count;
static unsigned int terminal_length;
static int terminal_started;

static void terminal_log(const char *text)
{
    unsigned int i;

    if (terminal_count == TERM_ROWS) {
        for (i = 1; i < TERM_ROWS; i++)
            copy(terminal_lines[i - 1],
                 terminal_lines[i], TERM_COLS + 1);

        terminal_count--;
    }

    copy(terminal_lines[terminal_count++],
         text, TERM_COLS + 1);
}

static void terminal_value(const char *label,
                           unsigned int value,
                           const char *suffix)
{
    char line[TERM_COLS + 1];
    char digits[11];

    copy(line, label, sizeof(line));
    uint_text(digits, value);

    append(line, digits, sizeof(line));
    append(line, suffix, sizeof(line));

    terminal_log(line);
}

static void terminal_start(void)
{
    if (!terminal_started) {
        terminal_log("Amah OS graphical terminal");
        terminal_log("Type help for available commands.");
        terminal_started = 1;
    }
}

static void terminal_execute(void)
{
    struct pmm_stats memory;
    struct scheduler_snapshot snapshot;
    char line[TERM_COLS + 1];

    copy(line, "> ", sizeof(line));
    append(line, terminal_input, sizeof(line));

    terminal_log(line);

    if (equal(terminal_input, "help")) {
        terminal_log("help version uptime mem");
        terminal_log("tasks cpu echo clear");
    }
    else if (equal(terminal_input, "version")) {
        terminal_log("Amah OS v2.0 - x86");
    }
    else if (equal(terminal_input, "uptime")) {
        terminal_value("Uptime: ",
                       timer_get_seconds(), " s");
    }
    else if (equal(terminal_input, "mem")) {
        pmm_get_stats(&memory);

        terminal_value("Managed: ",
                       memory.managed * 4, " KiB");

        terminal_value("Allocated: ",
                       memory.allocated * 4, " KiB");

        terminal_value("Free: ",
                       memory.available * 4, " KiB");
    }
    else if (equal(terminal_input, "cpu") ||
             equal(terminal_input, "tasks")) {

        if (scheduler_get_snapshot(&snapshot)) {
            if (equal(terminal_input, "cpu")) {
                terminal_value("CPU usage: ",
                               snapshot.cpu_percent, "%");
            } else {
                unsigned int i;

                for (i = 0; i < SCHEDULER_TASK_COUNT; i++) {
                    copy(line, snapshot.tasks[i].name,
                         sizeof(line));

                    append(line, ": ", sizeof(line));

                    append(line, snapshot.tasks[i].state,
                           sizeof(line));

                    terminal_log(line);
                }
            }

            terminal_value("Context switches: ",
                           snapshot.switches, "");
        } else {
            terminal_log("Scheduler unavailable.");
        }
    }
    else if (prefix(terminal_input, "echo ")) {
        terminal_log(terminal_input + 5);
    }
    else if (equal(terminal_input, "clear")) {
        terminal_count = 0;
    }
    else if (terminal_input[0]) {
        terminal_log("Unknown command. Type help.");
    }

    terminal_length = 0;
    terminal_input[0] = '\0';
}

static void terminal_key(char key)
{
    terminal_start();

    if (key == '\n') {
        terminal_execute();
    }
    else if (key == '\b') {
        if (terminal_length)
            terminal_input[--terminal_length] = '\0';
    }
    else if (key >= ' ' && key <= '~' &&
             terminal_length + 1 < sizeof(terminal_input)) {

        terminal_input[terminal_length++] = key;
        terminal_input[terminal_length] = '\0';
    }
}

static void draw_terminal(int x, int y)
{
    unsigned int i;
    char prompt[TERM_COLS + 1];

    terminal_start();

    gfx_rect(x, y, 340, 170, DARK);

    for (i = 0; i < terminal_count; i++) {
        gfx_text(x + 4, y + 5 + (int)i * 19,
                 terminal_lines[i], WHITE, 1);
    }

    copy(prompt, "> ", sizeof(prompt));
    append(prompt, terminal_input, sizeof(prompt));

    gfx_text(x + 4, y + 148, prompt, GREEN, 1);

    gfx_text(x + 4 + (int)length(prompt) * 8,
             y + 148, "_", CYAN, 1);

    gfx_text(x, y + 180,
             "Live kernel commands | F1-F5 to switch",
             MUTED, 1);
}

/* ============================================
 * Integer calculator
 * ============================================ */

static char expression[24];
static char calculation[24] = "Ready";
static unsigned int expression_length;

static int operand(const char **p, int *value)
{
    int result = 0;
    unsigned int count = 0;

    while (**p >= '0' && **p <= '9') {
        if (count == 4)
            return 0;

        result = result * 10 + (**p - '0');
        (*p)++;
        count++;
    }

    if (!count)
        return 0;

    *value = result;
    return 1;
}

static void calculate(void)
{
    const char *p = expression;
    int a, b, result;
    char op;

    if (!operand(&p, &a) || !*p)
        goto invalid;

    op = *p++;

    if (!operand(&p, &b) || *p)
        goto invalid;

    switch (op) {
        case '+': result = a + b; break;
        case '-': result = a - b; break;
        case '*': result = a * b; break;

        case '/':
            if (!b) {
                copy(calculation, "Division by zero",
                     sizeof(calculation));
                return;
            }

            result = a / b;
            break;

        default:
            goto invalid;
    }

    int_text(calculation, result);
    return;

invalid:
    copy(calculation, "Invalid expression",
         sizeof(calculation));
}

static void calculator_key(char key)
{
    if (key == 'c' || key == 'C') {
        expression_length = 0;
        expression[0] = '\0';
        copy(calculation, "Ready", sizeof(calculation));
    }
    else if (key == '\n' || key == '=') {
        calculate();
    }
    else if (key == '\b') {
        if (expression_length)
            expression[--expression_length] = '\0';
    }
    else if (
        ((key >= '0' && key <= '9') ||
         key == '+' || key == '-' ||
         key == '*' || key == '/') &&
        expression_length < 9
    ) {
        expression[expression_length++] = key;
        expression[expression_length] = '\0';
    }
}

static void draw_calculator(int x, int y)
{
    gfx_rect(x, y, 216, 60, DARK);
    gfx_border(x, y, 216, 60, EDGE);

    gfx_text(x + 8, y + 6, expression, WHITE, 1);
    gfx_text(x + 8, y + 34, calculation, GREEN, 1);

    gfx_text(x, y + 70, "Operators: + - * /", CYAN, 1);
    gfx_text(x, y + 88, "Operands: 0-9999", MUTED, 1);

    button(x, y + 110, 100, 26, "Calculate");
    button(x + 112, y + 110, 104, 26, "Clear");
}

/* ============================================
 * Interactive physical memory laboratory
 * ============================================ */

#define LAB_LIMIT 16

static void *lab_frames[LAB_LIMIT];
static unsigned int lab_count;
static const char *lab_status = "Ready";

static void lab_allocate(void)
{
    void *address;

    if (lab_count == LAB_LIMIT) {
        lab_status = "Allocation limit reached";
        return;
    }

    address = pmm_alloc();

    if (!address) {
        lab_status = "Allocation failed";
        return;
    }

    lab_frames[lab_count++] = address;
    lab_status = "Physical frame allocated";
}

static void lab_release(void)
{
    if (!lab_count) {
        lab_status = "Nothing to release";
        return;
    }

    if (pmm_free(lab_frames[lab_count - 1])) {
        lab_count--;
        lab_status = "Physical frame released";
    } else {
        lab_status = "Release failed";
    }
}

static void lab_cleanup(void)
{
    while (lab_count) {
        if (!pmm_free(lab_frames[lab_count - 1])) {
            lab_status = "Cleanup failed";
            return;
        }

        lab_count--;
    }

    lab_status = "All demo frames released";
}

static void draw_memory_lab(int x, int y)
{
    struct pmm_stats stats;
    unsigned int i;

    pmm_get_stats(&stats);

    gfx_text(x, y, "Physical memory laboratory", CYAN, 1);

    gfx_text(x, y + 23, "Demo KiB:", WHITE, 1);
    number(x + 88, y + 23, lab_count * 4, GREEN);

    gfx_text(x + 138, y + 23, "Total:", WHITE, 1);
    number(x + 194, y + 23,
           stats.allocated * 4, GREEN);

    for (i = 0; i < LAB_LIMIT; i++) {
        int px = x + (int)i * 16;

        gfx_rect(px, y + 48, 13, 22,
                 i < lab_count ? GREEN : DARK);

        gfx_border(px, y + 48, 13, 22, EDGE);
    }

    gfx_text(x, y + 82, lab_status, MUTED, 1);

    button(x, y + 108, 112, 26, "Allocate");
    button(x + 126, y + 108, 112, 26, "Release");
}

/* ============================================
 * Shared desktop application interface
 * ============================================ */

void apps_draw(int id, int x, int y)
{
    if (id == APP_TERMINAL)
        draw_terminal(x, y);
    else if (id == APP_CALCULATOR)
        draw_calculator(x, y);
    else if (id == APP_MEMORY)
        draw_memory_lab(x, y);
}

void apps_key(int id, char key)
{
    if (id == APP_TERMINAL)
        terminal_key(key);
    else if (id == APP_CALCULATOR)
        calculator_key(key);
    else if (id == APP_MEMORY) {
        if (key == 'a' || key == 'A')
            lab_allocate();
        else if (key == 'f' || key == 'F')
            lab_release();
    }
}

void apps_click(int id, int x, int y)
{
    if (id == APP_CALCULATOR &&
        y >= 110 && y < 136) {

        if (x >= 0 && x < 100)
            calculate();
        else if (x >= 112 && x < 216)
            calculator_key('c');
    }

    if (id == APP_MEMORY &&
        y >= 108 && y < 134) {

        if (x >= 0 && x < 112)
            lab_allocate();
        else if (x >= 126 && x < 238)
            lab_release();
    }
}

void apps_close(int id)
{
    if (id == APP_MEMORY)
        lab_cleanup();
}
