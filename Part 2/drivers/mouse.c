#include "mouse.h"
#include "graphics.h"
#include "pic.h"

#include "../source/io.h"
#include "../source/cpu.h"

#define PS2_STATUS  0x64
#define PS2_COMMAND 0x64
#define PS2_DATA    0x60

static unsigned char packet[3];
static unsigned int packet_index;

static volatile int mouse_x = GFX_WIDTH / 2;
static volatile int mouse_y = GFX_HEIGHT / 2;

static volatile unsigned int buttons;
static volatile unsigned int pressed;
static volatile unsigned int packets;

static int ready;

static int wait_write(void)
{
    unsigned int i;

    for (i = 0; i < 100000; i++)
        if (!(inb(PS2_STATUS) & 2))
            return 1;

    return 0;
}

static int wait_read(void)
{
    unsigned int i;

    for (i = 0; i < 100000; i++)
        if (inb(PS2_STATUS) & 1)
            return 1;

    return 0;
}

static int controller_command(unsigned char command)
{
    if (!wait_write())
        return 0;

    outb(PS2_COMMAND, command);
    return 1;
}

static int controller_data(unsigned char data)
{
    if (!wait_write())
        return 0;

    outb(PS2_DATA, data);
    return 1;
}

static int mouse_command(unsigned char command)
{
    unsigned int retry;

    for (retry = 0; retry < 3; retry++) {
        unsigned char response;

        if (!controller_command(0xD4) ||
            !controller_data(command) ||
            !wait_read())
            return 0;

        if (!(inb(PS2_STATUS) & 0x20))
            return 0;

        response = inb(PS2_DATA);

        if (response == 0xFA)
            return 1;

        if (response != 0xFE)
            return 0;
    }

    return 0;
}

int mouse_init(void)
{
    unsigned char configuration;
    unsigned int i;

    ready = 0;
    packet_index = 0;

    /* Temporarily disable keyboard input. */
    if (!controller_command(0xAD))
        goto fail;

    for (i = 0; i < 64; i++) {
        if (!(inb(PS2_STATUS) & 1))
            break;

        (void)inb(PS2_DATA);
    }

    if (!controller_command(0xA8))
        goto fail;

    if (!controller_command(0x20) || !wait_read())
        goto fail;

    configuration = inb(PS2_DATA);

    configuration |= 0x02;
    configuration &= (unsigned char)~0x20;

    if (!controller_command(0x60) ||
        !controller_data(configuration))
        goto fail;

    /* Restore mouse defaults and enable reporting. */
    if (!mouse_command(0xF6) ||
        !mouse_command(0xF4))
        goto fail;

    if (!controller_command(0xAE))
        goto fail;

    ready = 1;

    /* Unmask the PIC cascade and mouse IRQ12. */
    outb(PIC_MASTER_DATA,
         inb(PIC_MASTER_DATA) & 0xFB);

    outb(PIC_SLAVE_DATA,
         inb(PIC_SLAVE_DATA) & 0xEF);

    return 1;

fail:
    controller_command(0xA7);
    controller_command(0xAE);

    return 0;
}

void mouse_receive(unsigned char data)
{
    int dx;
    int dy;
    unsigned int next_buttons;

    if (!ready)
        return;

    /* Bit 3 identifies the first byte of a packet. */
    if (packet_index == 0 && !(data & 8))
        return;

    packet[packet_index++] = data;

    if (packet_index != 3)
        return;

    packet_index = 0;
    packets++;

    next_buttons = packet[0] & 7u;

    pressed |= next_buttons & ~buttons;
    buttons = next_buttons;

    /* Reject movement overflow. */
    if (packet[0] & 0xC0)
        return;

    dx = packet[1];
    dy = packet[2];

    if (packet[0] & 0x10)
        dx -= 256;

    if (packet[0] & 0x20)
        dy -= 256;

    mouse_x += dx;
    mouse_y -= dy;

    if (mouse_x < 0)
        mouse_x = 0;

    if (mouse_y < 0)
        mouse_y = 0;

    if (mouse_x >= GFX_WIDTH)
        mouse_x = GFX_WIDTH - 1;

    if (mouse_y >= GFX_HEIGHT)
        mouse_y = GFX_HEIGHT - 1;
}

void mouse_reset_position(void)
{
    unsigned int flags = irq_save();

    mouse_x = GFX_WIDTH / 2;
    mouse_y = GFX_HEIGHT / 2;

    pressed = 0;

    irq_restore(flags);
}

void mouse_get_state(struct mouse_state *state)
{
    unsigned int flags = irq_save();

    state->x = mouse_x;
    state->y = mouse_y;
    state->buttons = buttons;
    state->pressed = pressed;
    state->packets = packets;

    pressed = 0;

    irq_restore(flags);
}
