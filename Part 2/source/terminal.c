#include "terminal.h"
#include "kernel.h"
#include "pmm.h"
#include "scheduler.h"
#include "task_manager.h"
#include "graphics_demo.h"
#include "desktop.h"
#include "../drivers/timer.h"
#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"

#define INPUT_SIZE 128

typedef void (*command_function)(char *arguments);

struct Command {
    const char *name;
    const char *description;
    command_function function;
};

static void command_sysinfo(char *arguments);
static void command_format_test(char *arguments);
static void command_panic_test(char *arguments);
static void command_uptime(char *arguments);
static void command_ticks(char *arguments);
static void command_history(char *arguments);
static const char *complete_command(const char *prefix);
static void command_mem(char *arguments);
static void command_memtest(char *arguments);
static void command_tasks(char *arguments);
static void command_taskmgr(char *arguments);
static void command_gfx(char *arguments);
static void command_desktop(char *arguments);
static void command_help(char *arguments);
static void command_echo(char *arguments);
static void command_clear(char *arguments);
static void command_version(char *arguments);

static struct Command commands[] = {
    {"help", "Display available commands", command_help},
    {"echo", "Display a message", command_echo},
    {"clear", "Clear the terminal screen", command_clear},
    {"version", "Display OS version", command_version},
    {"sysinfo", "Display processor information", command_sysinfo},
    {"format-test", "Test formatted output", command_format_test},
    {"panic-test", "Trigger diagnostic breakpoint", command_panic_test},
    {"uptime", "Display system uptime", command_uptime},
    {"ticks", "Display hardware timer ticks", command_ticks},
    {"history", "Display recent commands", command_history},
    {"mem", "Display physical memory statistics", command_mem},
    {"memtest", "Test physical memory allocation", command_memtest},
    {"tasks", "Display scheduler statistics", command_tasks},
    {"taskmgr", "Open real-time Task Manager", command_taskmgr},
    {"gfx", "Launch pixel graphics demonstration", command_gfx},
    {"desktop", "Launch Amah OS graphical desktop", command_desktop}
};

static unsigned int command_count =
    sizeof(commands) / sizeof(commands[0]);

static void write_text(const char *text)
{
    unsigned int length = 0;

    while (text[length] != '\0') {
        length++;
    }

    fb_write(text, length);
}

static int strings_equal(const char *a, const char *b)
{
    unsigned int i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }

    return a[i] == '\0' && b[i] == '\0';
}

static void command_help(char *arguments)
{
    unsigned int i;

    (void)arguments;

    write_text("Available commands:\n");

    for (i = 0; i < command_count; i++) {
        write_text("  ");
        write_text(commands[i].name);
        write_text(" - ");
        write_text(commands[i].description);
        write_text("\n");
    }
}

static void command_echo(char *arguments)
{
    write_text(arguments);
    write_text("\n");
}

static void command_clear(char *arguments)
{
    (void)arguments;
    fb_clear();
}

static void command_version(char *arguments)
{
    (void)arguments;
    write_text("Amah OS\n");
    write_text("Version 2.0\n");
}

static void execute_command(char *input)
{
    char *command = input;
    char *arguments;
    unsigned int i;

    while (*command == ' ') {
        command++;
    }

    if (*command == '\0') {
        return;
    }

    arguments = command;

    while (*arguments != '\0' && *arguments != ' ') {
        arguments++;
    }

    if (*arguments == ' ') {
        *arguments = '\0';
        arguments++;

        while (*arguments == ' ') {
            arguments++;
        }
    }

    for (i = 0; i < command_count; i++) {
        if (strings_equal(command, commands[i].name)) {
            commands[i].function(arguments);
            return;
        }
    }

    write_text("Unknown command: ");
    write_text(command);
    write_text("\nType 'help' to see available commands.\n");
}

void terminal_run(void)
{
    char input[INPUT_SIZE];

    keyboard_set_completion(complete_command);

    write_text("\nWelcome to Amah OS!\n");
    write_text("Type 'help' to see available commands.\n\n");

    while (1) {
        write_text("amah> ");

        if (readline(input, INPUT_SIZE) >= 0) {
            execute_command(input);
        }
    }
}


static void command_sysinfo(char *arguments)
{
    (void)arguments;
    kprintf("Amah OS - System information\n");
    cpu_info();
}

static void command_format_test(char *arguments)
{
    (void)arguments;

    kprintf("String: %s\n", "Amah OS");
    kprintf("Signed: %d\n", -12345);
    kprintf("Unsigned: %u\n", 4294967295u);
    kprintf("Hexadecimal: 0x%x\n", 0xCAFEBABEu);
    kprintf("Character: %c\n", 'A');
    kprintf("Minimum integer: %d\n", (-2147483647 - 1));
    kprintf("Percent: 100%%\n");
}

static void command_panic_test(char *arguments)
{
    (void)arguments;
    klog(LOG_WARNING, "Triggering breakpoint exception");
    __asm__ volatile ("int3");
}


static void command_uptime(char *arguments)
{
    unsigned int elapsed = timer_get_seconds();

    (void)arguments;

    kprintf("System uptime: %u h %u m %u s\n",
            elapsed / 3600,
            (elapsed / 60) % 60,
            elapsed % 60);
}

static void command_ticks(char *arguments)
{
    (void)arguments;

    kprintf("Timer frequency: approximately %u Hz\n",
            TIMER_FREQUENCY);

    kprintf("Total timer ticks: %u\n",
            timer_get_ticks());
}

static void command_history(char *arguments)
{
    unsigned int i;

    (void)arguments;

    kprintf("Recent commands:\n");

    for (i = 0; i < keyboard_history_count(); i++)
        kprintf("%u. %s\n", i + 1,
                keyboard_history_get(i));
}

static const char *complete_command(const char *prefix)
{
    unsigned int i;
    unsigned int j;
    const char *match = 0;

    if (!prefix[0])
        return 0;

    for (i = 0; i < command_count; i++) {
        const char *name = commands[i].name;

        j = 0;

        while (prefix[j] && name[j] &&
               prefix[j] == name[j])
            j++;

        if (!prefix[j]) {
            /* Only complete unambiguous prefixes. */
            if (match)
                return 0;

            match = name;
        }
    }

    return match;
}


static void command_mem(char *arguments)
{
    (void)arguments;
    pmm_report();
}

static void command_memtest(char *arguments)
{
    (void)arguments;
    pmm_test();
}

static void command_tasks(char *arguments)
{
    (void)arguments;
    scheduler_report();
}


static void command_taskmgr(char *arguments)
{
    (void)arguments;
    task_manager_run();
}


static void command_gfx(char *arguments)
{
    (void)arguments;
    graphics_demo_run();
}


static void command_desktop(char *arguments)
{
    (void)arguments;
    desktop_run();
}
