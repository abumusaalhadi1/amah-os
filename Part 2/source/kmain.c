#include "../drivers/framebuffer.h"
#include "../drivers/interrupts.h"
#include "../drivers/hardware_interrupt_enabler.h"
#include "terminal.h"
#include "kernel.h"
#include "../drivers/timer.h"

void kmain(void)
{
    disable_hardware_interrupts();

    fb_set_colour(7, 0);
    fb_clear();

    fb_set_colour(11, 0);

    kprintf("================================================\n");
    kprintf("                  A M A H   O S   v2.0\n");
    kprintf("              Custom x86 Operating System\n");
    kprintf("================================================\n\n");

    fb_set_colour(7, 0);

    klog(LOG_SUCCESS, "Kernel entered");
    klog(LOG_SUCCESS, "VGA framebuffer initialised");

    interrupts_install_idt();

    klog(LOG_SUCCESS, "Interrupt descriptor table installed");
    klog(LOG_SUCCESS, "CPU exception handlers registered");

    timer_init();
    klog(LOG_SUCCESS, "Hardware timer initialised");

    enable_hardware_interrupts();

    klog(LOG_SUCCESS, "Timer and keyboard interrupts enabled");
    klog(LOG_INFO, "Starting Amah terminal");

    terminal_run();
}
