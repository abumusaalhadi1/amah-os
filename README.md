# Worksheet 2 — Amah OS v2.0

| Information | Details |
|---|---|
| Module | Operating Systems |
| Module Code | UFCFWK-15-2 |
| Student Name | Md Abu Musa Al Hadi |
| Student ID | 25060302 |
| Worksheet | Worksheet 2 |

## Table of Contents

- [Project overview](#project-overview)
- [Worksheet documentation](#worksheet-documentation)
- [Repository structure](#repository-structure)
- [Building and running](#building-and-running)
- [Advanced Features](#advanced-features)
- [Testing](#testing)
- [Amah OS graphical desktop](#amah-os-graphical-desktop)

## Project overview

Amah OS v2.0 is a 32-bit x86 operating system implemented
using C and NASM, extending a Multiboot kernel into a
graphical, multitasking operating system.

## Worksheet documentation

- [Part 1 — Starting a Tiny OS](Part%201/README.md)
- [Part 2 — Inputs & Interrupts](Part%202/README.md)

## Repository structure

```text
worksheet2_25060302/
  README.md
  Part 1/
    README.md
    Makefile
    source/
    drivers/
    iso/
    screenshots/
  Part 2/
    README.md
    Makefile
    source/
    drivers/
    iso/
    screenshots/
      advanced/
  tests/
    test_qemu.py
```

## Building and running

Required tools: GCC, NASM, GNU LD, Make, genisoimage,
QEMU and Python 3.

```bash
make -C "Part 1"
make -C "Part 2"
make -C "Part 2" run
```

## Advanced Features

- Formatted kernel output and logging
- CPU identification and exception handling
- Hardware timer and uptime
- Command history and Tab completion
- Physical memory management
- Preemptive round-robin multitasking
- Real-time Task Manager
- 32-bit pixel graphics engine
- PS/2 mouse driver
- Graphical desktop and window management
- Graphical terminal, calculator and Memory Lab

See the [detailed implementation](Part%202/README.md#advanced-features)
for function references, source snippets and testing evidence.

## Testing

```bash
python3 tests/test_qemu.py
```

Final regression result on CSCT Cloud: **29/29 checks passed**.

[Automated regression test source](tests/test_qemu.py)

## Amah OS graphical desktop

![Amah OS v2.0 desktop](Part%202/screenshots/advanced/09-amah-os-desktop.png)
