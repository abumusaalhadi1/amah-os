#ifndef SCHEDULER_H
#define SCHEDULER_H

#define SCHEDULER_TASK_COUNT 4u

struct task_snapshot {
    const char *name;
    const char *state;
    unsigned int runtime;
    unsigned int switches;
    unsigned int work;
};

struct scheduler_snapshot {
    unsigned int cpu_percent;
    unsigned int sample_ready;
    unsigned int switches;
    unsigned int ticks;
    unsigned int idle_ticks;

    struct task_snapshot tasks[SCHEDULER_TASK_COUNT];
};

int scheduler_get_snapshot(struct scheduler_snapshot *snapshot);

int scheduler_init(void);
unsigned int scheduler_tick(unsigned int stack_pointer);

void scheduler_wait_keyboard(void);
void scheduler_wake_keyboard(void);
void scheduler_sleep(unsigned int ticks);
void scheduler_report(void);

#endif
