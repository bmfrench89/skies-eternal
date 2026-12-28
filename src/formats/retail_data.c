/*
 * The retail data loader (decision 0005): fills the game's data from the DOL on the
 * user's disc, using the tables tools/port/linkgen.py generates (retail_data.h).
 *
 * 1. The DOL must be the one the decomp matches (its SHA-1 is in the decomp's
 *    config.yml); any other build of the game has its data elsewhere. Another region's
 *    DOL that config/regions has a map for is first rebuilt in the US layout
 *    (region_dol.c, decision 0047), and loads as the US one does.
 * 2. The retail image gets the DOL's data sections as they are, then the swap
 *    program puts every scalar the units read in host byte order.
 * 3. Symbols laid out on their own are filled op by op. A retail pointer becomes the
 *    host address of what it points into: a symbol defined on its own (through its
 *    layout), the image, or a retail function. Anything else keeps its retail value
 *    and is counted, so the first use faults at an address that names it. An
 *    address at a symbol's end is one past that symbol, unless symbols.txt starts
 *    another object there: then it is that object (capture_file_name holds the start of
 *    the string lbl_802D9658, right after the table task_root_callbacks).
 */

#include "platform.h"
#include "../features/language/language.h"
#include "../features/language/language_mod.h"
#include "region_dol.h"
#include "retail_data.h"

#include <dolphin/types.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::retail_data"
#define DOL_HEADER_SIZE 0x100
#define DOL_SECTIONS 18
#define DOL_TEXT_SECTIONS 7

typedef struct Section {
    uint32_t offset;
    uint32_t address;
    uint32_t size;
} Section;

static const uint8_t *dol;      /* what the loader reads: the disc's DOL, or a copy --tables changed */
static const uint8_t *disc_dol; /* the disc's DOL as it is */
static uint32_t dol_size;
static Section sections[DOL_SECTIONS];
static uint32_t unresolved;

/* The game id of the disc when it is not the US one (decision 0047), else NULL. */
const char *skies_retail_region;

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* ------------------------------------------------------------------------- */
/* SHA-1 (FIPS 180-4), to recognise the DOL. */

typedef struct Sha1 {
    uint32_t state[5];
    uint64_t length;
    uint8_t block[64];
    uint32_t used;
} Sha1;

static uint32_t rol(uint32_t value, int bits) { return value << bits | value >> (32 - bits); }

static void sha1_block(Sha1 *sha, const uint8_t *block) {
    uint32_t w[80];
    uint32_t a = sha->state[0], b = sha->state[1], c = sha->state[2], d = sha->state[3], e = sha->state[4];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = be32(block + 4 * i);
    }
    for (; i < 80; i++) {
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    for (i = 0; i < 80; i++) {
        uint32_t f, k, t;
        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    sha->state[0] += a;
    sha->state[1] += b;
    sha->state[2] += c;
    sha->state[3] += d;
    sha->state[4] += e;
}

static void sha1_update(Sha1 *sha, const uint8_t *data, size_t size) {
    sha->length += size;
    while (size > 0) {
        uint32_t take = 64 - sha->used;
        if (take > size) {
            take = (uint32_t)size;
        }
        memcpy(sha->block + sha->used, data, take);
        sha->used += take;
        data += take;
        size -= take;
        if (sha->used == 64) {
            sha1_block(sha, sha->block);
            sha->used = 0;
        }
    }
}

static void sha1_hex(const uint8_t *data, size_t size, char out[41]) {
    static const char digits[] = "0123456789abcdef";
    Sha1 sha = {{0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}, 0, {0}, 0};
    uint64_t bits = (uint64_t)size * 8;
    uint8_t tail[8];
    int i;

    sha1_update(&sha, data, size);
    sha1_update(&sha, (const uint8_t *)"\x80", 1);
    while (sha.used != 56) {
        sha1_update(&sha, (const uint8_t *)"", 1);
    }
    for (i = 0; i < 8; i++) {
        tail[i] = (uint8_t)(bits >> (56 - 8 * i));
    }
    sha1_update(&sha, tail, 8);
    for (i = 0; i < 20; i++) {
        uint8_t byte = (uint8_t)(sha.state[i / 4] >> (24 - 8 * (i % 4)));
        out[2 * i] = digits[byte >> 4];
        out[2 * i + 1] = digits[byte & 15];
    }
    out[40] = '\0';
}

/* ------------------------------------------------------------------------- */
/* The DOL */

static BOOL parse_dol(void) {
    int i;

    if (dol_size < DOL_HEADER_SIZE) {
        return FALSE;
    }
    for (i = 0; i < DOL_SECTIONS; i++) {
        Section *section = &sections[i];
        section->offset = be32(dol + 4 * i);
        section->address = be32(dol + 0x48 + 4 * i);
        section->size = be32(dol + 0x90 + 4 * i);
        if (section->size != 0 && (section->offset > dol_size || section->size > dol_size - section->offset)) {
            return FALSE;
        }
    }
    return TRUE;
}

/* The DOL's bytes for [address, address + size), or NULL when they lie in no section
 * (zero-initialized data). */
static const uint8_t *retail_bytes(uint32_t address, uint32_t size) {
    int i;
    for (i = DOL_TEXT_SECTIONS; i < DOL_SECTIONS; i++) {
        const Section *section = &sections[i];
        if (address >= section->address && size <= section->size &&
            address - section->address <= section->size - size) {
            return dol + section->offset + (address - section->address);
        }
    }
    return NULL;
}

const unsigned char *skies_retail_disc_bytes(unsigned int address, unsigned int size) {
    const uint8_t *bytes;
    if (disc_dol == NULL) {
        return NULL;
    }
    bytes = retail_bytes(address, size);
    return bytes != NULL ? disc_dol + (bytes - dol) : NULL;
}

long skies_retail_dol_offset(unsigned int address, unsigned int size) {
    const uint8_t *bytes = disc_dol != NULL ? retail_bytes(address, size) : NULL;
    return bytes != NULL ? (long)(bytes - dol) : -1;
}

/* ------------------------------------------------------------------------- */
/* Pointers */

static uint32_t width_of(char kind) {
    switch (kind) {
    case 'h':
        return 2;
    case 'w':
    case 'p':
        return 4;
    case 'd':
        return 8;
    default:
        return 1;
    }
}

/* The host address of `offset` bytes into a symbol laid out on its own: inside an
 * element its ops describe, or at the same distance past the nearest element start
 * before it. */
static void *map_offset(const SkiesRetailSymbol *symbol, uint32_t offset) {
    uint32_t best_retail = 0;
    uint32_t best_host = 0;
    uint32_t i;

    for (i = 0; i < symbol->op_count; i++) {
        const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + i];
        uint32_t index;
        uint32_t start;
        if (offset < op->retail_offset || op->count == 0) {
            continue;
        }
        index = op->retail_stride != 0 ? (offset - op->retail_offset) / op->retail_stride : 0;
        if (index >= op->count) {
            index = op->count - 1;
        }
        start = op->retail_offset + index * op->retail_stride;
        if (start >= best_retail) {
            best_retail = start;
            best_host = op->host_offset + index * op->host_stride;
        }
    }
    return (uint8_t *)symbol->host + best_host + (offset - best_retail);
}

