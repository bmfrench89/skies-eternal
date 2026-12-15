/*
 * fmaf_check [COUNT]: __builtin_fmaf, as the game units call it, against the C library's
 * fmaf, bit for bit (docs/perf.md, item 4).
 *
 * Game code is built with -fno-builtin, so its fmaf calls were library calls. They now
 * call __builtin_fmaf, which the compiler turns into the CPU's fused multiply-add
 * (arm64, x86-64 with FMA) or, on a CPU without one, into the same library call. Both
 * round the exact a * b + c once, so the results must be identical; this checks it on
 * edge cases (zeros, infinities, NaNs, subnormals, halfway and cancelling cases) and on
 * COUNT random inputs (default 100 million), drawn both as raw bit patterns and from
 * ranges where products and addends meet.
 *
 *     cc -O2 -o build/perf/fmaf_check tools/perf/fmaf_check.c -lm && build/perf/fmaf_check
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The library's fmaf, through a pointer the compiler cannot see through. */
static float (*volatile library_fmaf)(float, float, float) = fmaf;

static uint64_t state = 0x9E3779B97F4A7C15ull;
static uint32_t next(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return (uint32_t)(state >> 16);
}

static float from_bits(uint32_t bits) {
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static uint32_t bits_of(float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static unsigned long long failures;

static void check(float a, float b, float c) {
    const float fused = __builtin_fmaf(a, b, c);
    const float library = library_fmaf(a, b, c);
    const uint32_t x = bits_of(fused), y = bits_of(library);
    /* NaNs compare as NaNs (their payloads may differ by CPU). */
    if (x != y && !(isnan(fused) && isnan(library))) {
        if (failures++ < 20) {
            printf("differs: fmaf(%a, %a, %a) = %a (builtin) vs %a (library)\n", a, b, c, fused, library);
        }
    }
}

/* A float near 2^exponent, with random mantissa bits and sign. */
static float near_power(int exponent) {
    const uint32_t bits = (next() & 0x807FFFFFu) | (uint32_t)((exponent + 127) & 0xFF) << 23;
    return from_bits(bits);
}

int main(int argc, char **argv) {
    const unsigned long long count = argc > 1 ? strtoull(argv[1], NULL, 10) : 100000000ull;
    static const float edges[] = {0.0f,      -0.0f,     1.0f,        -1.0f,      0.5f,      2.0f,
                                  INFINITY,  -INFINITY, NAN,         1e-45f,     -1e-45f,   1.17549435e-38f,
                                  3.4028235e38f, -3.4028235e38f, 1.0000001f, 0.99999994f, 3.0f, 0.1f};
    const size_t n = sizeof(edges) / sizeof(edges[0]);
    unsigned long long i;

    for (size_t x = 0; x < n; x++) {
        for (size_t y = 0; y < n; y++) {
            for (size_t z = 0; z < n; z++) {
                check(edges[x], edges[y], edges[z]);
            }
        }
    }
    for (i = 0; i < count; i++) {
        switch (i & 3) {
        case 0: /* any bit patterns */
            check(from_bits(next()), from_bits(next()), from_bits(next()));
            break;
        case 1: { /* the addend near the product, so they cancel or round at halfway */
            const int e = (int)(next() % 200) - 100;
            const int f = (int)(next() % 40) - 20;
            const float a = near_power(e), b = near_power(f);
            const float product = a * b;
            check(a, b, (next() & 1) ? -product : from_bits(bits_of(-product) ^ (next() & 0xFF)));
            break;
        }
        case 2: { /* subnormal results */
            check(near_power(-70 - (int)(next() % 10)), near_power(-60 - (int)(next() % 10)), near_power(-130));
            break;
        }
        default: { /* the ranges the game's transforms use */
            const int e = (int)(next() % 24) - 12;
            check(near_power(e), near_power((int)(next() % 24) - 12), near_power(e + (int)(next() % 8) - 4));
            break;
        }
        }
    }
    printf("%llu random and %zu edge-case inputs: %llu differ\n", count, n * n * n, failures);
    return failures != 0;
}
