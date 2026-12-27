/*
 * watch.c: which retail data the game reads before anything has written it.
 *
 * With no disc every retail symbol starts as zeros (or a stand-in), so a read of a byte nothing wrote is
 * a read of what the disc's program would have given. harness_watch_start closes every page of the
 * retail image and of the symbols laid out on their own; each access then faults, is noted (address,
 * instruction, read or write, size), and is let through one instruction at a time (the trap flag).
 * harness_watch_stop opens them again and writes the unwritten reads to a file.
 * Slow (two signals an access): for a few frames.
 */
#define _GNU_SOURCE
#include "harness.h"
#include "retail_data.h"

#include <signal.h>
#include <stdint.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#define PAGE   4096ul
#define RANGES 600
static struct {
    uintptr_t from, to;
} ranges[RANGES]; /* page aligned, merged, sorted */
static int range_count;
static uint8_t *written; /* a bit a byte over [low, high) */
static uintptr_t low, high;
static struct sigaction old_segv, old_trap;
static int watching;
static __thread uintptr_t open_page[4];
static __thread int open_count;

#define SEEN 65536
static struct {
    uintptr_t address, rip;
    uint32_t size, count;
} seen[SEEN];
static unsigned int seen_count;

static int in_range(uintptr_t a) {
    int lo = 0, hi = range_count;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (ranges[mid].to <= a)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo < range_count && a >= ranges[lo].from;
}

/* The size of the memory operand of the instruction at `p`: a guess from its prefixes and opcode, enough
 * for what clang writes for this code. `whole` is set for string instructions (rep movs, rep stos). */
static uint32_t operand_size(const uint8_t *p) {
    int op16 = 0, rep = 0, repne = 0, rexw = 0;
    for (;; p++) {
        if (*p == 0x66)
            op16 = 1;
        else if (*p == 0xF3)
            rep = 1;
        else if (*p == 0xF2)
            repne = 1;
        else if (*p == 0x2E || *p == 0x64 || *p == 0x65 || *p == 0x3E)
            continue;
        else
            break;
    }
    if ((*p & 0xF0) == 0x40) {
        rexw = (*p & 8) != 0;
        p++;
    }
    if (*p == 0x0F) {
        uint8_t o = p[1];
        switch (o) {
        case 0x10:
        case 0x11:
            return rep ? 4 : repne ? 8 : 16;
        case 0x12:
        case 0x13:
        case 0x16:
        case 0x17:
            return 8;
        case 0x28:
        case 0x29:
        case 0x6F:
        case 0x7F:
        case 0xE7:
        case 0x2B:
            return 16;
        case 0x6E:
            return rexw ? 8 : 4;
        case 0x7E:
            return rep ? 8 : rexw ? 8 : 4;
        case 0xD6:
            return 8;
        case 0xB6:
        case 0xBE:
            return 1;
        case 0xB7:
        case 0xBF:
            return 2;
        case 0x2A:
        case 0x2D:
        case 0x2C:
            return rexw ? 8 : repne || rep ? 4 : 8;
        case 0x2E:
        case 0x2F:
            return op16 ? 8 : 4;
        case 0x51:
        case 0x54:
        case 0x55:
        case 0x56:
        case 0x57:
        case 0x58:
        case 0x59:
        case 0x5C:
        case 0x5D:
        case 0x5E:
        case 0x5F:
        case 0x5A:
        case 0x5B:
        case 0xC2:
            return rep ? 4 : repne ? 8 : 16;
        case 0x14:
        case 0x15:
        case 0x60:
        case 0x61:
        case 0x62:
        case 0x6C:
        case 0x70:
        case 0xC6:
        case 0xEF:
        case 0xEB:
        case 0xDB:
        case 0xDF:
        case 0xFE:
        case 0xFA:
        case 0xD4:
        case 0x76:
        case 0x75:
        case 0x74:
        case 0x66:
            return 16;
        case 0xC4:
            return 2;
        case 0x38:
        case 0x3A:
            return 16;
        default:
            return rexw ? 8 : op16 ? 2 : 4;
        }
    }
    switch (*p) {
    case 0x88:
    case 0x8A:
    case 0xC6:
    case 0x80:
    case 0x84:
    case 0xF6:
    case 0x38:
    case 0x3A:
    case 0x08:
    case 0x0A:
    case 0x20:
    case 0x22:
    case 0x00:
    case 0x02:
    case 0x30:
    case 0x32:
    case 0xFE:
    case 0xD0:
    case 0xD2:
    case 0xC0:
    case 0x28:
    case 0x2A:
    case 0x86:
    case 0xA4:
    case 0xAA:
        return 1;
    case 0x63:
        return 4;
    }
    return rexw ? 8 : op16 ? 2 : 4;
}

static void note(uintptr_t a, uintptr_t rip, uint32_t size) {
    unsigned int h = (unsigned int)((a * 0x9E3779B97F4A7C15ull ^ rip * 0xC2B2AE3D27D4EB4Full) >> 40) % SEEN;
    unsigned int k;
    for (k = 0; k < SEEN; k++, h = (h + 1) % SEEN) {
        if (seen[h].rip == 0) {
            seen[h].address = a;
            seen[h].rip = rip;
            seen[h].size = size;
            seen[h].count = 1;
            seen_count++;
            return;
        }
        if (seen[h].address == a && seen[h].rip == rip) {
            seen[h].count++;
            return;
        }
    }
}

