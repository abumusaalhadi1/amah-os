# Worksheet 2 Part 1 — Starting a Tiny OS

| Information | Details |
|---|---|
| Module | Operating Systems |
| Module Code | UFCFWK-15-2 |
| Student Name | Md Abu Musa Al Hadi |
| Student ID | 25060302 |
| Worksheet | Worksheet 2 Part 1 |

## Table of Contents

- [Repository structure](#repository-structure)
- [Project Overview](#project-overview)
- [Part 1 — Building a Tiny Operating System](#part-1--building-a-tiny-operating-system)
  - [Task 1 — Starting a Tiny OS](#task-1--starting-a-tiny-os)
  - [Task 2 — Calling C Functions from Assembly](#task-2--calling-c-functions-from-assembly)
  - [Task 3 — Implementing a Framebuffer Driver](#task-3--implementing-a-framebuffer-driver)
- [Completed Tasks](#completed-tasks)
- [Advanced Features](#advanced-features)
  - [Automatic framebuffer scrolling](#automatic-framebuffer-scrolling)
  - [Signed integer conversion](#signed-integer-conversion)
  - [Framebuffer function reference](#framebuffer-function-reference)
- [Build verification](#build-verification)

## Repository structure

```text
Part 1/
  source/
    io.asm
    kmain.c
    link.ld
    loader.asm
  drivers/
    framebuffer.c
    framebuffer.h
  iso/
    boot/
      grub/
        menu.lst
        stage2_eltorito
  screenshots/
    01-project-structure.png
    02-loader-assembly.png
    03-nasm-compilation.png
    04-linker-script.png
    05-kernel-linking-1.png
    06-kernel-linking-2.png
    07-multiboot-kernel-build.png
    08-grub-configuration.png
    09-iso-creation.png
    10-grub-kernel-load.png
    11-eax-verification.png
    12-task2-loader-stack.png
    13-task2-c-functions.png
    14-task2-build.png
    15-task2-qemu-test.png
    16-task2-gdb-results.png
    17-task3-framebuffer-test.png
    18-task3-colour-cursor-test.png
    19-task3-framebuffer-scrolling.png
  Makefile
  README.md
```

Generated object files, ELF binaries and ISO images are omitted.

**Repository:** `worksheet2_25060302`  

## Project Overview

This repository contains my practical work for Worksheet 2 of the Operating Systems module.

The worksheet explores low-level operating system development using Assembly and C. The project progressively develops a small operating system, starting with a minimal bootable kernel and extending its functionality.

## Part 1 — Building a Tiny Operating System

### Task 1 — Starting a Tiny OS

The objective of this task was to create a minimal 32-bit kernel that can be loaded by GRUB using the Multiboot specification.

#### Implementation

- `source/loader.asm` contains the Assembly entry point and Multiboot header.
- `source/link.ld` defines the kernel entry point and memory layout.
- `iso/boot/grub/menu.lst` configures the GRUB boot menu.
- `Makefile` automates assembly, linking, ISO creation and running the operating system in QEMU.

The kernel writes the hexadecimal value `0xCAFEBABE` into the EAX register and then enters an infinite loop.

#### Building the Kernel

To build the operating system:

```bash
make
```

To run it using QEMU:

```bash
make run
```

#### Testing and Verification

GRUB successfully recognised and loaded the Multiboot kernel.

The QEMU CPU debug log (`logQ.txt`) was inspected to verify that the EAX register contained:

```text
EAX=cafebabe
```

This confirmed that the kernel executed the expected Assembly instruction.

#### Screenshots

**Project structure**

![Project structure](screenshots/01-project-structure.png)

**Assembly loader**

![Assembly loader](screenshots/02-loader-assembly.png)


**NASM compilation**

![NASM compilation](screenshots/03-nasm-compilation.png)

**Linker script**

![Linker script](screenshots/04-linker-script.png)

**Kernel linking**

![Kernel linking](screenshots/05-kernel-linking-1.png)

![Kernel linking result](screenshots/06-kernel-linking-2.png)

**Multiboot kernel build**

![Multiboot build](screenshots/07-multiboot-kernel-build.png)

**GRUB configuration**

![GRUB configuration](screenshots/08-grub-configuration.png)

**ISO creation**

![ISO creation](screenshots/09-iso-creation.png)

**GRUB loading the kernel**

![GRUB kernel load](screenshots/10-grub-kernel-load.png)

**EAX register verification**

![EAX verification](screenshots/11-eax-verification.png)

---

### Task 2 — Calling C Functions from Assembly

The objective of this task was to extend the kernel so that it could execute C functions called from the Assembly loader.

#### Implementation

The kernel was extended to support both Assembly and C source files.

The following changes were made:

- `source/loader.asm` was extended to initialise a stack and transfer control to the C kernel.
- `source/kmain.c` contains the C functions and their tests.
- `source/link.ld` was updated to organise the kernel's executable and writable memory sections.
- `Makefile` was extended to compile the C source, assemble the loader, link both object files and generate the bootable ISO.

#### Initialising the Stack

C functions require a valid stack for function calls and local data.

A 4 KB stack was reserved in the Assembly loader using `resb`:

```asm
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE
```

The stack pointer was then initialised:

```asm
mov esp, kernel_stack + KERNEL_STACK_SIZE
```

The stack grows towards lower memory addresses, so ESP is initially set to the end of the reserved stack region.

#### Transferring Control to C

The Assembly loader declares the C kernel function as an external symbol:

```asm
extern kmain
```

After initialising the stack, it calls the C function:

```asm
call kmain
```

This transfers execution from the Assembly loader to the C kernel.

#### C Functions Implemented

Three C functions were implemented.

**1. Sum of three numbers**

```c
int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}
```

This function adds three integer arguments and returns their sum.

**2. Multiplication of two numbers**

```c
int multiply_two(int a, int b)
{
    return a * b;
}
```

This function multiplies two integers.

**3. Even number check**

```c
int is_even(int number)
{
    return (number & 1) == 0;
}
```

This function uses a bitwise AND operation to determine whether an integer is even.

#### Testing and Verification

The functions were called from `kmain()` and their results were stored in volatile global variables so that they could be inspected during debugging.

The following test cases were used:

| Function | Input | Expected result |
|---|---|---:|
| `sum_of_three` | 1, 2, 3 | 6 |
| `multiply_two` | 4, 5 | 20 |
| `is_even` | 8 | 1 |
| `is_even` | 7 | 0 |

GDB was used to inspect the results stored in memory after the C functions executed.

All four results matched the expected values, confirming that the C functions executed correctly.

The updated ISO was also tested using QEMU. GRUB successfully recognised and loaded the kernel.

#### Screenshots

**Assembly stack initialisation**

![Task 2 loader stack](screenshots/12-task2-loader-stack.png)

**C functions implementation**

![Task 2 C functions](screenshots/13-task2-c-functions.png)

**Successful build**

![Task 2 build](screenshots/14-task2-build.png)

**QEMU boot test**

![Task 2 QEMU test](screenshots/15-task2-qemu-test.png)

**GDB function results**

![Task 2 GDB results](screenshots/16-task2-gdb-results.png)

---
### Task 3 — Implementing a Framebuffer Driver

The objective of this task was to implement a basic framebuffer driver that allows the kernel to display text, control the cursor, change text colours and clear the screen.

#### Framebuffer Overview

The implementation uses the VGA text-mode framebuffer, located at memory address `0x000B8000`.

The display has:
- 80 columns.
- 25 rows.
- Two bytes per character cell: one for the character and one for its colour attribute.

#### Implementation

The following files were added:

- `drivers/framebuffer.h` — declares the framebuffer functions.
- `drivers/framebuffer.c` — implements the framebuffer driver.
- `source/io.asm` — provides the Assembly `outb` function for writing data to I/O ports.

The Makefile was updated to compile and link the new driver and Assembly helper.

#### Framebuffer Functions

The driver provides the following functions:

| Function | Purpose |
|---|---|
| `fb_move(x, y)` | Moves the cursor to a specified column and row. |
| `fb_set_colour(fg, bg)` | Sets the foreground and background colours. |
| `fb_clear()` | Clears the framebuffer and resets the cursor. |
| `fb_write(buf, len)` | Writes a string to the framebuffer. |
| `fb_write_number(number)` | Converts an integer into text and displays it. |

The write function advances the cursor automatically. When the cursor reaches the bottom of the display, the driver scrolls the existing text upwards.

#### Cursor Control and I/O Ports

The VGA cursor is controlled through two I/O ports:

- `0x3D4` — cursor command port.
- `0x3D5` — cursor data port.

The Assembly `outb` function sends data to these ports. The C driver uses it to update the hardware cursor position.

#### Testing and Verification

The framebuffer driver was tested in QEMU using Curses display mode.

The tests verified:

- Clearing the display and writing text.
- Displaying the operating-system heading.
- Printing the results of the Task 2 C functions.
- Moving the cursor to specified positions.
- Changing the text colour.
- Scrolling when output reaches the bottom of the screen.

The tests produced the expected output.

#### Screenshots

**Main framebuffer output**

![Task 3 framebuffer test](screenshots/17-task3-framebuffer-test.png)

**Colour and cursor positioning**

![Task 3 colour and cursor test](screenshots/18-task3-colour-cursor-test.png)

**Framebuffer scrolling**

![Task 3 scrolling test](screenshots/19-task3-framebuffer-scrolling.png)

---
## Completed Tasks

- [x] Task 1 — Starting a Tiny OS
- [x] Task 2 — Calling C Functions from Assembly
- [x] Task 3 — Framebuffer Driver
- [x] Task 4 — Complete documentation and final review

## Advanced Features

### Automatic framebuffer scrolling

When the cursor reaches the end of the VGA text screen,
existing rows are copied upward and the last row is cleared.
This preserves earlier output instead of clearing the entire screen.

Source: [`drivers/framebuffer.c`](drivers/framebuffer.c)

```c
static void fb_scroll(void)
{
    unsigned int i;

    for (i = 0; i < (FB_HEIGHT - 1) * FB_WIDTH * 2; i++)
    {
        framebuffer[i] = framebuffer[i + FB_WIDTH * 2];
    }

    for (i = (FB_HEIGHT - 1) * FB_WIDTH;
         i < FB_HEIGHT * FB_WIDTH; i++)
    {
        framebuffer[i * 2] = ' ';
        framebuffer[i * 2 + 1] = colour;
    }
```


### Signed integer conversion

Negative integer magnitudes are converted using unsigned
arithmetic to avoid signed overflow, including INT_MIN.

Source: [`drivers/framebuffer.c`](drivers/framebuffer.c)

```c
if (number < 0)
{
    fb_write("-", 1);
    value = 0u - (unsigned int)number;
}
else
{
    value = (unsigned int)number;
}

do
```


### Framebuffer function reference

| Function | Inputs | Purpose |
|---|---|---|
| fb_move | x and y | Bounded cursor positioning |
| fb_set_colour | Foreground and background | VGA colour attribute |
| fb_clear | None | Clears screen and resets cursor |
| fb_write | Buffer and length | Writes text with scrolling |
| fb_write_number | Signed integer | Converts integer to decimal |
| fb_scroll | None | Scrolls existing rows |
| fb_update_cursor | None | Updates hardware cursor |

All framebuffer functions above return void.

Part 1 is retained as the independent bootloader and
framebuffer foundation. Advanced multitasking and graphical
features are implemented in Part 2.

## Build verification

The final regression suite verified the Part 1 ELF format,
Multiboot header, symbol resolution and ISO generation.
The original runtime screenshots are retained above.
