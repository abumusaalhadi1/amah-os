ASM = nasm
LD = ld
ISO_TOOL = genisoimage
QEMU = qemu-system-i386

KERNEL = kernel.elf
ISO = os.iso
ASM_SOURCE = source/loader.asm
ASM_OBJECT = source/loader.o
LINKER_SCRIPT = source/link.ld

.PHONY: all clean run

all: $(ISO)

$(ASM_OBJECT): $(ASM_SOURCE)
	$(ASM) -f elf $(ASM_SOURCE) -o $(ASM_OBJECT)

$(KERNEL): $(ASM_OBJECT) $(LINKER_SCRIPT)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $(KERNEL) $(ASM_OBJECT)

$(ISO): $(KERNEL)
	cp $(KERNEL) iso/boot/kernel.elf
	$(ISO_TOOL) -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o $(ISO) iso

run: $(ISO)
	$(QEMU) -nographic -boot d -cdrom $(ISO) -m 32 -d cpu -D logQ.txt

clean:
	rm -f $(ASM_OBJECT) $(KERNEL) $(ISO) iso/boot/kernel.elf logQ.txt