static void on_segv(int sig, siginfo_t *info, void *context) {
    ucontext_t *uc = context;
    uintptr_t a = (uintptr_t)info->si_addr;
    if (watching && in_range(a)) {
        uintptr_t rip = (uintptr_t)uc->uc_mcontext.gregs[REG_RIP];
        int write = (uc->uc_mcontext.gregs[REG_ERR] & 2) != 0;
        uint32_t size = operand_size((const uint8_t *)rip), i;
        uintptr_t page = a & ~(PAGE - 1);
        const uint8_t *code = (const uint8_t *)rip;
        /* rep movs/stos: the whole run at once */
        if (code[0] == 0xF3 && ((code[1] | 1) == 0xA5 || (code[1] | 1) == 0xAB ||
                                ((code[1] & 0xF0) == 0x40 && ((code[2] | 1) == 0xA5 || (code[2] | 1) == 0xAB)))) {
            uint32_t unit = (code[1] & 0xF0) == 0x40 ? 8 : (code[1] & 1) ? 4 : 1;
            size = (uint32_t)uc->uc_mcontext.gregs[REG_RCX] * unit;
            if (a + size > page + PAGE)
                size = (uint32_t)(page + PAGE - a);
        }
        if (write) {
            for (i = 0; i < size; i++)
                if (a + i >= low && a + i < high)
                    written[(a + i - low) >> 3] |= (uint8_t)(1u << ((a + i - low) & 7));
        } else {
            int fresh = 0;
            for (i = 0; i < size; i++)
                if (a + i >= low && a + i < high && !(written[(a + i - low) >> 3] >> ((a + i - low) & 7) & 1))
                    fresh = 1;
            if (fresh)
                note(a, rip, size);
        }
        mprotect((void *)page, PAGE, PROT_READ | PROT_WRITE);
        if (open_count < 4)
            open_page[open_count++] = page;
        uc->uc_mcontext.gregs[REG_EFL] |= 0x100;
        return;
    }
    if (old_segv.sa_flags & SA_SIGINFO) {
        old_segv.sa_sigaction(sig, info, context);
        return;
    }
    if (old_segv.sa_handler != SIG_DFL && old_segv.sa_handler != SIG_IGN) {
        old_segv.sa_handler(sig);
        return;
    }
    signal(SIGSEGV, SIG_DFL);
}

static void on_trap(int sig, siginfo_t *info, void *context) {
    ucontext_t *uc = context;
    if (open_count > 0) {
        while (open_count > 0) {
            uintptr_t page = open_page[--open_count];
            if (watching)
                mprotect((void *)page, PAGE, PROT_NONE);
        }
        uc->uc_mcontext.gregs[REG_EFL] &= ~0x100ll;
        return;
    }
    (void)sig;
    (void)info;
}

static void add(uintptr_t from, uintptr_t to) {
    ranges[range_count].from = from & ~(PAGE - 1);
    ranges[range_count].to = (to + PAGE - 1) & ~(PAGE - 1);
    range_count++;
}

static int by_from(const void *a, const void *b) {
    uintptr_t x = *(const uintptr_t *)a, y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}

void harness_watch_start(void) {
    struct sigaction sa;
    uint32_t i;
    int k, n;
    static uint8_t alt[262144];
    stack_t ss = {.ss_sp = alt, .ss_size = sizeof(alt)};
    add((uintptr_t)skies_retail_image, (uintptr_t)skies_retail_image + skies_retail_image_size);
    qsort(ranges, 0, sizeof(ranges[0]), by_from);
    for (i = 0; i < skies_retail_symbol_count && range_count < RANGES; i++) {
        if (skies_retail_symbols[i].host_size != 0) {
            add((uintptr_t)skies_retail_symbols[i].host,
                (uintptr_t)skies_retail_symbols[i].host + skies_retail_symbols[i].host_size);
        }
    }
    qsort(ranges, (size_t)range_count, sizeof(ranges[0]), by_from);
    for (k = 0, n = 0; k < range_count; k++) {
        if (n > 0 && ranges[k].from <= ranges[n - 1].to) {
            if (ranges[k].to > ranges[n - 1].to)
                ranges[n - 1].to = ranges[k].to;
        } else {
            ranges[n++] = ranges[k];
        }
    }
    range_count = n;
    low = ranges[0].from;
    high = ranges[n - 1].to;
    written = calloc(1, (high - low) / 8 + 1);
    sigaltstack(&ss, NULL);
    memset(&sa, 0, sizeof(sa));
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sa.sa_sigaction = on_trap;
    sigaction(SIGTRAP, &sa, &old_trap);
    sa.sa_sigaction = on_segv;
    sigaction(SIGSEGV, &sa, &old_segv);
    watching = 1;
    for (k = 0; k < range_count; k++) {
        mprotect((void *)ranges[k].from, ranges[k].to - ranges[k].from, PROT_NONE);
    }
    fprintf(stderr, "watching %d ranges, %lu KB\n", range_count, (unsigned long)((high - low) / 1024));
}

void harness_watch_stop(const char *path) {
    extern char __executable_start[];
    int k;
    FILE *f;
    if (!watching)
        return;
    watching = 0;
    for (k = 0; k < range_count; k++) {
        mprotect((void *)ranges[k].from, ranges[k].to - ranges[k].from, PROT_READ | PROT_WRITE);
    }
    f = fopen(path, "w");
    for (k = 0; k < SEEN; k++) {
        if (seen[k].rip != 0) {
            const unsigned char *p = (const unsigned char *)seen[k].address;
            uint32_t i;
            fprintf(f, "%lx %lx %u %u ", (unsigned long)(seen[k].address - (uintptr_t)__executable_start),
                    (unsigned long)(seen[k].rip - (uintptr_t)__executable_start), seen[k].size, seen[k].count);
            for (i = 0; i < seen[k].size && i < 16; i++)
                fprintf(f, "%02x", p[i]);
            fprintf(f, "\n");
        }
    }
    fclose(f);
    fprintf(stderr, "%u unwritten reads noted in %s\n", seen_count, path);
}
