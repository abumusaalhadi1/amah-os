ASM = nasm
CC = gcc
LD = ld
ISO_TOOL = genisoimage
QEMU = qemu-system-i386

KERNEL = kernel.elf
ISO = os.iso

OBJECTS = source/loader.o source/kmain.o source/kernel.o source/pmm.o source/scheduler.o source/task_manager.o source/graphics_demo.o drivers/graphics.o source/desktop.o source/desktop_apps.o drivers/mouse.o drivers/exception_asm.o drivers/timer.o \
          source/terminal.o \
          source/io.o \
          drivers/framebuffer.o \
          drivers/keyboard.o \
          drivers/pic.o \
          drivers/interrupts.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/hardware_interrupt_enabler.o

LINKER_SCRIPT = source/link.ld

CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror

CFLAGS += -ffreestanding -fno-pie -fno-pic \
          -fno-asynchronous-unwind-tables -fno-unwind-tables \
          -mno-sse -mno-mmx -msoft-float \
          -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2

ASFLAGS = -f elf

.PHONY: all clean run

all: $(ISO)

source/loader.o: source/loader.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/io.o: source/io.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/kmain.o: source/kmain.c drivers/mouse.h source/pmm.h source/scheduler.h source/kernel.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/framebuffer.o: drivers/framebuffer.c drivers/framebuffer.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/keyboard.o: drivers/keyboard.c source/cpu.h source/scheduler.h drivers/keyboard.h drivers/types.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/pic.o: drivers/pic.c drivers/pic.h drivers/types.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/interrupts.o: drivers/interrupts.c drivers/mouse.h drivers/timer.h drivers/interrupts.h drivers/pic.h drivers/keyboard.h drivers/framebuffer.h drivers/hardware_interrupt_enabler.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/interrupt_asm.o: drivers/interrupt_asm.asm
	$(ASM) $(ASFLAGS) $< -o $@

drivers/interrupt_handlers.o: drivers/interrupt_handlers.asm
	$(ASM) $(ASFLAGS) $< -o $@

drivers/hardware_interrupt_enabler.o: drivers/hardware_interrupt_enabler.asm
	$(ASM) $(ASFLAGS) $< -o $@

$(KERNEL): $(OBJECTS) $(LINKER_SCRIPT)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $(KERNEL) $(OBJECTS)

$(ISO): $(KERNEL)
	cp $(KERNEL) iso/boot/kernel.elf
	$(ISO_TOOL) -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o $(ISO) iso

run: $(ISO)
	$(QEMU) -display curses -boot d -cdrom $(ISO) -m 32

clean:
	rm -f $(OBJECTS) $(KERNEL) $(ISO) iso/boot/kernel.elf logQ.txt


source/kernel.o: source/kernel.c source/kernel.h drivers/framebuffer.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/exception_asm.o: drivers/exception_asm.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/terminal.o: source/terminal.c source/desktop.h source/graphics_demo.h source/task_manager.h source/pmm.h source/scheduler.h source/terminal.h source/kernel.h drivers/timer.h drivers/keyboard.h drivers/framebuffer.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/timer.o: drivers/timer.c drivers/timer.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

source/pmm.o: source/pmm.c source/pmm.h source/cpu.h source/kernel.h
	$(CC) $(CFLAGS) -c $< -o $@

source/scheduler.o: source/scheduler.c source/scheduler.h source/pmm.h source/cpu.h source/kernel.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@

source/task_manager.o: source/task_manager.c source/task_manager.h source/scheduler.h source/pmm.h source/kernel.h drivers/framebuffer.h drivers/keyboard.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@


drivers/graphics.o: drivers/graphics.c drivers/graphics.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

source/graphics_demo.o: source/graphics_demo.c source/graphics_demo.h source/scheduler.h source/pmm.h source/kernel.h drivers/graphics.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: run-gfx

run-gfx: $(ISO)
	$(QEMU) -display none -vga std -monitor stdio -boot d -cdrom $(ISO) -m 32

drivers/mouse.o: drivers/mouse.c drivers/mouse.h drivers/graphics.h drivers/pic.h source/io.h source/cpu.h
	$(CC) $(CFLAGS) -c $< -o $@

source/desktop.o: source/desktop.c source/desktop_apps.h source/desktop.h source/scheduler.h source/pmm.h source/kernel.h drivers/graphics.h drivers/mouse.h drivers/keyboard.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@

VNC_DISPLAY ?= 82

.PHONY: run-vnc

run-vnc: $(ISO)
	$(QEMU) -display none -vga std -vnc 127.0.0.1:$(VNC_DISPLAY),password=on -monitor stdio -boot d -cdrom $(ISO) -m 32

source/desktop_apps.o: source/desktop_apps.c source/desktop_apps.h source/scheduler.h source/pmm.h drivers/graphics.h drivers/timer.h
	$(CC) $(CFLAGS) -c $< -o $@