/* ------------------------------------------------------------------------- */
/* skies: mods. Tails (docs/new-moves.md part 2) */

/* A symbol laid out on its own whose ops run past its retail size has a tail: elements the
 * disc does not have (magic_records' records 62 and 63, for S-moves a mod adds). The loader
 * fills them from the bytes skies_retail_set_tail gave (retail layout), or leaves them
 * zero; their guest addresses are a block of their own from TAIL_BASE, past the text
 * extension (0x80360000) and below MEM1's guest addresses (0x90000000), each tail 16-byte
 * aligned, in symbol order. */
#define TAIL_BASE 0x80400000u
#define TAILS_MAX 8

typedef struct Tail {
    const SkiesRetailSymbol *symbol;
    uint32_t size;  /* the retail bytes past the symbol's size that its ops reach */
    uint32_t guest; /* the guest address of the tail's first byte */
    uint8_t *bytes; /* the bytes given (`size` of them), or NULL */
} Tail;

static Tail tails[TAILS_MAX];
static int tail_count = -1; /* -1 until find_tails */

static void find_tails(void) {
    uint32_t guest = TAIL_BASE;
    uint32_t i, j;

    tail_count = 0;
    for (i = 0; i < skies_retail_symbol_count; i++) {
        const SkiesRetailSymbol *symbol = &skies_retail_symbols[i];
        uint32_t extent = symbol->size;
        for (j = 0; j < symbol->op_count; j++) {
            const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + j];
            uint32_t end;
            if (op->count == 0) {
                continue;
            }
            end = op->retail_offset + (op->count - 1) * op->retail_stride + width_of(op->kind);
            if (end > extent) {
                extent = end;
            }
        }
        if (extent == symbol->size) {
            continue;
        }
        if (tail_count == TAILS_MAX) {
            skies_log(SKIES_LOG_ERROR, MODULE, "more than %d symbols run past their retail size; 0x%08X has no tail",
                      TAILS_MAX, symbol->address);
            continue;
        }
        tails[tail_count].symbol = symbol;
        tails[tail_count].size = extent - symbol->size;
        tails[tail_count].guest = guest;
        tails[tail_count].bytes = NULL;
        guest += (tails[tail_count].size + 15u) & ~15u;
        tail_count++;
    }
}

/* The tail of `symbol`, or NULL. */
static Tail *tail_of(const SkiesRetailSymbol *symbol) {
    int i;
    if (tail_count < 0) {
        find_tails();
    }
    for (i = 0; i < tail_count; i++) {
        if (tails[i].symbol == symbol) {
            return &tails[i];
        }
    }
    return NULL;
}

/* The tail guest address `address` lies in, or NULL. */
static const Tail *tail_at(uint32_t address) {
    int i;
    if (address < TAIL_BASE) {
        return NULL;
    }
    if (tail_count < 0) {
        find_tails();
    }
    for (i = 0; i < tail_count; i++) {
        if (address >= tails[i].guest && address - tails[i].guest < tails[i].size) {
            return &tails[i];
        }
    }
    return NULL;
}

/* The retail bytes [offset, offset + size) of `symbol`: the DOL's within its retail size, the
 * tail's past it; NULL (zeros) for a tail no one gave, or an element across the end. */
