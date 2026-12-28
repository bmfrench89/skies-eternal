/*
 * A language mod's characters as single bytes (text_page.h).
 */

#include "text_page.h"

#include "language.h"
#include "letters.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "letter_forms.h"

#define FORM_COUNT (sizeof(letter_forms) / sizeof(letter_forms[0]))
#define FIRST 0x80

/* Windows-1252's 0x80 to 0x9F; 0 where it has no character. The rest is Latin-1. */
static const uint16_t windows_1252[32] = {
    0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
    0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178,
};

/* What the game's own English text uses beyond ASCII: these bytes are never given away. */
static const unsigned char kept[] = {0x85, 0x91, 0x92, 0x93, 0x94, 0x96, 0x97, 0xAB, 0xBB, 0xD7};

static uint16_t page[256];
static uint32_t counts[0x10000];

unsigned int skies_windows_1252_unicode(unsigned int byte) {
    return byte >= 0x100 ? 0 : byte < 0x80 || byte >= 0xA0 ? byte : windows_1252[byte - 0x80];
}

unsigned int skies_text_page_unicode(unsigned int byte) { return byte < 0x100 ? page[byte] : 0; }

static unsigned int windows_1252_byte(unsigned int unicode) {
    unsigned int i;
    if (unicode >= 0xA0 && unicode < 0x100) {
        return unicode;
    }
    for (i = 0; i < 32; i++) {
        if (windows_1252[i] == unicode && unicode != 0) {
            return FIRST + i;
        }
    }
    return 0;
}

/* The one form a character takes in the page. */
static unsigned int fold(unsigned int unicode) {
    if (unicode >= 0xFF01 && unicode <= 0xFF5E) {
        return unicode - 0xFF01 + '!'; /* full width */
    }
    switch (unicode) {
    case 0x3000: /* the full-width space */
    case 0xA0:   /* the spaces that do not break a line, which the game never does by itself */
    case 0x202F:
    case 0x2009:
        return ' ';
    case 0x300A: /* the speaker's brackets */
        return 0xAB;
    case 0x300B:
        return 0xBB;
    case 0x300C: /* corner brackets */
        return 0x201C;
    case 0x300D:
        return 0x201D;
    case 0xAD: /* nothing to draw: a soft hyphen, a joiner, the mark some editors start a file with */
    case 0x200B:
    case 0x200C:
    case 0x200D:
    case 0xFEFF:
        return 0;
    case 0x3001:
        return ',';
    case 0x3002:
        return '.';
    case 0x301C:
        return '~';
    case 0x2010:
    case 0x2011:
    case 0x2212:
        return '-';
    case 0x2015:
    case 0x30FC:
        return 0x2014;
    case 0x30FB:
        return 0xB7;
    default:
        return unicode;
    }
}

static unsigned int joined(unsigned int letter, unsigned int mark) {
    size_t i;
    for (i = 0; i < FORM_COUNT; i++) {
        if (letter_forms[i][1] == letter && letter_forms[i][2] == mark) {
            return letter_forms[i][0];
        }
    }
    return 0;
}

static unsigned int without_mark(unsigned int letter) {
    size_t i;
    for (i = 0; i < FORM_COUNT; i++) {
        if (letter_forms[i][0] == letter) {
            return letter_forms[i][1];
        }
    }
    switch (letter) {
    case 0x2018:
    case 0x2019:
    case 0x201A:
        return '\'';
    case 0x201C:
    case 0x201D:
    case 0x201E:
        return '"';
    case 0x2013:
    case 0x2014:
        return '-';
    case 0x1E9E:
        return 0xDF;
    case 0x141:
        return 'L';
    case 0x142:
        return 'l';
    case 0x110:
        return 'D';
    case 0x111:
        return 'd';
    case 0x131:
        return 'i';
    case 0x18F:
        return 'E';
    case 0x259:
        return 'e';
    default:
        return 0;
    }
}

/* The next character of UTF-8 text; 0xFFFFFFFF, with nothing read, when the bytes are not. */
static unsigned int next_utf8_plain(const unsigned char **p, const unsigned char *end) {
    const unsigned char *s = *p;
    unsigned int c = s[0], extra, i, least;
    if (c < 0x80) {
        *p = s + 1;
        return c;
    }
    extra = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0;
    if (extra == 0 || (size_t)(end - s) <= extra) {
        return 0xFFFFFFFFu;
    }
    least = extra == 1 ? 0x80 : extra == 2 ? 0x800 : 0x10000;
    c &= 0x3Fu >> extra;
    for (i = 1; i <= extra; i++) {
        if ((s[i] & 0xC0) != 0x80) {
            return 0xFFFFFFFFu;
        }
        c = c << 6 | (s[i] & 0x3F);
    }
    if (c < least || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000)) {
        return 0xFFFFFFFFu;
    }
    *p = s + extra + 1;
    return c;
}

