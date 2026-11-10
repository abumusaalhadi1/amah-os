#include "../drivers/framebuffer.h"
#include "../drivers/interrupts.h"
#include "../drivers/hardware_interrupt_enabler.h"
#include "terminal.h"

void kmain(void)
{
    disable_hardware_interrupts();

    fb_clear();
    fb_set_colour(7, 0);

    fb_write("Operating Systems - Worksheet 2 Part 2\n",
             sizeof("Operating Systems - Worksheet 2 Part 2\n") - 1);

    interrupts_install_idt();

    enable_hardware_interrupts();

    terminal_run();
}