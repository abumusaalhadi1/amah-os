#include "scheduler.h"
#include "pmm.h"
#include "kernel.h"
#include "cpu.h"
#include "../drivers/timer.h"

#define TASK_COUNT SCHEDULER_TASK_COUNT
#define IDLE_TASK 3u

enum task_state {
    TASK_READY,
    TASK_RUNNING,
    TASK_SLEEPING,
    TASK_WAIT_INPUT
};

struct irq_frame {
    unsigned int edi, esi, ebp, esp;
    unsigned int ebx, edx, ecx, eax;
    unsigned int vector, error;
    unsigned int eip, cs, eflags;
};

struct task {
    const char *name;
    unsigned int stack_pointer;
    void *stack_base;

    volatile enum task_state state;

    unsigned int wake_tick;
    unsigned int runtime_ticks;
    unsigned int switches;

    volatile unsigned int work;
};

static struct task tasks[TASK_COUNT];

static unsigned int current;
static unsigned int total_switches;
static unsigned int idle_ticks;
static unsigned int total_ticks;

static unsigned int sample_ticks;
static unsigned int busy_ticks;
static unsigned int cpu_usage;
static unsigned int sample_ready;

static int active;

static void task_entry(void)
    __attribute__((noreturn));

static void task_entry(void)
{
    unsigned int id = current;

    if (id == IDLE_TASK) {
        for (;;)
            __asm__ volatile ("sti; hlt" ::: "memory");
    }

    /* Independent demonstration workloads. */
    for (;;) {
        unsigned int until = timer_get_ticks() + 2;

        while ((int)(timer_get_ticks() - until) < 0) {
            tasks[id].work++;
            __asm__ volatile ("pause");
        }

        scheduler_sleep(id == 1 ? 18 : 28);
    }
}

int scheduler_init(void)
{
    unsigned int i;

    tasks[0].name = "Shell";
    tasks[1].name = "Worker A";
    tasks[2].name = "Worker B";
    tasks[3].name = "Idle";

    current = 0;

    for (i = 0; i < TASK_COUNT; i++)
        tasks[i].state = TASK_READY;

    tasks[0].state = TASK_RUNNING;

    for (i = 1; i < TASK_COUNT; i++) {
        unsigned int top;
        unsigned int *return_address;
        struct irq_frame *frame;
        unsigned int *words;
        unsigned int j;

        tasks[i].stack_base = pmm_alloc();

        if (!tasks[i].stack_base) {
            while (i > 1) {
                i--;
                pmm_free(tasks[i].stack_base);
            }

            return 0;
        }

        top = (unsigned int)tasks[i].stack_base + PAGE_SIZE;

        /* Construct the initial C entry stack. */
        return_address = (unsigned int *)(top - 4);
        *return_address = 0;

        frame = (struct irq_frame *)
                ((unsigned int)return_address -
                 sizeof(struct irq_frame));

        words = (unsigned int *)frame;

        for (j = 0; j < sizeof(*frame) / 4; j++)
            words[j] = 0;

        frame->eip = (unsigned int)task_entry;
        frame->cs = 0x08;
        frame->eflags = 0x202;

        tasks[i].stack_pointer = (unsigned int)frame;
    }

    active = 1;
    return 1;
}

unsigned int scheduler_tick(unsigned int stack_pointer)
{
    unsigned int now;
    unsigned int next = IDLE_TASK;
    unsigned int previous;
    unsigned int base;
    unsigned int i;

    if (!active)
        return stack_pointer;

    previous = current;
    now = timer_get_ticks();

    tasks[previous].stack_pointer = stack_pointer;
    tasks[previous].runtime_ticks++;

    total_ticks++;
    sample_ticks++;

    if (previous == IDLE_TASK ||
        tasks[previous].state != TASK_RUNNING) {
        idle_ticks++;
    } else {
        busy_ticks++;
    }

    if (sample_ticks == TIMER_FREQUENCY) {
        cpu_usage = busy_ticks * 100 / sample_ticks;
        sample_ready = 1;
        sample_ticks = 0;
        busy_ticks = 0;
    }

    for (i = 0; i < TASK_COUNT; i++) {
        if (tasks[i].state == TASK_SLEEPING &&
            (int)(now - tasks[i].wake_tick) >= 0)
            tasks[i].state = TASK_READY;
    }

    if (tasks[previous].state == TASK_RUNNING)
        tasks[previous].state = TASK_READY;

    base = previous == IDLE_TASK
           ? IDLE_TASK - 1
           : previous;

    /* Round-robin selection among runnable tasks. */
    for (i = 1; i <= IDLE_TASK; i++) {
        unsigned int candidate = (base + i) % IDLE_TASK;

        if (tasks[candidate].state == TASK_READY) {
            next = candidate;
            break;
        }
    }

    current = next;
    tasks[next].state = TASK_RUNNING;

    if (next != previous) {
        total_switches++;
        tasks[next].switches++;
    }

    return tasks[next].stack_pointer;
}

