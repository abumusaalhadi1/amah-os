# Operating Systems — Worksheet 2, Part 2

## Overview

This part of Worksheet 2 extends the operating system kernel with keyboard input, an input buffer API, and a basic command-line terminal.

The implementation uses C and x86 Assembly. It builds on the kernel and framebuffer functionality developed in Part 1.

## Features

### Task 1 — Display Keyboard Input

Keyboard input is handled through the keyboard interrupt.

The implementation:

- Reads keyboard scan codes.
- Converts supported scan codes into ASCII characters.
- Supports normal character input and Shift.
- Handles Backspace.
- Handles Enter.

### Task 2 — Input Buffer API

A circular keyboard buffer stores characters received from the keyboard.

The input API provides:

- `keyboard_buffer_put()` — adds a character to the keyboard buffer.
- `getc()` — retrieves one character from the buffer, waiting when the buffer is empty.
- `keyboard_getc()` — provides the underlying keyboard character retrieval function.
- `readline()` — reads a line of input until Enter and stores it in a caller-provided buffer.

The implementation uses a fixed-size circular buffer of 128 characters. The buffer uses head and tail positions to manage character storage and retrieval.

`readline()` reserves space for the terminating null character and prevents input from exceeding the supplied capacity. Backspace removes the previous character, while Enter completes the input line.

### Task 3 — Terminal

A basic command-line terminal provides a prompt and accepts commands from the user.

The terminal:

- Displays the `os>` prompt.
- Reads input until Enter is pressed.
- Separates the command from its arguments.
- Uses a command table to identify and execute commands.
- Displays a message when an unknown command is entered.

The available commands are:

| Command | Description |
|---|---|
| `help` | Displays the available commands. |
| `echo` | Displays the supplied message. |
| `clear` | Clears the terminal screen. |
| `version` | Displays the operating system version. |

## Building and Running

From the repository root, run:

```bash
make -C "Part 2" clean
make -C "Part 2"
make -C "Part 2" run
```

The build process creates the kernel and bootable ISO image. The run target starts the operating system in the configured emulator.

## Testing

The implementation was tested by building and running Part 2 in the emulator.

The following functionality was checked:

- Keyboard character input.
- Backspace behaviour.
- Reading a line of input.
- Displaying the entered text.
- Listing available terminal commands.
- Executing `echo`, `clear`, and `version`.
- Handling unknown commands.

## Screenshots

### Input Buffer and Readline Test

![Input buffer and readline test](screenshots/20-input-buffer-readline-test.png)

### Terminal Commands Test

![Terminal commands test](screenshots/21-terminal-commands-test.png)

## Project Structure

```text
Part 2/
├── source/
│   ├── kmain.c
│   ├── terminal.c
│   ├── terminal.h
│   ├── io.asm
│   └── ...
├── drivers/
│   ├── keyboard.c
│   ├── keyboard.h
│   ├── framebuffer.c
│   ├── framebuffer.h
│   └── ...
├── iso/
├── screenshots/
├── Makefile
└── README.md
```

## Notes

The keyboard character mapping currently uses a US QWERTY layout. The terminal provides a basic command interface and is not a full shell.