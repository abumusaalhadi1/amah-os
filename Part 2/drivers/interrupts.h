#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include "types.h"

struct IDTDescriptor
{
    u16int offset_low;
    u16int segment_selector;
    u8int reserved;
    u8int type_and_attributes;
    u16int offset_high;
} __attribute__((packed));

struct IDTPointer
{
    u16int limit;
    u32int base;
} __attribute__((packed));

void interrupts_install_idt(void);
void interrupt_handler(u32int interrupt);
void interrupt_handler_33(void);
void interrupt_handler_44(void);
void interrupt_handler_32(void);
void load_idt(struct IDTPointer *idtp);

#endif