void scheduler_wait_keyboard(void)
{
    /* Called with interrupts disabled. */
    if (active && current == 0)
        tasks[0].state = TASK_WAIT_INPUT;
}

void scheduler_wake_keyboard(void)
{
    /* Called from the keyboard interrupt. */
    if (active && tasks[0].state == TASK_WAIT_INPUT) {
        tasks[0].state = current == 0
                         ? TASK_RUNNING
                         : TASK_READY;
    }
}

void scheduler_sleep(unsigned int ticks)
{
    unsigned int flags = irq_save();
    unsigned int id = current;

    if (!active || id == IDLE_TASK ||
        !ticks || ticks > 0x7FFFFFFFu) {
        irq_restore(flags);
        return;
    }

    tasks[id].wake_tick = timer_get_ticks() + ticks;
    tasks[id].state = TASK_SLEEPING;

    while (tasks[id].state == TASK_SLEEPING) {
        __asm__ volatile ("sti; hlt; cli" ::: "memory");
    }

    irq_restore(flags);
}

static const char *state_name(enum task_state state)
{
    switch (state) {
        case TASK_READY: return "READY";
        case TASK_RUNNING: return "RUNNING";
        case TASK_SLEEPING: return "SLEEPING";
        case TASK_WAIT_INPUT: return "WAIT_INPUT";
        default: return "UNKNOWN";
    }
}


int scheduler_get_snapshot(struct scheduler_snapshot *snapshot)
{
    unsigned int flags;
    unsigned int i;

    if (!snapshot)
        return 0;

    flags = irq_save();

    if (!active) {
        irq_restore(flags);
        return 0;
    }

    snapshot->sample_ready = sample_ready;

    if (sample_ready)
        snapshot->cpu_percent = cpu_usage;
    else if (sample_ticks)
        snapshot->cpu_percent =
            busy_ticks * 100 / sample_ticks;
    else
        snapshot->cpu_percent = 0;

    snapshot->switches = total_switches;
    snapshot->ticks = total_ticks;
    snapshot->idle_ticks = idle_ticks;

    for (i = 0; i < TASK_COUNT; i++) {
        snapshot->tasks[i].name = tasks[i].name;
        snapshot->tasks[i].state = state_name(tasks[i].state);
        snapshot->tasks[i].runtime = tasks[i].runtime_ticks;
        snapshot->tasks[i].switches = tasks[i].switches;
        snapshot->tasks[i].work = tasks[i].work;
    }

    irq_restore(flags);
    return 1;
}

void scheduler_report(void)
{
    struct scheduler_snapshot snapshot;
    unsigned int i;

    if (!scheduler_get_snapshot(&snapshot)) {
        kprintf("Scheduler unavailable.\n");
        return;
    }

    kprintf("CPU usage: %u%% | Switches: %u\n",
            snapshot.cpu_percent,
            snapshot.switches);

    kprintf("Scheduler ticks: %u | Idle ticks: %u\n",
            snapshot.ticks,
            snapshot.idle_ticks);

    for (i = 0; i < TASK_COUNT; i++) {
        struct task_snapshot *task = &snapshot.tasks[i];

        kprintf("%u %s %s T:%u S:%u W:%u\n",
                i, task->name, task->state,
                task->runtime, task->switches,
                task->work);
    }
}
