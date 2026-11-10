#ifndef PIC_H
#define PIC_H

#include "types.h"

#define PIC_MASTER_COMMAND 0x20
#define PIC_MASTER_DATA    0x21
#define PIC_SLAVE_COMMAND  0xA0
#define PIC_SLAVE_DATA     0xA1

#define PIC_MASTER_OFFSET  0x20
#define PIC_SLAVE_OFFSET   0x28

void pic_remap(s32int offset1, s32int offset2);
void pic_acknowledge(u32int interrupt);

#endif