static const uint8_t *symbol_bytes(const SkiesRetailSymbol *symbol, uint32_t offset, uint32_t size) {
    const Tail *tail;
    if (offset + size <= symbol->size) {
        return retail_bytes(symbol->address + offset, size);
    }
    if (offset < symbol->size) {
        return NULL;
    }
    tail = tail_of(symbol);
    if (tail == NULL || tail->bytes == NULL || offset - symbol->size + size > tail->size) {
        return NULL;
    }
    return tail->bytes + (offset - symbol->size);
}

/* The tail that starts at retail address `end` (the retail end of its symbol), or NULL. */
static Tail *tail_from(uint32_t end) {
    int i;
    if (tail_count < 0) {
        find_tails();
    }
    for (i = 0; i < tail_count; i++) {
        if (tails[i].symbol->address + tails[i].symbol->size == end) {
            return &tails[i];
        }
    }
    return NULL;
}

int skies_retail_set_tail(unsigned int end, unsigned int offset, const unsigned char *bytes, unsigned int length) {
    Tail *tail = tail_from(end);
    if (tail == NULL || offset > tail->size || length > tail->size - offset) {
        return 0;
    }
    if (tail->bytes == NULL) {
        tail->bytes = calloc(1, tail->size);
        if (tail->bytes == NULL) {
            return 0;
        }
    }
    memcpy(tail->bytes + offset, bytes, length);
    return 1;
}

unsigned int skies_retail_tail_size(unsigned int end) {
    const Tail *tail = tail_from(end);
    return tail != NULL ? tail->size : 0;
}

unsigned int skies_retail_tail_guest(unsigned int end) {
    const Tail *tail = tail_from(end);
    return tail != NULL ? tail->guest : 0;
}

/* The number of symbols that start at or before `address` (by binary search). */
static uint32_t symbols_up_to(uint32_t address) {
    uint32_t low = 0, high = skies_retail_symbol_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (skies_retail_symbols[middle].address <= address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

/* symbols_up_to by table, for the retail pointers the game converts all the time: for
 * every 16 bytes of the span the symbols cover, the count at its first byte, then a step
 * past any symbol that starts inside it. The symbols are fixed tables in the binary, so
 * the table never changes once built. SKIES_SHADOW=guest checks it against the binary
 * search on every lookup (docs/perf.md). */
#define GRANULE_SHIFT 4
static uint32_t *granule_counts;
static uint32_t granule_base;
static uint32_t granule_span;
static int granules_built;
static int shadow_guest;

static void build_granules(void) {
    const SkiesRetailSymbol *last;
    uint32_t count;
    uint32_t g;
    uint32_t i = 0;

    if (skies_retail_symbol_count == 0) {
        return;
    }
    last = &skies_retail_symbols[skies_retail_symbol_count - 1];
    granule_base = skies_retail_symbols[0].address & ~((1u << GRANULE_SHIFT) - 1);
    granule_span = last->address + last->size + 1 - granule_base;
    count = (granule_span + (1u << GRANULE_SHIFT) - 1) >> GRANULE_SHIFT;
    granule_counts = malloc(sizeof(*granule_counts) * count);
    if (granule_counts == NULL) {
        granule_span = 0;
        return;
    }
    for (g = 0; g < count; g++) {
        uint32_t start = granule_base + (g << GRANULE_SHIFT);
        while (i < skies_retail_symbol_count && skies_retail_symbols[i].address <= start) {
            i++;
        }
        granule_counts[g] = i;
    }
}

static const SkiesRetailSymbol *find_symbol(uint32_t address) {
    uint32_t low;

    if (!granules_built) {
        const char *shadow = getenv("SKIES_SHADOW");
        shadow_guest = shadow != NULL && strstr(shadow, "guest") != NULL;
        build_granules();
        granules_built = 1;
    }
    if (address - granule_base < granule_span) {
        low = granule_counts[(address - granule_base) >> GRANULE_SHIFT];
        while (low < skies_retail_symbol_count && skies_retail_symbols[low].address <= address) {
            low++;
        }
        if (shadow_guest && low != symbols_up_to(address)) {
            skies_log(SKIES_LOG_FATAL, MODULE, "SKIES_SHADOW=guest: the table finds %u symbols up to 0x%08X, the search %u",
                      low, address, symbols_up_to(address));
            abort();
        }
    } else {
        low = symbols_up_to(address);
    }
    return low > 0 ? &skies_retail_symbols[low - 1] : NULL;
}

/* The retail function at `address`, or NULL; `index` gets its place in the table. */
static void (*find_function(uint32_t address, uint32_t *index))(void) {
    uint32_t low = 0, high = skies_retail_function_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (skies_retail_functions[middle].address < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low < skies_retail_function_count && skies_retail_functions[low].address == address) {
        *index = low;
        return skies_retail_functions[low].host;
    }
    return NULL;
}

/* The functions resolve has found, by address. The game converts the same few function
 * pointers over and over: the motion code calls each channel's reader and interpolator
 * through HOST(), about 5,000 times a tick in the opening's busiest stretch, and each was a
 * search of the symbols and then of the functions (2.6% of the game thread on an Odin 2
 * Portal there, 2026-12-18). A slot holds the address in its high half and the function's
 * index + 1 in its low half, read and written whole, so a thread that reads it while
 * another writes it sees one or the other. Its answer is the search's: a function lies
 * below every symbol and the image, and the text extension is above the DOL's sections. */
#define FUNCTION_SLOTS 256
static _Atomic uint64_t function_slots[FUNCTION_SLOTS];

/* The host address of retail address `address`: what it points into (a symbol laid out on
 * its own, the image, the text extension) or the retail function at it; a symbol's end is
 * one past it unless another object starts there. Anything else keeps its value, and the
 * first 16 are logged. */
static void *resolve(uint32_t address) {
    const SkiesRetailSymbol *symbol;
    void (*function)(void);
    _Atomic uint64_t *slot = &function_slots[(address >> 2) & (FUNCTION_SLOTS - 1)];
    uint64_t found;

    if (address == 0) {
        return NULL;
    }
    found = atomic_load_explicit(slot, memory_order_relaxed);
    if (found >> 32 == address && !shadow_guest) {
        return (void *)skies_retail_functions[(uint32_t)found - 1].host;
    }
    symbol = find_symbol(address);
    if (symbol != NULL && address - symbol->address < symbol->size) {
        return map_offset(symbol, address - symbol->address);
    }
    if (symbol != NULL && address - symbol->address == symbol->size && !(symbol->flags & SKIES_RETAIL_END_OBJECT) &&
        (symbol + 1 == skies_retail_symbols + skies_retail_symbol_count || symbol[1].address != address)) {
        return (uint8_t *)symbol->host + symbol->host_size; /* one past the end */
    }
    if (address >= skies_retail_image_start && address - skies_retail_image_start <= skies_retail_image_size) {
        return skies_retail_image + (address - skies_retail_image_start);
    }
    /* skies: mods. A tail's elements (above). */
    {
        const Tail *tail = tail_at(address);
        if (tail != NULL) {
            return map_offset(tail->symbol, tail->symbol->size + (address - tail->guest));
        }
    }
    /* skies: language. The text too long for its US object (decisions 0048 and 0049). */
    if (skies_text_extension != NULL && address >= skies_text_extension_base &&
        address - skies_text_extension_base < skies_text_extension_size) {
        return skies_text_extension + (address - skies_text_extension_base);
    }
    {
        uint32_t index;
        function = find_function(address, &index);
        if (function != NULL) {
            atomic_store_explicit(slot, (uint64_t)address << 32 | (index + 1), memory_order_relaxed);
            return (void *)function;
        }
    }
    if (unresolved++ < 16) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "retail pointer 0x%08X points at nothing the port defines", address);
    }
    return (void *)(uintptr_t)address;
}

