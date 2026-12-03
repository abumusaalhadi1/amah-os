#ifndef PMM_H
#define PMM_H

#define PAGE_SIZE 4096u

struct pmm_stats {
    unsigned int managed;
    unsigned int allocated;
    unsigned int available;
};

int pmm_init(unsigned int magic, unsigned int info);
void *pmm_alloc(void);
int pmm_free(void *address);
void pmm_get_stats(struct pmm_stats *stats);
void pmm_report(void);
void pmm_test(void);

#endif
