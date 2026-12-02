#ifndef KERNEL_H
#define KERNEL_H

enum log_level {
    LOG_INFO,
    LOG_SUCCESS,
    LOG_WARNING,
    LOG_ERROR
};

void kprintf(const char *format, ...);
void klog(enum log_level level, const char *message);
void cpu_info(void);

void kernel_panic(unsigned int vector,
                  unsigned int error,
                  unsigned int eip)
                  __attribute__((noreturn));

#endif
