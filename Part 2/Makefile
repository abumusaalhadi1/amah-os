ASM = nasm
CC = gcc
LD = ld
ISO_TOOL = genisoimage
QEMU = qemu-system-i386

KERNEL = kernel.elf
ISO = os.iso

OBJECTS = source/loader.o source/kmain.o \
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

ASFLAGS = -f elf

.PHONY: all clean run

all: $(ISO)

source/loader.o: source/loader.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/io.o: source/io.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/kmain.o: source/kmain.c
	$(CC) $(CFLAGS) -c $< -o $@

drivers/framebuffer.o: drivers/framebuffer.c drivers/framebuffer.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/keyboard.o: drivers/keyboard.c drivers/keyboard.h drivers/types.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/pic.o: drivers/pic.c drivers/pic.h drivers/types.h source/io.h
	$(CC) $(CFLAGS) -c $< -o $@

drivers/interrupts.o: drivers/interrupts.c drivers/interrupts.h drivers/pic.h drivers/keyboard.h drivers/framebuffer.h drivers/hardware_interrupt_enabler.h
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