/* ------------------------------------------------------------------------- */
/* Guest addresses (src/game/include/guest.h) */

/* Host order of the symbols laid out on their own, and of the functions. */
static uint32_t *symbols_by_host;
static uint32_t *functions_by_host;

static int compare_symbol_hosts(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)skies_retail_symbols[*(const uint32_t *)a].host;
    uintptr_t y = (uintptr_t)skies_retail_symbols[*(const uint32_t *)b].host;
    return x < y ? -1 : x > y;
}

static int compare_function_hosts(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)skies_retail_functions[*(const uint32_t *)a].host;
    uintptr_t y = (uintptr_t)skies_retail_functions[*(const uint32_t *)b].host;
    return x < y ? -1 : x > y;
}

static uint32_t *host_order(uint32_t count, int (*compare)(const void *, const void *)) {
    uint32_t *order = malloc(sizeof(*order) * (count ? count : 1));
    uint32_t i;
    for (i = 0; i < count; i++) {
        order[i] = i;
    }
    qsort(order, count, sizeof(*order), compare);
    return order;
}

/* The retail offset of `offset` host bytes into a symbol laid out on its own; the
 * inverse of map_offset. */
static uint32_t unmap_offset(const SkiesRetailSymbol *symbol, uint32_t offset) {
    uint32_t best_retail = 0;
    uint32_t best_host = 0;
    uint32_t i;

    for (i = 0; i < symbol->op_count; i++) {
        const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + i];
        uint32_t index;
        uint32_t start;
        if (offset < op->host_offset || op->count == 0) {
            continue;
        }
        index = op->host_stride != 0 ? (offset - op->host_offset) / op->host_stride : 0;
        if (index >= op->count) {
            index = op->count - 1;
        }
        start = op->host_offset + index * op->host_stride;
        if (start >= best_host) {
            best_host = start;
            best_retail = op->retail_offset + index * op->retail_stride;
        }
    }
    return best_retail + (offset - best_host);
}

static uint8_t *mem1_base(void) { return OSPhysicalToCached(0); }

/* MEM1's host base for the game units' inline conversions (src/prelude/skies_prelude.h);
 * NULL until the first conversion here sets it. */
unsigned char *skies_mem1_host;

