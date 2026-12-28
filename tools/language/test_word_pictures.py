"""The pictures with words inside model files (src/features/language/word_pictures.c,
docs/language.md "Pictures inside a model") on made-up files: built with the system's C
compiler against stubs of what it calls."""

from __future__ import annotations

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]

HARNESS = r"""
#include "disc_source.h"
#include "language.h"
#include "platform.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int active = 1, own_disc = 0, japanese = 1, reads = 0;
int skies_language_is_mod(void) { return 0; }
int skies_language_active(void) { return active; }
int skies_language_runs_from_its_disc(void) { return own_disc; }
int skies_language_japanese(void) { return japanese; }
int skies_language_script_value(void) { return japanese ? 0 : 2; }
SkiesDisc *skies_disc_get(const char *id) {
    return (SkiesDisc *)(size_t)(strcmp(id, japanese ? SKIES_DISC_JP : SKIES_DISC_EU) == 0);
}
unsigned char *skies_aklz_unpack(const unsigned char *data, size_t length, size_t *out) {
    (void)data; (void)length; (void)out;
    return NULL;
}
int skies_disc_same_text(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0;
        if (a[i] == 0) return 1;
    }
    return 1;
}
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    (void)level; (void)module; (void)format;
}

static void be(unsigned char *p, unsigned int v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

typedef struct { const char *name; unsigned int size; int fill; } Image;

/* A model file of `count` textures: `host` gives the table in this machine's order, as the game
 * has it once loaded. at[i] is where image i starts. */
static size_t at[8];
static unsigned char *model(const Image *images, unsigned int count, int host, size_t *length) {
    unsigned char *file = calloc(1, 0x10000), *table = file + 0x20;
    unsigned int offset = 0x20, i;
    size_t end = 0x20 + 4 + count * 0x2C + 12; /* after zero padding */
    if (host) { memcpy(file + 0x10, &offset, 4); memcpy(table, &count, 4); }
    else { be(file + 0x10, offset); be(table, count); }
    for (i = 0; i < count; i++) {
        unsigned char *entry = table + 4 + 0x2C * i;
        strcpy((char *)entry, images[i].name);
        if (host) memcpy(entry + 0x28, &images[i].size, 4); else be(entry + 0x28, images[i].size);
        memset(file + end, images[i].fill, images[i].size);
        memcpy(file + end, "GCIX", 4);
        memcpy(file + end + 0x10, "GVRT", 4);
        at[i] = end;
        end += images[i].size;
    }
    *length = end;
    return file;
}

unsigned char *skies_disc_read(SkiesDisc *disc, const char *path, size_t *length) {
    static const Image tag[] = {{"te102000", 0x40, 0xBB}, {"ts102007", 0x2020, 0xBB}};
    static const Image other[] = {{"ts103999", 0x2020, 0xBB}};
    static const Image ships[] = {{"ts104001", 0x840, 0xBB}, {"xxx_0ts105023", 0x840, 0xB0}, {"xxx_1ts105023", 0x840, 0xB1},
                                  {"xxx_2ts105023", 0x840, 0xB2}, {"ts105023", 0x2000, 0xBF}};
    size_t keep[8];
    unsigned char *file = NULL;
    char from_root[64];
    assert(disc != NULL);
    /* An imported disc keeps every file a picture is read from (disc_import.h). */
    snprintf(from_root, sizeof(from_root), "/%s", path);
    assert(skies_language_picture_file(from_root));
    assert(!skies_language_picture_file("/bchara/mz003.mld") && !skies_language_picture_file("/field/a002a.mld"));
    reads++;
    memcpy(keep, at, sizeof(at));
    if (strcmp(path, "bchara/mb007.mld") == 0) file = model(tag, 2, 0, length);
    if (strcmp(path, "bchara/mg115.mld") == 0) file = model(other, 1, 0, length); /* another's tag */
    if (strcmp(path, "field/a500a.mld") == 0) file = model(ships, 5, 0, length);
    memcpy(at, keep, sizeof(at));
    return file;
}

static void unchanged(const char *name) {
    const Image image = {name, 0x2020, 0xAA};
    size_t length;
    unsigned char *file = model(&image, 1, 1, &length), *before = malloc(length);
    memcpy(before, file, length);
    skies_language_word_pictures(file);
    assert(memcmp(file, before, length) == 0);
}

static int filled(const unsigned char *p, size_t size, int value) {
    while (size-- > 0) if (*p++ != value) return 0;
    return 1;
}

"""

