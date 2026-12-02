#ifndef CPU_H
#define CPU_H

static inline unsigned int irq_save(void)
{
    unsigned int flags;

    __asm__ volatile (
        "pushfl; popl %0; cli"
        : "=r"(flags)
        :
        : "memory"
    );

    return flags;
}

static inline void irq_restore(unsigned int flags)
{
    if (flags & 0x200u)
        __asm__ volatile ("sti" ::: "memory");
}

#endif