/* The guest address of `host`, or 0 when it has none. */
uint32_t skies_guest_address_lookup(const void *host) {
    uintptr_t p = (uintptr_t)host;
    uintptr_t mem1 = (uintptr_t)mem1_base();
    uintptr_t image = (uintptr_t)skies_retail_image;
    uint32_t low, high;

    if (host == NULL) {
        return 0;
    }
    if (p >= mem1 && p - mem1 < SKIES_MEM1_SIZE) {
        return SKIES_GUEST_MEM1 + (uint32_t)(p - mem1);
    }
    if (p >= image && p - image <= skies_retail_image_size) {
        return skies_retail_image_start + (uint32_t)(p - image);
    }
    if (skies_text_extension != NULL && p >= (uintptr_t)skies_text_extension &&
        p - (uintptr_t)skies_text_extension < skies_text_extension_size) {
        return skies_text_extension_base + (uint32_t)(p - (uintptr_t)skies_text_extension);
    }
    if (symbols_by_host == NULL) {
        symbols_by_host = host_order(skies_retail_symbol_count, compare_symbol_hosts);
        functions_by_host = host_order(skies_retail_function_count, compare_function_hosts);
    }
    low = 0;
    high = skies_retail_symbol_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if ((uintptr_t)skies_retail_symbols[symbols_by_host[middle]].host <= p) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low > 0) {
        const SkiesRetailSymbol *symbol = &skies_retail_symbols[symbols_by_host[low - 1]];
        uintptr_t offset = p - (uintptr_t)symbol->host;
        if (offset < symbol->host_size) {
            uint32_t retail = unmap_offset(symbol, (uint32_t)offset);
            if (retail >= symbol->size) {
                /* skies: mods. A tail's element (above), or past the end of a symbol without one. */
                const Tail *tail = tail_of(symbol);
                if (tail != NULL && retail - symbol->size < tail->size) {
                    return tail->guest + (retail - symbol->size);
                }
            }
            return symbol->address + retail;
        }
    }
    low = 0;
    high = skies_retail_function_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if ((uintptr_t)skies_retail_functions[functions_by_host[middle]].host < p) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low < skies_retail_function_count && (uintptr_t)skies_retail_functions[functions_by_host[low]].host == p) {
        return skies_retail_functions[functions_by_host[low]].address;
    }
    return 0;
}

uint32_t skies_guest_address(const void *host) {
    uint32_t guest;

    if (skies_mem1_host == NULL) {
        skies_mem1_host = mem1_base();
    }
    if (host == NULL) {
        return 0;
    }
    guest = skies_guest_address_lookup(host);
    if (guest == 0) {
        skies_log(SKIES_LOG_FATAL, MODULE, "host address %p has no guest address: it is outside MEM1 and the retail data",
                  host);
        abort();
    }
    return guest;
}

void *skies_host_address(uint32_t guest) {
    if (skies_mem1_host == NULL) {
        skies_mem1_host = mem1_base();
    }
    if (guest >= SKIES_GUEST_MEM1 && guest - SKIES_GUEST_MEM1 < SKIES_MEM1_SIZE) {
        return mem1_base() + (guest - SKIES_GUEST_MEM1);
    }
    return resolve(guest);
}

/* The game units' out-of-line conversions (src/prelude/skies_prelude.h): the same. */
void *skies_host_address_slow(uint32_t guest) { return skies_host_address(guest); }
uint32_t skies_guest_address_slow(const void *host) { return skies_guest_address(host); }

/* ------------------------------------------------------------------------- */
/* Writes in the game's view (--cheat, src/features/cheats/cheats.c) */

/* The host byte that holds the retail byte `offset` bytes into a symbol laid out on its
 * own: inside an element its ops describe, reversed within a swapped scalar. NULL, with
 * the reason in `why`, for a pointer's bytes or bytes no op describes. */
static uint8_t *symbol_byte(const SkiesRetailSymbol *symbol, uint32_t offset, char *why, size_t why_size) {
    uint32_t i;

    for (i = 0; i < symbol->op_count; i++) {
        const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + i];
        uint32_t width = width_of(op->kind);
        uint32_t index;
        uint32_t position;
        if (offset < op->retail_offset || op->count == 0) {
            continue;
        }
        index = op->retail_stride != 0 ? (offset - op->retail_offset) / op->retail_stride : 0;
        if (index >= op->count) {
            continue;
        }
        position = offset - op->retail_offset - index * op->retail_stride;
        if (position >= width) {
            continue;
        }
        if (op->kind == 'p') {
            snprintf(why, why_size, "+0x%X is part of a pointer, which the port keeps as a host pointer", offset);
            return NULL;
        }
        return (uint8_t *)symbol->host + op->host_offset + index * op->host_stride +
               (op->kind == 'b' ? position : width - 1 - position);
    }
    snprintf(why, why_size, "+0x%X has no place in the port's layout of it", offset);
    return NULL;
}

/* The host byte that holds the initialized image byte at `offset`: reversed within a
 * scalar the swap program put in host order, in place otherwise. */
static uint8_t *image_byte(uint32_t offset) {
    uint32_t i;

    for (i = 0; i < skies_retail_swap_count; i++) {
        const SkiesRetailSwap *swap = &skies_retail_swaps[i];
        uint32_t width = width_of(swap->kind);
        uint32_t index;
        uint32_t position;
        if (offset < swap->offset || swap->count == 0) {
            continue;
        }
        index = swap->stride != 0 ? (offset - swap->offset) / swap->stride : 0;
        if (index >= swap->count) {
            continue;
        }
        position = offset - swap->offset - index * swap->stride;
        if (position < width) {
            return skies_retail_image + swap->offset + index * swap->stride + width - 1 - position;
        }
    }
    return skies_retail_image + offset;
}

