#include "types.h"
#include "interrupts.h"
#include "pic.h"
#include "keyboard.h"
#include "hardware_interrupt_enabler.h"
#include "../source/io.h"

#define IDT_ENTRIES 256
#define KEYBOARD_INTERRUPT 33

static struct IDTDescriptor idt[IDT_ENTRIES];

void interrupts_install_idt(void)
{
    u32int handler_address;
    u32int i;

    disable_hardware_interrupts();

    for (i = 0; i < IDT_ENTRIES; i++)
    {
        idt[i].offset_low = 0;
        idt[i].segment_selector = 0;
        idt[i].reserved = 0;
        idt[i].type_and_attributes = 0;
        idt[i].offset_high = 0;
    }

    handler_address = (u32int)interrupt_handler_33;

    idt[KEYBOARD_INTERRUPT].offset_low =
        (u16int)(handler_address & 0xFFFF);

    idt[KEYBOARD_INTERRUPT].segment_selector = 0x08;
    idt[KEYBOARD_INTERRUPT].reserved = 0;
    idt[KEYBOARD_INTERRUPT].type_and_attributes = 0x8E;

    idt[KEYBOARD_INTERRUPT].offset_high =
        (u16int)((handler_address >> 16) & 0xFFFF);

    struct IDTPointer idt_pointer;
    idt_pointer.limit = sizeof(idt) - 1;
    idt_pointer.base = (u32int)&idt[0];

    load_idt(&idt_pointer);

    pic_remap(PIC_MASTER_OFFSET, PIC_SLAVE_OFFSET);

    /* Enable keyboard IRQ1 only. */
    outb(PIC_MASTER_DATA, 0xFD);
    outb(PIC_SLAVE_DATA, 0xFF);
}

void interrupt_handler(u32int interrupt)
{
    if (interrupt == KEYBOARD_INTERRUPT)
    {
        while (inb(0x64) & 0x01)
        {
            u8int scan_code = keyboard_read_scan_code();
            char character = keyboard_scan_code_to_ascii(scan_code);

            if (character != 0)
                keyboard_buffer_put(character);
        }
    }

    pic_acknowledge(interrupt);
}
