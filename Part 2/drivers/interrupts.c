#include "types.h"
#include "interrupts.h"
#include "pic.h"
#include "keyboard.h"
#include "mouse.h"
#include "timer.h"
#include "hardware_interrupt_enabler.h"
#include "../source/io.h"

#define IDT_ENTRIES 256
#define TIMER_INTERRUPT 32
#define KEYBOARD_INTERRUPT 33
#define MOUSE_INTERRUPT 44

static struct IDTDescriptor idt[IDT_ENTRIES];

extern void (*exception_stubs[32])(void);

static void idt_set_gate(unsigned int vector, unsigned int address)
{
    idt[vector].offset_low = (u16int)(address & 0xFFFF);
    idt[vector].segment_selector = 0x08;
    idt[vector].reserved = 0;
    idt[vector].type_and_attributes = 0x8E;
    idt[vector].offset_high = (u16int)(address >> 16);
}

void interrupts_install_idt(void)
{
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

    for (i = 0; i < 32; i++)
        idt_set_gate(i, (u32int)exception_stubs[i]);

    idt_set_gate(TIMER_INTERRUPT,
                 (u32int)interrupt_handler_32);

    idt_set_gate(KEYBOARD_INTERRUPT,
                 (u32int)interrupt_handler_33);

    idt_set_gate(MOUSE_INTERRUPT,
                 (u32int)interrupt_handler_44);

    struct IDTPointer idt_pointer;
    idt_pointer.limit = sizeof(idt) - 1;
    idt_pointer.base = (u32int)&idt[0];

    load_idt(&idt_pointer);

    pic_remap(PIC_MASTER_OFFSET, PIC_SLAVE_OFFSET);

    /* Enable timer IRQ0 and keyboard IRQ1. */
    outb(PIC_MASTER_DATA, 0xFC);
    outb(PIC_SLAVE_DATA, 0xFF);
}

void interrupt_handler(u32int interrupt)
{
    if (interrupt == TIMER_INTERRUPT)
    {
        timer_interrupt();
    }

    else if (interrupt == KEYBOARD_INTERRUPT ||
             interrupt == MOUSE_INTERRUPT)
    {
        unsigned int i;

        for (i = 0; i < 32; i++) {
            u8int status = inb(0x64);
            u8int data;

            if (!(status & 1))
                break;

            data = inb(0x60);

            if (status & 0xC0)
                continue;

            if (status & 0x20) {
                mouse_receive(data);
            } else {
                char character =
                    keyboard_scan_code_to_ascii(data);

                if (character)
                    keyboard_buffer_put(character);
            }
        }
    }

    pic_acknowledge(interrupt);
}