/* Why a retail address outside the retail data has no place on the port. */
static void retail_range_reason(uint32_t address, char *why, size_t why_size) {
    uint32_t start = skies_retail_image_start;

    if (address >= 0x80000000u && address < start) {
        snprintf(why, why_size, "it is below the retail data (the OS globals and the game's code)");
    } else if (address >= start && address < 0x81800000u) {
        snprintf(why, why_size, "it is past the retail data, in the console's heap. The port's heap starts elsewhere "
                 "and holds larger host objects, so a retail heap address names nothing on the port; "
                 "address a heap record through the pointer that holds it ([POINTER]+OFFSET)");
    } else {
        snprintf(why, why_size, "it is not a MEM1 address (0x80000000 to 0x817FFFFF)");
    }
}

int skies_retail_write_target(uint32_t address, uint32_t size, uint8_t *bytes[], char *why, size_t why_size) {
    const SkiesRetailSymbol *symbol = find_symbol(address);
    uint32_t start = skies_retail_image_start;
    uint32_t k;

    if (symbol != NULL && address - symbol->address < symbol->size) {
        uint32_t offset = address - symbol->address;
        if (size > symbol->size - offset) {
            snprintf(why, why_size, "it runs past the end of the symbol at 0x%08X (0x%X bytes), which the port lays "
                     "out on its own", symbol->address, symbol->size);
            return 0;
        }
        for (k = 0; k < size; k++) {
            char reason[160];
            bytes[k] = symbol_byte(symbol, offset + k, reason, sizeof(reason));
            if (bytes[k] == NULL) {
                snprintf(why, why_size, "it falls in the symbol at 0x%08X (0x%X bytes), which the port lays out on "
                         "its own with a host layout, and %s", symbol->address, symbol->size, reason);
                return 0;
            }
        }
        return 1;
    }
    if (address >= start && address - start < skies_retail_image_size) {
        uint32_t offset = address - start;
        uint32_t initialized = 0;
        if (size > skies_retail_image_size - offset) {
            snprintf(why, why_size, "it runs past the end of the retail data");
            return 0;
        }
        for (k = 0; k < size; k++) {
            initialized += retail_bytes(address + k, 1) != NULL;
        }
        if (initialized == size) {
            for (k = 0; k < size; k++) {
                bytes[k] = image_byte(offset + k);
            }
            return 1;
        }
        if (initialized != 0) {
            snprintf(why, why_size, "it spans the end of initialized data");
            return 0;
        }
        /* Zero-initialized data: no swap describes it; the game's own stores put it in
         * host order at the width they use, taken to be the write's. */
        for (k = 0; k < size; k++) {
            bytes[k] = skies_retail_image + offset + size - 1 - k;
        }
        return 1;
    }
    retail_range_reason(address, why, why_size);
    return 0;
}

void *skies_retail_pointer_slot(uint32_t address, int *host_pointer, char *why, size_t why_size) {
    const SkiesRetailSymbol *symbol = find_symbol(address);
    uint32_t start = skies_retail_image_start;
    uint32_t i;

    if (symbol != NULL && address - symbol->address < symbol->size) {
        uint32_t offset = address - symbol->address;
        for (i = 0; i < symbol->op_count; i++) {
            const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + i];
            uint32_t index;
            if (offset < op->retail_offset || op->count == 0 || (op->kind != 'p' && op->kind != 'w')) {
                continue;
            }
            index = op->retail_stride != 0 ? (offset - op->retail_offset) / op->retail_stride : 0;
            if (index < op->count && offset == op->retail_offset + index * op->retail_stride) {
                *host_pointer = op->kind == 'p';
                return (uint8_t *)symbol->host + op->host_offset + index * op->host_stride;
            }
        }
        snprintf(why, why_size, "+0x%X of the symbol at 0x%08X, which the port lays out on its own, is not a "
                 "pointer or a word", offset, symbol->address);
        return NULL;
    }
    if (address >= start && address - start < skies_retail_image_size) {
        uint32_t offset = address - start;
        if (skies_retail_image_size - offset < 4 || (address & 3) != 0) {
            snprintf(why, why_size, "a pointer slot is 4 aligned bytes inside the retail data");
            return NULL;
        }
        *host_pointer = 0;
        if (retail_bytes(address, 4) == NULL || image_byte(offset) == skies_retail_image + offset + 3) {
            return skies_retail_image + offset; /* zero-initialized, or a swapped word: host order */
        }
        snprintf(why, why_size, "nothing declares the initialized data there as a word or a pointer");
        return NULL;
    }
    retail_range_reason(address, why, why_size);
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* Loading */

static void swap_in_place(uint8_t *p, char kind) {
    uint8_t t;
    switch (kind) {
    case 'h':
        t = p[0], p[0] = p[1], p[1] = t;
        break;
    case 'w':
        t = p[0], p[0] = p[3], p[3] = t;
        t = p[1], p[1] = p[2], p[2] = t;
        break;
    case 'd':
        t = p[0], p[0] = p[7], p[7] = t;
        t = p[1], p[1] = p[6], p[6] = t;
        t = p[2], p[2] = p[5], p[5] = t;
        t = p[3], p[3] = p[4], p[4] = t;
        break;
    default:
        break;
    }
}

