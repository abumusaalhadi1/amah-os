#include "pmm.h"
#include "kernel.h"
#include "cpu.h"

#define MULTIBOOT_MAGIC 0x2BADB002u

/* Manage physical memory below 128 MiB. */
#define MEMORY_LIMIT (128u * 1024u * 1024u)
#define FRAME_COUNT (MEMORY_LIMIT / PAGE_SIZE)
#define BITMAP_SIZE (FRAME_COUNT / 8u)

static unsigned char usable[BITMAP_SIZE];
static unsigned char allocated[BITMAP_SIZE];

static unsigned int managed_frames;
static unsigned int allocated_frames;
static int initialised;

extern char kernel_end;

struct multiboot_info {
    unsigned int flags;
    unsigned int mem_lower;
    unsigned int mem_upper;
    unsigned int boot_device;
    unsigned int cmdline;
    unsigned int mods_count;
    unsigned int mods_addr;
    unsigned int syms[4];
    unsigned int mmap_length;
    unsigned int mmap_addr;
} __attribute__((packed));

struct mmap_entry {
    unsigned int size;
    unsigned long long address;
    unsigned long long length;
    unsigned int type;
} __attribute__((packed));

static int bit_test(unsigned char *map, unsigned int frame)
{
    return (map[frame / 8] >> (frame % 8)) & 1u;
}

static void bit_set(unsigned char *map, unsigned int frame)
{
    map[frame / 8] |= (unsigned char)(1u << (frame % 8));
}

static void bit_clear(unsigned char *map, unsigned int frame)
{
    map[frame / 8] &= (unsigned char)~(1u << (frame % 8));
}

static void mark_range(unsigned long long base,
                       unsigned long long length,
                       int available)
{
    unsigned long long end;
    unsigned int first;
    unsigned int last;
    unsigned int frame;

    if (!length || base >= MEMORY_LIMIT)
        return;

    if (length > MEMORY_LIMIT - base)
        end = MEMORY_LIMIT;
    else
        end = base + length;

    if (available) {
        /* Include only completely available frames. */
        first = (unsigned int)((base + PAGE_SIZE - 1) >> 12);
        last = (unsigned int)(end >> 12);
    } else {
        /* Exclude every frame overlapping reserved memory. */
        first = (unsigned int)(base >> 12);
        last = (unsigned int)((end + PAGE_SIZE - 1) >> 12);
    }

    for (frame = first; frame < last; frame++) {
        if (available)
            bit_set(usable, frame);
        else
            bit_clear(usable, frame);
    }
}

static int read_memory_map(const struct multiboot_info *info,
                           int pass)
{
    unsigned int offset = 0;

    if (!info->mmap_addr || !info->mmap_length)
        return 0;

    if (info->mmap_length > 0xFFFFFFFFu - info->mmap_addr)
        return 0;

    while (offset < info->mmap_length) {
        const struct mmap_entry *entry;

        if (info->mmap_length - offset < 24)
            return 0;

        entry = (const struct mmap_entry *)
                (info->mmap_addr + offset);

        if (entry->size < 20 ||
            entry->size > info->mmap_length - offset - 4)
            return 0;

        if (pass == 0 && entry->type == 1)
            mark_range(entry->address, entry->length, 1);

        if (pass == 1 && entry->type != 1)
            mark_range(entry->address, entry->length, 0);

        offset += entry->size + 4;
    }

    return 1;
}

int pmm_init(unsigned int magic, unsigned int info_address)
{
    const struct multiboot_info *info;
    unsigned int i;

    if (magic != MULTIBOOT_MAGIC || !info_address)
        return 0;

    info = (const struct multiboot_info *)info_address;

    /* This kernel does not currently load boot modules. */
    if ((info->flags & 8u) && info->mods_count)
        return 0;

    initialised = 0;
    managed_frames = 0;
    allocated_frames = 0;

    for (i = 0; i < BITMAP_SIZE; i++) {
        usable[i] = 0;
        allocated[i] = 0;
    }

    if (info->flags & (1u << 6)) {
        if (!read_memory_map(info, 0) ||
            !read_memory_map(info, 1))
            return 0;

        mark_range(info->mmap_addr, info->mmap_length, 0);
    } else if (info->flags & 1u) {
        mark_range(0x100000u,
                   (unsigned long long)info->mem_upper * 1024u,
                   1);
    } else {
        return 0;
    }

    /* Reserve low memory, kernel image, BSS and boot stack. */
    mark_range(0, (unsigned int)&kernel_end, 0);

    /* Preserve the Multiboot information structure. */
    mark_range(info_address, 116, 0);

    for (i = 0; i < FRAME_COUNT; i++) {
        if (bit_test(usable, i))
            managed_frames++;
    }

    initialised = managed_frames > 0;
    return initialised;
}

void *pmm_alloc(void)
{
    unsigned int flags = irq_save();
    unsigned int frame;

    if (!initialised) {
        irq_restore(flags);
        return 0;
    }

    for (frame = 256; frame < FRAME_COUNT; frame++) {
        if (bit_test(usable, frame) &&
            !bit_test(allocated, frame)) {

            bit_set(allocated, frame);
            allocated_frames++;

            irq_restore(flags);
            return (void *)(frame * PAGE_SIZE);
        }
    }

    irq_restore(flags);
    return 0;
}

int pmm_free(void *address)
{
    unsigned int value = (unsigned int)address;
    unsigned int frame = value / PAGE_SIZE;
    unsigned int flags = irq_save();

    if (!initialised ||
        value % PAGE_SIZE ||
        frame >= FRAME_COUNT ||
        !bit_test(usable, frame) ||
        !bit_test(allocated, frame)) {

        irq_restore(flags);
        return 0;
    }

    bit_clear(allocated, frame);
    allocated_frames--;

    irq_restore(flags);
    return 1;
}

void pmm_get_stats(struct pmm_stats *stats)
{
    unsigned int flags = irq_save();

    stats->managed = managed_frames;
    stats->allocated = allocated_frames;
    stats->available = managed_frames - allocated_frames;

    irq_restore(flags);
}

void pmm_report(void)
{
    struct pmm_stats stats;
    pmm_get_stats(&stats);

    kprintf("Managed RAM: %u KiB\n", stats.managed * 4);
    kprintf("Allocated:   %u KiB (%u frames)\n",
            stats.allocated * 4, stats.allocated);
    kprintf("Free:        %u KiB (%u frames)\n",
            stats.available * 4, stats.available);
}

void pmm_test(void)
{
    volatile unsigned int *a = pmm_alloc();
    volatile unsigned int *b = pmm_alloc();
    int passed = 0;
    int released_a;
    int released_b;

    if (a && b && a != b) {
        a[0] = 0xCAFEBABEu;
        a[1023] = 0xA5A5A5A5u;
        b[0] = 0x12345678u;

        passed = a[0] == 0xCAFEBABEu &&
                 a[1023] == 0xA5A5A5A5u &&
                 b[0] == 0x12345678u;
    }

    released_a = a ? pmm_free((void *)a) : 0;
    released_b = b ? pmm_free((void *)b) : 0;

    if (passed && released_a && released_b &&
        !pmm_free((void *)a)) {

        klog(LOG_SUCCESS, "Memory allocation test passed");
        klog(LOG_SUCCESS, "Read/write and double-free tests passed");
    } else {
        klog(LOG_ERROR, "Memory allocation test failed");
    }
}
