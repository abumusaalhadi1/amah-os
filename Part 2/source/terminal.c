#include "terminal.h"
#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"

#define INPUT_SIZE 128

typedef void (*command_function)(char *arguments);

struct Command {
    const char *name;
    const char *description;
    command_function function;
};

static void command_help(char *arguments);
static void command_echo(char *arguments);
static void command_clear(char *arguments);
static void command_version(char *arguments);

static struct Command commands[] = {
    {"help", "Display available commands", command_help},
    {"echo", "Display a message", command_echo},
    {"clear", "Clear the terminal screen", command_clear},
    {"version", "Display OS version", command_version}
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
    write_text("Operating Systems - Worksheet 2 Part 2\n");
    write_text("Version 1.0\n");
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

    write_text("\nWelcome to the OS terminal!\n");
    write_text("Type 'help' to see available commands.\n\n");

    while (1) {
        write_text("os> ");

        if (readline(input, INPUT_SIZE) >= 0) {
            execute_command(input);
        }
    }
}
