# Operating Systems — Worksheet 2

**Module:** Operating Systems

**Repository:** `worksheet2_25060302`
**Student:** UWE Bristol — BSc (Hons) Computer Science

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

**GRUB loading the kernel**

![GRUB kernel load](screenshots/10-grub-kernel-load.png)

**EAX register verification**

![EAX verification](screenshots/11-eax-verification.png)

---

## Part 1 — Remaining Tasks

- [ ] Task 2 — Calling C functions from Assembly
- [ ] Task 3 — Framebuffer driver
- [ ] Task 4 — Complete documentation and final review