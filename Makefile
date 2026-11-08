ASM = nasm
CC = gcc
LD = ld
ISO_TOOL = genisoimage
QEMU = qemu-system-i386

KERNEL = kernel.elf
ISO = os.iso

OBJECTS = source/loader.o source/kmain.o
LINKER_SCRIPT = source/link.ld

CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror

ASFLAGS = -f elf

.PHONY: all clean run

all: $(ISO)

source/loader.o: source/loader.asm
	$(ASM) $(ASFLAGS) $< -o $@

source/kmain.o: source/kmain.c
	$(CC) -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c $< -o $@

$(KERNEL): $(OBJECTS) $(LINKER_SCRIPT)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $(KERNEL) $(OBJECTS)

$(ISO): $(KERNEL)
	cp $(KERNEL) iso/boot/kernel.elf
	$(ISO_TOOL) -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o $(ISO) iso

run: $(ISO)
	$(QEMU) -nographic -boot d -cdrom $(ISO) -m 32 -d cpu -D logQ.txt

clean:
	rm -f $(OBJECTS) $(KERNEL) $(ISO) iso/boot/kernel.elf logQ.txt