JAPANESE = r"""
int main(void) {
    const Image us[] = {{"te102000", 0x40, 0xAA}, {"TSe02007", 0x2020, 0xAA}, {"te102001", 0x40, 0xAA}};
    const Image ship[] = {{"ts105023", 0xB40, 0xAA}, {"te102001", 0x40, 0xAA}};
    size_t length;
    unsigned char *file = model(us, 3, 1, &length), *before = malloc(0x10000);
    memcpy(before, file, length);
    skies_language_word_pictures(file);
    assert(memcmp(file, before, at[1] + 0x10) == 0);             /* the table and the body stay */
    assert(filled(file + at[1] + 0x20, 0x2000, 0xBB));            /* the tag is the language's */
    assert(memcmp(file + at[2], before + at[2], 0x40) == 0);      /* and nothing after it moves */
    skies_language_word_pictures(model(us, 3, 1, &length));
    assert(reads == 1);                                           /* it was read once */

    unchanged("ts103115"); /* the disc's file has another's */
    unchanged("ts101008"); /* no such file */
    unchanged("ts10200");
    unchanged("ts904007");
    file = model(ship, 2, 1, &length); /* Japanese: a picture larger than the US one is left out */
    memcpy(before, file, length);
    skies_language_word_pictures(file);
    assert(memcmp(file, before, length) == 0);
    active = 0; unchanged("ts102007"); active = 1;                 /* English */
    own_disc = 1; unchanged("ts102007"); own_disc = 0;             /* the language's own disc */
    puts("ja ok");
    return 0;
}
"""

EUROPEAN = r"""
int main(void) {
    const Image ship[] = {{"ts105023", 0xB40, 0xAA}, {"ts104001", 0x2020, 0xAA}, {"te102001", 0x40, 0xAA}};
    const Image eu[] = {{"xxx_0ts105023", 0x840, 0xA0}, {"xxx_1ts105023", 0x840, 0xA1}, {"xxx_2ts105023", 0x840, 0xA2}};
    size_t length;
    unsigned char *file, *before = malloc(0x10000);
    japanese = 0;
    file = model(ship, 3, 1, &length);
    memcpy(before, file, length);
    skies_language_word_pictures(file);
    assert(filled(file + at[0] + 0x20, 0x820, 0xB2));             /* the European file's Spanish one */
    assert(memcmp(file + at[1], before + at[1], length - at[1]) == 0); /* the same on that disc: stays */
    own_disc = 1;
    file = model(eu, 3, 1, &length);                              /* the European disc's own map */
    memcpy(before, file, length);
    skies_language_word_pictures(file);
    assert(memcmp(file, before, at[0] + 0x10) == 0);
    assert(filled(file + at[0] + 0x20, 0x820, 0xA2));
    assert(memcmp(file + at[1], before + at[1], length - at[1]) == 0);
    puts("ok");
    return 0;
}
"""


@unittest.skipIf(shutil.which("cc") is None, "no C compiler")
class WordPicturesTest(unittest.TestCase):
    def run_harness(self, source_text):
        with tempfile.TemporaryDirectory() as folder:
            source, program = Path(folder) / "harness.c", Path(folder) / "harness"
            source.write_text(source_text, encoding="utf-8")
            built = subprocess.run(["cc", "-std=gnu11", "-UNDEBUG", f"-I{REPO / 'src/features/language'}",
                                    f"-I{REPO / 'src/host'}", str(source),
                                    str(REPO / "src/features/language/word_pictures.c"), "-o", str(program)],
                                   capture_output=True, text=True)
            self.assertEqual(built.returncode, 0, built.stderr)
            run = subprocess.run([str(program)], capture_output=True, text=True)
            return run.returncode, run.stdout.strip(), run.stderr

    def test_japanese_pictures_replace_the_us_ones(self):
        self.assertEqual(self.run_harness(HARNESS + JAPANESE)[:2], (0, "ja ok"))

    def test_a_european_language_takes_its_own_of_the_four(self):
        self.assertEqual(self.run_harness(HARNESS + EUROPEAN)[:2], (0, "ok"))


if __name__ == "__main__":
    unittest.main()
