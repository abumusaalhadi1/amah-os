#include "pic.h"
#include "../source/io.h"

static void io_wait(void)
{
    outb(0x80, 0);
}

void pic_remap(s32int offset1, s32int offset2)
{
    outb(PIC_MASTER_COMMAND, 0x11);
    io_wait();
    outb(PIC_SLAVE_COMMAND, 0x11);
    io_wait();

    outb(PIC_MASTER_DATA, (u8int)offset1);
    io_wait();
    outb(PIC_SLAVE_DATA, (u8int)offset2);
    io_wait();

    outb(PIC_MASTER_DATA, 0x04);
    io_wait();
    outb(PIC_SLAVE_DATA, 0x02);
    io_wait();

    outb(PIC_MASTER_DATA, 0x01);
    io_wait();
    outb(PIC_SLAVE_DATA, 0x01);
    io_wait();

    /* Keep all IRQ lines masked until explicitly enabled. */
    outb(PIC_MASTER_DATA, 0xFF);
    outb(PIC_SLAVE_DATA, 0xFF);
}

void pic_acknowledge(u32int interrupt)
{
    if (interrupt >= PIC_SLAVE_OFFSET &&
        interrupt < PIC_SLAVE_OFFSET + 8)
    {
        outb(PIC_SLAVE_COMMAND, 0x20);
        outb(PIC_MASTER_COMMAND, 0x20);
    }

    if (interrupt >= PIC_MASTER_OFFSET &&
        interrupt < PIC_MASTER_OFFSET + 8)
    {
        outb(PIC_MASTER_COMMAND, 0x20);
    }
}