static void load_image(void) {
    uint32_t start = skies_retail_image_start;
    uint32_t end = start + skies_retail_image_size;
    uint32_t i, j;

    memset(skies_retail_image, 0, skies_retail_image_size);
    for (i = DOL_TEXT_SECTIONS; i < DOL_SECTIONS; i++) {
        const Section *section = &sections[i];
        uint32_t low = section->address > start ? section->address : start;
        uint32_t high = section->address + section->size < end ? section->address + section->size : end;
        if (section->size != 0 && low < high) {
            memcpy(skies_retail_image + (low - start), dol + section->offset + (low - section->address), high - low);
        }
    }
    for (i = 0; i < skies_retail_swap_count; i++) {
        const SkiesRetailSwap *swap = &skies_retail_swaps[i];
        for (j = 0; j < swap->count; j++) {
            swap_in_place(skies_retail_image + swap->offset + j * swap->stride, swap->kind);
        }
    }
}

static void load_symbol(const SkiesRetailSymbol *symbol) {
    uint8_t *host = symbol->host;
    uint32_t i, j;

    memset(host, 0, symbol->host_size);
    for (i = 0; i < symbol->op_count; i++) {
        const SkiesRetailOp *op = &skies_retail_ops[symbol->first_op + i];
        uint32_t width = width_of(op->kind);
        if (op->kind == 'b' && op->retail_stride == 1 && op->host_stride == 1 &&
            op->retail_offset + op->count <= symbol->size) {
            const uint8_t *source = retail_bytes(symbol->address + op->retail_offset, op->count);
            if (source != NULL) {
                memcpy(host + op->host_offset, source, op->count);
            }
            continue;
        }
        for (j = 0; j < op->count; j++) {
            /* skies: mods. Past the retail size, the tail's bytes (symbol_bytes). */
            const uint8_t *source = symbol_bytes(symbol, op->retail_offset + j * op->retail_stride, width);
            uint8_t *target = host + op->host_offset + j * op->host_stride;
            if (source == NULL) {
                continue;
            }
            if (op->kind == 'p') {
                void *pointer = resolve(be32(source));
                memcpy(target, &pointer, sizeof(pointer));
            } else {
                memcpy(target, source, width);
                swap_in_place(target, op->kind);
            }
        }
    }
}

/*
 * apply_language_mod (port).
 * Game: the menus in a language mod's words (decision 0058).
 * In: whether the DOL is the one rebuilt from the European disc.
 * Out: whether they were put in; 0 unless --language names a mod. Side effects: replaces `dol`.
 * Confirmed: a Catalan and a Russian mod over the US disc and from the European disc alone.
 */
static int apply_language_mod(int rebuilt) {
    const char *folder = skies_language_open_mod();
    char what[80];
    uint8_t *copy;
    int applied = 0;
    if (folder == NULL) {
        return 0;
    }
    snprintf(what, sizeof(what), "mods/%s", folder);
    copy = malloc(dol_size);
    if (copy != NULL) {
        memcpy(copy, dol, dol_size);
        applied = skies_region_strings_apply_mod(SKIES_DISC_EU, what, copy, dol_size, rebuilt, skies_language_mod_menu,
                                                 sha1_hex);
    }
    if (applied) {
        dol = copy;
    } else {
        free(copy);
    }
    skies_language_mod_text(applied);
    return applied;
}

/* The US-layout DOL as it was before any language, and whether it came from the European disc:
 * for the translators' tools (language_tools.c). */
static const uint8_t *plain_dol;
static uint32_t plain_dol_size;
static int plain_dol_rebuilt;

const unsigned char *skies_retail_data_plain_dol(unsigned int *size, int *rebuilt) {
    *size = plain_dol_size;
    *rebuilt = plain_dol_rebuilt;
    return plain_dol;
}

/* skies: language. French, German or Spanish (decision 0049): the European disc's string tables
 * over the executable's text, by the map config/regions/GEAP8P-strings.json (region_text.c), in
 * a copy of the DOL. If they cannot be applied, the menus stay English.
 * From the European disc alone, its English too when a fan translation took its place (0058). */
static void apply_language_strings(int rebuilt) {
    SkiesDisc *disc = NULL;
    const char *code = skies_language_strings(&disc);
    char file[32];
    size_t eu_size = 0, sot_size = 0;
    uint8_t *eu, *sot, *copy;

    plain_dol = dol;
    plain_dol_size = dol_size;
    plain_dol_rebuilt = rebuilt;
    if (code == NULL) {
        if (apply_language_mod(rebuilt) || !rebuilt) {
            return;
        }
        /* The European disc's English, which a fan translation may have replaced (decision 0058). */
        code = "en";
        disc = skies_disc_get(SKIES_DISC_EU);
        if (disc == NULL) {
            return;
        }
    }
    snprintf(file, sizeof(file), "%s", skies_region_strings_file(SKIES_DISC_EU, code));
    eu = skies_disc_read_dol(disc, &eu_size);
    sot = skies_disc_read(disc, file, &sot_size);
    copy = malloc(dol_size);
    if (eu != NULL && sot != NULL && copy != NULL) {
        SkiesStringTable table = {sot, sot_size};
        memcpy(copy, dol, dol_size);
        if (skies_region_strings_apply(SKIES_DISC_EU, code, copy, dol_size, rebuilt, eu, (uint32_t)eu_size, &table,
                                       sha1_hex)) {
            dol = copy;
            copy = NULL;
        }
    } else {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s cannot be read from %s: the menus stay English", file,
                  skies_disc_name(SKIES_DISC_EU));
    }
    free(copy);
    free(sot);
    free(eu);
}