/* The same, with the marks typed after a letter joined to it. */
static unsigned int next_utf8(const unsigned char **p, const unsigned char *end) {
    unsigned int c = next_utf8_plain(p, end);
    if (c == 0xFFFFFFFFu) { /* a byte written as an escape: "\\xE9" */
        ++*p;
        return '?';
    }
    while (*p < end && **p >= 0x80) {
        const unsigned char *ahead = *p;
        const unsigned int mark = next_utf8_plain(&ahead, end);
        const unsigned int both = mark >= 0x300 && mark < 0x370 ? joined(c, mark) : 0;
        if (both == 0) {
            break;
        }
        c = both;
        *p = ahead;
    }
    return c;
}

static int is_utf8(const unsigned char *p, const unsigned char *end) {
    while (p < end) {
        if (next_utf8_plain(&p, end) == 0xFFFFFFFFu) {
            return 0;
        }
    }
    return 1;
}

static int is_shift_jis(const unsigned char *p, const unsigned char *end) {
    while (p < end) {
        if (*p < 0x80) {
            p++;
        } else if (p + 1 < end && skies_shift_jis_unicode((unsigned int)p[0] << 8 | p[1]) != 0) {
            p += 2;
        } else {
            return 0;
        }
    }
    return 1;
}

/* The next character in each SkiesTextReading. */
typedef unsigned int (*Reader)(const unsigned char **p, const unsigned char *end);

static unsigned int next_shift_jis(const unsigned char **p, const unsigned char *end) {
    const unsigned char *s = *p;
    unsigned int unicode;
    if (s[0] < 0x81 || s[0] > 0x98 || s + 1 >= end) {
        *p = s + 1;
        return s[0] < 0x80 ? s[0] : '?';
    }
    *p = s + 2;
    unicode = skies_shift_jis_unicode((unsigned int)s[0] << 8 | s[1]);
    return unicode != 0 ? unicode : '?';
}

static unsigned int next_windows_1252(const unsigned char **p, const unsigned char *end) {
    const unsigned int c = skies_windows_1252_unicode(*(*p)++);
    (void)end;
    return c != 0 ? c : '?';
}

static const Reader readers[] = {next_utf8, next_shift_jis, next_windows_1252};

SkiesTextReading skies_text_reading(const char *text, size_t length) {
    const unsigned char *p = (const unsigned char *)text, *end = p + length;
    return is_utf8(p, end) ? SKIES_READ_UTF_8 : is_shift_jis(p, end) ? SKIES_READ_SHIFT_JIS : SKIES_READ_WINDOWS_1252;
}

void skies_text_page_begin(void) {
    unsigned int i;
    memset(page, 0, sizeof(page));
    memset(counts, 0, sizeof(counts));
    for (i = 0; i < 0x80; i++) {
        page[i] = (uint16_t)i;
    }
    for (i = 0; i < sizeof(kept); i++) {
        page[kept[i]] = (uint16_t)skies_windows_1252_unicode(kept[i]);
    }
}

void skies_text_page_windows_1252(void) {
    unsigned int i;
    for (i = 0; i < 0x100; i++) {
        page[i] = (uint16_t)skies_windows_1252_unicode(i);
    }
}

void skies_text_page_count(SkiesTextReading reading, const char *text, size_t length) {
    const unsigned char *p = (const unsigned char *)text, *end = p + length;
    const Reader next = readers[reading];
    while (p < end) {
        const unsigned int c = fold(next(&p, end));
        if (c >= 0x80 && c < 0x10000) {
            counts[c]++;
        }
    }
}

static int by_count(const void *a, const void *b) {
    const unsigned int x = *(const uint16_t *)a, y = *(const uint16_t *)b;
    if (counts[x] != counts[y]) {
        return counts[x] > counts[y] ? -1 : 1;
    }
    return x < y ? -1 : x > y;
}

static unsigned int byte_of(unsigned int unicode) {
    unsigned int i;
    if (unicode < 0x80) {
        return unicode;
    }
    for (i = FIRST; i < 0x100; i++) {
        if (page[i] == unicode) {
            return i;
        }
    }
    return 0;
}

