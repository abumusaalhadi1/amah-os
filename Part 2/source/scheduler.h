#ifndef SCHEDULER_H
#define SCHEDULER_H

int scheduler_init(void);
unsigned int scheduler_tick(unsigned int stack_pointer);

void scheduler_wait_keyboard(void);
void scheduler_wake_keyboard(void);
void scheduler_sleep(unsigned int ticks);
void scheduler_report(void);

#endif
