#ifndef TIMER_H
#define TIMER_H

#define TIMER_FREQUENCY 100u

void timer_init(void);
void timer_interrupt(void);
unsigned int timer_get_ticks(void);
unsigned int timer_get_seconds(void);

#endif