/* The byte `unicode` is drawn with: its own, or that of the letter without its accent. */
SkiesLetterSound skies_letter_sound(unsigned int unicode) {
    /* Greek's and Cyrillic's vowels, in both cases; the accented ones come down to these. */
    static const uint16_t vowels[] = {
        0x0391, 0x0395, 0x0397, 0x0399, 0x039F, 0x03A5, 0x03A9, 0x03B1, 0x03B5, 0x03B7, 0x03B9, 0x03BF,
        0x03C5, 0x03C9, 0x0410, 0x0415, 0x0418, 0x041E, 0x0423, 0x042B, 0x042D, 0x042E, 0x042F, 0x0404,
        0x0406, 0x0430, 0x0435, 0x0438, 0x043E, 0x0443, 0x044B, 0x044D, 0x044E, 0x044F, 0x0454, 0x0456,
        0xC6,   0xE6,   0xD8,   0xF8,   0x0152, 0x0153, 0x0131,
    };
    unsigned int c = unicode;
    size_t i;
    if (c == 0x0419 || c == 0x0439) {
        return SKIES_SOUND_CONSONANT; /* the short i, which is i with a mark */
    }
    for (; c != 0; c = c < 0x80 ? 0 : without_mark(c)) {
        if (c < 0x80) {
            if (strchr("aeiouyAEIOUY", (int)c) != NULL) {
                return SKIES_SOUND_VOWEL;
            }
            if ((c | 0x20) >= 'a' && (c | 0x20) <= 'z') {
                return SKIES_SOUND_CONSONANT;
            }
        }
        for (i = 0; i < sizeof(vowels) / sizeof(vowels[0]); i++) {
            if (vowels[i] == c) {
                return SKIES_SOUND_VOWEL;
            }
        }
    }
    return unicode >= 0xC0 && unicode < 0x2000 && unicode != 0xD7 && unicode != 0xF7 ? SKIES_SOUND_CONSONANT
                                                                                   : SKIES_SOUND_NONE;
}

static unsigned int nearest(unsigned int unicode) {
    unsigned int c = unicode, byte = byte_of(c);
    while (byte == 0 && c != 0) {
        c = without_mark(c);
        byte = c != 0 ? byte_of(c) : 0;
    }
    return byte != 0 ? byte : '?';
}

void skies_text_page_build(void (*dropped)(unsigned int unicode, unsigned int instead, void *context), void *context) {
    uint16_t *others = malloc(0x10000 * sizeof(*others));
    size_t count = 0, i;
    unsigned int c, slot = FIRST;
    if (others == NULL) {
        return;
    }
    for (c = 0x80; c < 0x10000; c++) {
        const unsigned int byte = counts[c] != 0 ? windows_1252_byte(c) : 0;
        if (byte != 0) {
            page[byte] = (uint16_t)c;
        } else if (counts[c] != 0) {
            others[count++] = (uint16_t)c;
        }
    }
    qsort(others, count, sizeof(*others), by_count);
    for (i = 0; i < count; i++) {
        if (!skies_letter_known(others[i])) {
            continue;
        }
        while (slot < 0x100 && page[slot] != 0) {
            slot++;
        }
        if (slot == 0x100) {
            break;
        }
        page[slot] = others[i];
    }
    for (i = 0; dropped != NULL && i < count; i++) {
        if (byte_of(others[i]) == 0) {
            dropped(others[i], page[nearest(others[i])], context);
        }
    }
    free(others);
}

size_t skies_text_page_convert(SkiesTextReading reading, const char *text, size_t length, unsigned char *out) {
    const unsigned char *p = (const unsigned char *)text, *end = p + length;
    size_t n = 0;
    while (p < end) {
        const unsigned int c = fold(readers[reading](&p, end));
        if (c != 0) {
            out[n++] = (unsigned char)(c < 0x80 ? c : nearest(c));
        }
    }
    return n;
}

size_t skies_text_to_utf8(SkiesTextReading reading, const char *text, size_t length, char *out) {
    const unsigned char *p = (const unsigned char *)text, *end = p + length;
    size_t n = 0;
    while (p < end) {
        const unsigned int c = fold(readers[reading](&p, end));
        if (c != 0) {
            n += skies_utf8_put(c, out + n);
        }
    }
    return n;
}

size_t skies_utf8_put(unsigned int unicode, char *out) {
    if (unicode < 0x80) {
        out[0] = (char)unicode;
        return 1;
    }
    if (unicode < 0x800) {
        out[0] = (char)(0xC0 | unicode >> 6);
        out[1] = (char)(0x80 | (unicode & 0x3F));
        return 2;
    }
    if (unicode < 0x10000) {
        out[0] = (char)(0xE0 | unicode >> 12);
        out[1] = (char)(0x80 | (unicode >> 6 & 0x3F));
        out[2] = (char)(0x80 | (unicode & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | unicode >> 18);
    out[1] = (char)(0x80 | (unicode >> 12 & 0x3F));
    out[2] = (char)(0x80 | (unicode >> 6 & 0x3F));
    out[3] = (char)(0x80 | (unicode & 0x3F));
    return 4;
}
