# Worksheet 2 Part 2 — Inputs & Interrupts

| Information | Details |
|---|---|
| Module | Operating Systems |
| Module Code | UFCFWK-15-2 |
| Student Name | Md Abu Musa Al Hadi |
| Student ID | 25060302 |
| Worksheet | Worksheet 2 Part 2 |

## Table of Contents

- [Repository structure](#repository-structure)
- [Overview](#overview)
- [Features](#features)
  - [Task 1 — Display Keyboard Input](#task-1--display-keyboard-input)
  - [Task 2 — Input Buffer API](#task-2--input-buffer-api)
  - [Task 3 — Terminal](#task-3--terminal)
- [Building and Running](#building-and-running)
- [Testing](#testing)
- [Screenshots](#screenshots)
  - [Input Buffer and Readline Test](#input-buffer-and-readline-test)
  - [Terminal Commands Test](#terminal-commands-test)
- [Notes](#notes)
- [Advanced Features](#advanced-features)
  - [Kernel architecture](#kernel-architecture)
  - [Formatted output and kernel logging](#formatted-output-and-kernel-logging)
  - [CPU exceptions and kernel panic](#cpu-exceptions-and-kernel-panic)
  - [Hardware timer and system uptime](#hardware-timer-and-system-uptime)
  - [Advanced keyboard and command history](#advanced-keyboard-and-command-history)
  - [Physical memory management](#physical-memory-management)
  - [Preemptive round-robin multitasking](#preemptive-round-robin-multitasking)
  - [Real-time Task Manager](#real-time-task-manager)
  - [Pixel-based graphics engine](#pixel-based-graphics-engine)
  - [PS/2 mouse driver](#ps2-mouse-driver)
  - [Graphical desktop and window manager](#graphical-desktop-and-window-manager)
  - [Desktop applications](#desktop-applications)
  - [Running Amah OS v2.0](#running-amah-os-v20)
  - [Automated regression testing](#automated-regression-testing)
  - [Advanced testing screenshots](#advanced-testing-screenshots)

## Repository structure

```text
Part 2/
  source/
    cpu.h
    desktop.c
    desktop.h
    desktop_apps.c
    desktop_apps.h
    graphics_demo.c
    graphics_demo.h
    io.asm
    io.h
    kernel.c
    kernel.h
    kmain.c
    link.ld
    loader.asm
    pmm.c
    pmm.h
    scheduler.c
    scheduler.h
    task_manager.c
    task_manager.h
    terminal.c
    terminal.h
  drivers/
    exception_asm.asm
    framebuffer.c
    framebuffer.h
    graphics.c
    graphics.h
    hardware_interrupt_enabler.asm
    hardware_interrupt_enabler.h
    interrupt_asm.asm
    interrupt_handlers.asm
    interrupts.c
    interrupts.h
    keyboard.c
    keyboard.h
    mouse.c
    mouse.h
    pic.c
    pic.h
    timer.c
    timer.h
    types.h
  iso/
    boot/
      grub/
        menu.lst
        stage2_eltorito
  screenshots/
    20-input-buffer-readline-test.png
    21-terminal-commands-test.png
    advanced/01-amah-os-boot.png
    advanced/02-kernel-formatted-output.png
    advanced/03-kernel-panic.png
    advanced/04-hardware-timer.png
    advanced/05-terminal-history.png
    advanced/06-memory-and-multitasking.png
    advanced/07-realtime-task-manager.png
    advanced/08-graphics-engine.png
    advanced/09-amah-os-desktop.png
    advanced/10-desktop-applications.png
  Makefile
  README.md
```

Generated object files, ELF binaries and ISO images are omitted.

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

## Notes

The keyboard character mapping currently uses a US QWERTY layout. The terminal provides a basic command interface and is not a full shell.

## Advanced Features

Amah OS v2.0 extends the original interrupt-driven terminal
into a graphical, preemptively multitasking 32-bit x86 OS.

### Kernel architecture

```mermaid
flowchart TD
    GRUB --> Loader
    Loader --> Kernel
    Kernel --> IDT
    Kernel --> MemoryManager
    IDT --> Timer
    IDT --> Keyboard
    IDT --> Mouse
    IDT --> Exceptions
    Timer --> Scheduler
    MemoryManager --> Scheduler
    Scheduler --> Shell
    Scheduler --> Workers
    Scheduler --> Idle
    Scheduler --> TaskManager
    MemoryManager --> TaskManager
    Shell --> Graphics
    Graphics --> Desktop
    Desktop --> Applications
    TaskManager --> Desktop
```

The loader preserves the Multiboot information, establishes
the kernel stack and transfers control from assembly to C.

Source: [`source/loader.asm`](source/loader.asm)

```nasm
cli
cld
mov esp, kernel_stack + KERNEL_STACK_SIZE
and esp, -16

; Pass Multiboot magic and information pointer.
sub esp, 8
push ebx
push eax

; Keep the Task 1 verification value
mov eax, 0xCAFEBABE

```


### Formatted output and kernel logging

The custom formatting system supports %s, %d, %u, %x,
%c and %% without using the standard C library.
Unsigned arithmetic safely handles the minimum signed integer.

Source: [`source/kernel.c`](source/kernel.c)

```c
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
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `kprintf` | Format and variable arguments | void; formatted output |
| `write_unsigned` | Number and base | void; integer conversion |
| `write_string` | String pointer | void; string output |
| `klog` | Severity and message | void; colour-coded diagnostics |
| `cpuid` | Leaf and register pointers | void; retrieves CPU register values |
| `cpu_info` | None | void; reports processor information |

### CPU exceptions and kernel panic

Exception vectors 0–31 are registered in the IDT.
Assembly stubs normalise exception frames and pass the
exception number, error code and saved instruction pointer
to the C panic handler.

Source: [`drivers/exception_asm.asm`](drivers/exception_asm.asm)

```nasm
exception_common:
    cli
    pusha
    cld

    mov eax, [esp + 32]    ; exception vector
    mov edx, [esp + 36]    ; error code
    mov ecx, [esp + 40]    ; saved EIP

    push ecx
    push edx
    push eax
    call kernel_panic
```


The `kernel_panic(vector, error, eip)` function displays
diagnostics, disables interrupts and halts the CPU.
It does not return.

The `panic-test` command deliberately triggers a breakpoint
exception using the `int3` instruction.

### Hardware timer and system uptime

The PIT generates approximately 100 interrupts per second.
IRQ0 maps to interrupt vector 32. The timer maintains tick
and elapsed-second counters and drives the task scheduler.

Source: [`drivers/timer.c`](drivers/timer.c)

```c
    outb(PIT_COMMAND_PORT, 0x34);

    outb(PIT_CHANNEL_ZERO,
         (unsigned char)(divisor & 0xFF));

    outb(PIT_CHANNEL_ZERO,
         (unsigned char)((divisor >> 8) & 0xFF));
}
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `timer_init` | None | void; configures the PIT |
| `timer_interrupt` | None | void; advances timing counters |
| `timer_get_ticks` | None | Unsigned tick count |
| `timer_get_seconds` | None | Unsigned elapsed seconds |
| `irq_save` | None | Saved EFLAGS; disables interrupts |
| `irq_restore` | Saved flags | void; restores interrupt-enable state |

Uptime represents nominal guest timer time, not precision
wall-clock time.

### Advanced keyboard and command history

The keyboard driver handles extended scan codes and
separate Shift-key states.

An eight-entry circular history supports Up and Down
navigation, unfinished-line restoration and unique-prefix
Tab completion.

Source: [`drivers/keyboard.c`](drivers/keyboard.c)

```c
if (character == KEY_UP) {
    if (history_position > 0) {
        if (history_position == history_count)
            copy_line(draft, buffer,
                      HISTORY_LINE_SIZE);

        history_position--;

        length = replace_line(
            buffer, capacity, length,
            keyboard_history_get(history_position)
        );
    }

    continue;
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `keyboard_scan_code_to_ascii` | Scan code | Character, special key or zero |
| `keyboard_buffer_put` | Character | void; queues input and wakes the shell |
| `keyboard_getc` | None | Next character; blocks when empty |
| `keyboard_try_getc` | Output pointer | 1 on success, otherwise 0 |
| `readline` | Buffer and capacity | Input length or -1 |
| `keyboard_set_completion` | Callback | void; registers completion function |
| `keyboard_history_count` | None | Stored history count |
| `keyboard_history_get` | Index | Command pointer or null |
| `history_record` | Input line | void; stores command in history |
| `replace_line` | Buffer, capacity, length, replacement | New input length |
| `complete_command` | Prefix | Unique matching command or null |

### Physical memory management

The physical memory manager reads GRUB's Multiboot memory
information. Separate usable and allocated bitmaps track
4 KiB physical frames.

Reserved regions, low memory and the kernel image are
excluded from allocation.

Source: [`source/pmm.c`](source/pmm.c)

```c
for (frame = 256; frame < FRAME_COUNT; frame++) {
    if (bit_test(usable, frame) &&
        !bit_test(allocated, frame)) {

        bit_set(allocated, frame);
        allocated_frames++;

        irq_restore(flags);
        return (void *)(frame * PAGE_SIZE);
    }
}

irq_restore(flags);
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `pmm_init` | Multiboot magic and information address | 1 on success, otherwise 0 |
| `read_memory_map` | Boot information and pass | Map validation result |
| `mark_range` | Base, length and availability | void; marks physical frames |
| `bit_test` | Bitmap and frame index | Current bit value |
| `bit_set` | Bitmap and frame index | void; sets a bit |
| `bit_clear` | Bitmap and frame index | void; clears a bit |
| `pmm_alloc` | None | Physical frame address or null |
| `pmm_free` | Physical address | 1 on release, otherwise 0 |
| `pmm_get_stats` | Statistics pointer | void; returns allocator counters |
| `pmm_report` | None | void; displays memory statistics |
| `pmm_test` | None | void; tests allocation and memory access |

The allocator manages addresses below 128 MiB. The
configured QEMU machine provides 32 MiB RAM.
Paging and separate virtual address spaces are not implemented.

### Preemptive round-robin multitasking

Four independent execution contexts are maintained:
Shell, Worker A, Worker B and Idle.

The background tasks receive individual physical stack
frames. The shell uses the kernel boot stack.

A timer interrupt saves registers, selects a runnable task
and switches to that task's saved stack.

Source: [`drivers/interrupt_asm.asm`](drivers/interrupt_asm.asm)

```nasm
push esp
call scheduler_tick

; EAX contains the selected task's saved stack.
mov esp, eax

popa
add esp, 8
iretd
```


The POPA instruction restores general-purpose registers.
IRETD restores the instruction pointer, code segment and flags.

| Function | Parameters | Return and purpose |
|---|---|---|
| `scheduler_init` | None | 1 on success, otherwise 0 |
| `scheduler_tick` | Saved stack pointer | Selected task's stack pointer |
| `scheduler_sleep` | Timer ticks | void; temporarily suspends task |
| `scheduler_wait_keyboard` | None | void; marks shell as waiting |
| `scheduler_wake_keyboard` | None | void; makes shell runnable |
| `scheduler_get_snapshot` | Snapshot pointer | 1 on success, otherwise 0 |
| `scheduler_report` | None | void; reports scheduler statistics |
| `task_entry` | None | Starts task workload; does not return |

The idle task uses HLT. Sleeping tasks become runnable
when their wake tick is reached.

CPU utilisation is estimated from active versus idle
and waiting timer samples. It is not cycle-accurate.
Tasks share the kernel address space and privilege level.

### Real-time Task Manager

The Task Manager displays genuine scheduler and memory
allocator statistics, including CPU utilisation, uptime,
context switches, task states and worker counters.

Source: [`source/task_manager.c`](source/task_manager.c)

```c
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

```


| Function | Parameters | Return and purpose |
|---|---|---|
| `task_manager_run` | None | void; runs interactive monitor |
| `draw_dashboard` | Monitor and scheduler snapshot | void; renders statistics |
| `history_add` | Monitor and CPU percentage | void; records history sample |
| `draw_history` | Monitor | void; draws CPU activity history |
| `demo_allocate` | Monitor | void; allocates physical frame |
| `demo_free` | Monitor | void; releases physical frame |

A allocates 4 KiB, F releases 4 KiB and Q exits.
Remaining demonstration allocations are released on exit.

### Pixel-based graphics engine

The graphics driver detects QEMU's Bochs-compatible VGA
adapter using PCI configuration space.

It configures a 640 x 480, 32-bit linear framebuffer.
Rendering uses a 1,228,800-byte software backbuffer,
which is copied to video memory during presentation.

Source: [`drivers/graphics.c`](drivers/graphics.c)

```c
    for (y = 0; y < GFX_HEIGHT; y++)
        for (x = 0; x < GFX_WIDTH; x++)
            video[y * pitch + x] =
                backbuffer[y * GFX_WIDTH + x];
}
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `gfx_init` | None | 1 on success, otherwise 0 |
| `find_framebuffer` | None | Physical framebuffer address or zero |
| `font_load` | None | void; copies VGA bitmap glyphs |
| `gfx_pixel` | x, y, colour | void; draws bounded pixel |
| `gfx_clear` | Colour | void; fills backbuffer |
| `gfx_rect` | Position, dimensions, colour | void; filled rectangle |
| `gfx_border` | Position, dimensions, colour | void; rectangle outline |
| `gfx_line` | Endpoints and colour | void; Bresenham line drawing |
| `gfx_text` | Position, string, colour, scale | void; bitmap font rendering |
| `gfx_present` | None | void; copies backbuffer to video memory |

The graphics driver targets QEMU standard VGA rather
than arbitrary physical graphics adapters.

### PS/2 mouse driver

The mouse communicates through the keyboard controller's
auxiliary port. IRQ12 maps to interrupt vector 44.

Three-byte packets provide button states and signed
relative movement.

Source: [`drivers/mouse.c`](drivers/mouse.c)

```c
if (packet[0] & 0x10)
    dx -= 256;

if (packet[0] & 0x20)
    dy -= 256;

mouse_x += dx;
mouse_y -= dy;
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `mouse_init` | None | 1 on success, otherwise 0 |
| `mouse_receive` | Packet byte | void; processes mouse data |
| `mouse_reset_position` | None | void; centres pointer |
| `mouse_get_state` | State pointer | void; returns mouse snapshot |

### Graphical desktop and window manager

Windows have independent positions, visibility states
and z-order. Selecting a window raises it to the front.

Source: [`source/desktop.c`](source/desktop.c)

```c
    for (i = position; i < APP_COUNT - 1; i++)
        z_order[i] = z_order[i + 1];

    z_order[APP_COUNT - 1] = id;
    front = id;
}

```


| Function | Parameters | Return and purpose |
|---|---|---|
| `desktop_run` | None | Runs desktop event loop |
| `open_window` | Application ID | void; raises window |
| `hide_window` | Application ID and state | void; minimises or closes window |
| `update_front` | None | void; identifies focused window |
| `handle_click` | Mouse coordinates | void; handles window controls |
| `render` | Scheduler and mouse snapshots | void; renders desktop |
| `sample_cpu` | CPU percentage | void; updates CPU chart |

The desktop supports fixed-size movable windows,
minimisation, closing and restoration through the taskbar.

### Desktop applications

| Application | Functionality |
|---|---|
| Task Manager | Live CPU chart, memory usage and task statistics |
| System Information | Kernel information and mouse packet count |
| Graphical Terminal | Supported kernel commands and output history |
| Calculator | Integer arithmetic and input validation |
| Memory Lab | Real physical memory allocation and release |

Source: [`source/desktop_apps.c`](source/desktop_apps.c)

```c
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
```


| Function | Parameters | Return and purpose |
|---|---|---|
| `apps_draw` | Application ID and position | void; draws application |
| `apps_key` | Application ID and key | void; handles keyboard input |
| `apps_click` | Application ID and coordinates | void; handles mouse input |
| `apps_close` | Application ID | void; performs cleanup |
| `terminal_execute` | None | void; interprets command |
| `calculate` | None | void; evaluates expression |
| `operand` | Input pointer and result pointer | Operand validation result |
| `lab_allocate` | None | void; allocates physical frame |
| `lab_release` | None | void; releases frame |
| `lab_cleanup` | None | void; releases remaining allocations |

The calculator accepts two non-negative operands from
0 to 9999, supports negative results and rejects division
by zero. Division uses integer arithmetic.

The Memory Lab supports sixteen demonstration frames
(64 KiB). Closing it releases remaining allocations.

Desktop applications share the kernel execution context;
they are not isolated user-mode processes.

### Running Amah OS v2.0

From the repository root:

```bash
make -C "Part 2"
make -C "Part 2" run
```

| Command | Description |
|---|---|
| help | List available commands |
| echo | Print text |
| clear | Clear screen |
| version | Display OS version |
| sysinfo | CPU information |
| format-test | Test formatted output |
| panic-test | Deliberately trigger kernel panic |
| uptime | Display elapsed time |
| ticks | Display timer ticks |
| history | List recent commands |
| mem | Memory statistics |
| memtest | Memory allocation tests |
| tasks | Task statistics |
| taskmgr | Text-mode Task Manager |
| gfx | Pixel graphics demonstration |
| desktop | Graphical desktop |

For headless graphical testing:

```bash
make -C "Part 2" run-gfx
```

Use QEMU monitor sendkey commands to enter desktop.
Restart QEMU to return to text mode.

The optional run-vnc target supports loopback VNC access
through an SSH tunnel. Live VNC viewing has not been tested.

| Shortcut | Action |
|---|---|
| F1 | Task Manager |
| F2 | System Information |
| F3 | Graphical Terminal |
| F4 | Calculator |
| F5 | Memory Lab |
| F6 | Minimise active window |
| F7 | Close active window |

### Automated regression testing

```bash
make -C "Part 1"
make -C "Part 2"
python3 tests/test_qemu.py
```

The [regression script](../tests/test_qemu.py) validates
both kernel builds and checks Part 2 runtime behaviour
using QEMU and actual guest memory.

| Result | Value |
|---|---|
| Total checks | 29 |
| Passed | 29 |
| Failed | 0 |
| Test suite success rate | 100% |

The successful run on CSCT Cloud covered formatting,
CPU detection, command completion, memory allocation,
timer progress, context switching, Task Manager cleanup,
graphical terminal output, calculator arithmetic,
division-by-zero rejection, Memory Lab cleanup,
graphics resolution and mouse packet processing.

These results describe the automated suite, not exhaustive
verification of every possible kernel behaviour.


### Advanced testing screenshots

**Kernel boot and initialisation**

![Kernel boot and initialisation](screenshots/advanced/01-amah-os-boot.png)

**Formatted output and CPU identification**

![Formatted output and CPU identification](screenshots/advanced/02-kernel-formatted-output.png)

**Kernel panic diagnostics**

![Kernel panic diagnostics](screenshots/advanced/03-kernel-panic.png)

**Hardware timer and uptime**

![Hardware timer and uptime](screenshots/advanced/04-hardware-timer.png)

**Command history and completion**

![Command history and completion](screenshots/advanced/05-terminal-history.png)

**Physical memory and multitasking**

![Physical memory and multitasking](screenshots/advanced/06-memory-and-multitasking.png)

**Real-time text-mode Task Manager**

![Real-time text-mode Task Manager](screenshots/advanced/07-realtime-task-manager.png)

**Pixel graphics engine**

![Pixel graphics engine](screenshots/advanced/08-graphics-engine.png)

**Graphical desktop and Task Manager**

![Graphical desktop and Task Manager](screenshots/advanced/09-amah-os-desktop.png)

**Graphical desktop applications**

![Graphical desktop applications](screenshots/advanced/10-desktop-applications.png)