/* skies: mods. Each tail's first and last bytes lead from their guest addresses to the host
 * bytes past the symbol's retail end and back; logged, as the record of the tails. */
static void check_tails(void) {
    int i;
    if (tail_count < 0) {
        find_tails();
    }
    for (i = 0; i < tail_count; i++) {
        const Tail *tail = &tails[i];
        uint32_t ends[2] = {tail->guest, tail->guest + tail->size - 1};
        int good = 1, k;
        for (k = 0; k < 2; k++) {
            uint8_t *host = map_offset(tail->symbol, tail->symbol->size + (ends[k] - tail->guest));
            if (resolve(ends[k]) != host || skies_guest_address_lookup(host) != ends[k]) {
                good = 0;
            }
        }
        skies_log(good ? SKIES_LOG_INFO : SKIES_LOG_ERROR, MODULE,
                  "0x%08X runs %u bytes past its retail end: guest 0x%08X, %s%s", tail->symbol->address, tail->size,
                  tail->guest, tail->bytes != NULL ? "given by the tables" : "zeros",
                  good ? "" : "; its guest addresses do not lead back to it");
    }
}

int skies_retail_data_load(void) {
    s32 size = 0;
    char sha1[41];
    uint32_t i, loaded = 0;

    dol = DVDGetDOLLocation(&size);
    if (dol == NULL || size <= 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the disc has no main program (DOL)");
        return 0;
    }
    dol_size = (uint32_t)size;
    sha1_hex(dol, dol_size, sha1);
    if (strcmp(sha1, skies_retail_dol_sha1) != 0) {
        /* skies: another region's disc (decision 0047) plays through a US-layout copy of
         * its executable's data. */
        const SkiesRegionMap *region = skies_region_map_for(sha1);
        char header[41];
        if (region == NULL && dol_size >= 0x100) { /* a fan translation of it (decision 0058) */
            sha1_hex(dol, 0x100, header);
            region = skies_region_map_like(header);
        }
        uint32_t rebuilt_size = 0;
        uint8_t *rebuilt = region != NULL ? skies_region_build_dol(region, dol, dol_size, &rebuilt_size, sha1_hex) : NULL;
        if (region == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "the disc's main program has SHA-1 %s; Skies of Arcadia Legends (USA) "
                      "has %s, and no other version the port knows has that one", sha1, skies_retail_dol_sha1);
            return 0;
        }
        if (rebuilt == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "the disc's main program (%s, SHA-1 %s) could not be laid out as the "
                      "US one", region->id, sha1);
            return 0;
        }
        skies_retail_region = region->id;
        /* The EU disc has FontData.EU, not FontData.US, and single-byte text: English
         * from it takes decision 0046's European font and text path. */
        skies_language_use_eu_disc_as_primary();
        dol = rebuilt;
        dol_size = rebuilt_size;
        apply_language_strings(1);
    } else if (skies_language_wants_japanese()) {
        /* skies: language. Japanese (decision 0048): the Japanese disc's executable text over
         * the US data, by the map config/regions/GEAJ8P-text.json (region_text.c). If it
         * cannot be applied, the language says so and English plays. */
        size_t japanese_size = 0;
        unsigned char *japanese = skies_disc_read_dol(skies_disc_get(SKIES_DISC_JP), &japanese_size);
        uint8_t *copy = malloc(dol_size);
        int applied = 0;
        if (japanese != NULL && copy != NULL) {
            memcpy(copy, dol, dol_size);
            applied = skies_region_text_apply(SKIES_DISC_JP, copy, dol_size, japanese, (uint32_t)japanese_size, sha1_hex);
        }
        free(japanese);
        if (applied) {
            dol = copy;
        } else {
            free(copy);
        }
        skies_language_executable_text(applied);
    } else {
        apply_language_strings(0);
    }
    if (!parse_dol()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the disc's main program has a malformed header");
        return 0;
    }
    disc_dol = dol;
    /* skies: --tables (decision 0025) changes the data tables in a copy of the DOL, so
     * everything below loads them as if the disc held them. Without it, nothing changes. */
    {
        uint8_t *copy = malloc(dol_size);
        if (copy == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "out of memory copying the DOL");
            return 0;
        }
        memcpy(copy, dol, dol_size);
        if (!skies_tables_apply_dol(copy, dol_size)) {
            free(copy);
            skies_log(SKIES_LOG_ERROR, MODULE, "--tables: the tables cannot be loaded as given (above)");
            return 0;
        }
        dol = copy;
    }

    load_image();
    for (i = 0; i < skies_retail_symbol_count; i++) {
        if (skies_retail_symbols[i].flags & SKIES_RETAIL_LOAD) {
            load_symbol(&skies_retail_symbols[i]);
            loaded++;
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "loaded %u bytes of retail data and %u symbols laid out on their own; "
              "%u retail pointers kept their retail value", skies_retail_image_size, loaded, unresolved);
    check_tails();
    return 1;
}
