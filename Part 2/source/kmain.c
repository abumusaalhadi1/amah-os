#include "../drivers/framebuffer.h"
#include "../drivers/interrupts.h"
#include "../drivers/hardware_interrupt_enabler.h"
#include "terminal.h"
#include "kernel.h"
#include "../drivers/mouse.h"
#include "pmm.h"
#include "scheduler.h"
#include "../drivers/timer.h"

void kmain(unsigned int magic, unsigned int info)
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

    if (pmm_init(magic, info)) {
        klog(LOG_SUCCESS, "Physical memory manager initialised");

        if (scheduler_init())
            klog(LOG_SUCCESS, "Preemptive scheduler initialised");
        else
            klog(LOG_ERROR, "Scheduler initialisation failed");
    } else {
        klog(LOG_ERROR, "Physical memory initialisation failed");
    }

    timer_init();
    klog(LOG_SUCCESS, "Hardware timer initialised");

    if (mouse_init())
        klog(LOG_SUCCESS, "PS/2 mouse initialised");
    else
        klog(LOG_WARNING, "Mouse unavailable");

    enable_hardware_interrupts();

    klog(LOG_SUCCESS, "Timer and keyboard interrupts enabled");
    klog(LOG_INFO, "Starting Amah terminal");

    terminal_run();
}
