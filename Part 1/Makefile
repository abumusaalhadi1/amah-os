ASM = nasm
CC = gcc
LD = ld
ISO_TOOL = genisoimage
QEMU = qemu-system-i386

KERNEL = kernel.elf
ISO = os.iso

OBJECTS = source/loader.o source/kmain.o source/io.o drivers/framebuffer.o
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

drivers/framebuffer.o: drivers/framebuffer.c drivers/framebuffer.h
	$(CC) $(CFLAGS) -c $< -o $@

source/kmain.o: source/kmain.c
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) $(LINKER_SCRIPT)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $(KERNEL) $(OBJECTS)

$(ISO): $(KERNEL)
	cp $(KERNEL) iso/boot/kernel.elf
	$(ISO_TOOL) -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o $(ISO) iso

run: $(ISO)
	$(QEMU) -display curses -boot d -cdrom $(ISO) -m 32 -monitor telnet::45454,server,nowait

clean:
	rm -f $(OBJECTS) $(KERNEL) $(ISO) iso/boot/kernel.elf logQ.txt