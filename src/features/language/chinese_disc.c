/*
 * The Chinese fan translation of the Japanese disc: telling it from the Japanese one by its font,
 * the glyphs that font holds, and the words the translation left in Japanese (chinese_disc.h,
 * docs/language.md "Chinese").
 *
 * No text of the disc is here: a Japanese word is known by its place, length and CRC-32, a glyph
 * by its CRC-32. The Chinese words are the port's own.
 */

#include "chinese_disc.h"

#include <string.h>

/* The characters of the words below, read off the disc's font by eye, 2026-12-31. */
const SkiesChineseLetter skies_chinese_letters[] = {
    {0xFF38, 0x8277, 0}, /* Ｘ, in the part of the font that stays Japanese */
    {0x4E0A, 0x88A5, 0xFDA5730D}, /* 上 */
    {0x4E3B, 0x88BD, 0x98BC70D5}, /* 主 */
    {0x4E4B, 0x88C4, 0xB28080E6}, /* 之 */
    {0x4FDD, 0x8980, 0x83EAFFA3}, /* 保 */
    {0x4FEE, 0x8983, 0xF14F5382}, /* 修 */
    {0x51C6, 0x89D4, 0x79236D58}, /* 准 */
    {0x526F, 0x8A45, 0xB5C1CA86}, /* 副 */
    {0x5320, 0x8A61, 0xBB4A46E7}, /* 匠 */
    {0x5458, 0x8AD6, 0xD86D0543}, /* 员 */
    {0x547D, 0x8AE2, 0xFA83BBAA}, /* 命 */
    {0x56FA, 0x8BA1, 0x186987E2}, /* 固 */
    {0x5730, 0x8BA9, 0xF71E9064}, /* 地 */
    {0x5899, 0x8BD1, 0x74F2F3A1}, /* 墙 */
    {0x58EB, 0x8BD9, 0xEA88A947}, /* 士 */
    {0x590D, 0x8BE0, 0xEC42C158}, /* 复 */
    {0x5927, 0x8BE8, 0xF8E9607B}, /* 大 */
    {0x5B9A, 0x8C89, 0x86B55000}, /* 定 */
    {0x5B9E, 0x8C8C, 0x7FDA0CC7}, /* 实 */
    {0x5DE5, 0x8CED, 0x8991A519}, /* 工 */
    {0x5F00, 0x8D6E, 0xD1111083}, /* 开 */
    {0x5F39, 0x8D7E, 0xEC41B5B6}, /* 弹 */
    {0x5F85, 0x8D91, 0x899F6260}, /* 待 */
    {0x5FC3, 0x8DA0, 0x875838E3}, /* 心 */
    {0x6218, 0x8E4F, 0xDE868499}, /* 战 */
    {0x624B, 0x8E5A, 0xF04ADD3C}, /* 手 */
    {0x6676, 0x8F72, 0x9722F0BA}, /* 晶 */
    {0x6696, 0x8F77, 0xB25E8CCE}, /* 暖 */
    {0x6708, 0x8F81, 0x52AFC4E5}, /* 月 */
    {0x6728, 0x8F8A, 0xB777D56A}, /* 木 */
    {0x673A, 0x8F91, 0x17BCE7AA}, /* 机 */
    {0x6750, 0x8F97, 0xBB54F1BE}, /* 材 */
    {0x677F, 0x8FA2, 0xA813816A}, /* 板 */
    {0x679C, 0x8FA9, 0x68639530}, /* 果 */
    {0x67AA, 0x8FAC, 0xC6A7BA70}, /* 枪 */
    {0x6807, 0x8FBC, 0x881E06EC}, /* 标 */
    {0x6C34, 0x9060, 0xC6817AB3}, /* 水 */
    {0x6D77, 0x90A1, 0xFDB73FA0}, /* 海 */
    {0x70AE, 0x9144, 0x170CB4CB}, /* 炮 */
    {0x70B8, 0x9145, 0xCB436B6C}, /* 炸 */
    {0x714C, 0x915E, 0xFD4F3ADD}, /* 煌 */
    {0x7403, 0x91AC, 0xB7F4D525}, /* 球 */
    {0x7532, 0x91C5, 0x8EAFA632}, /* 甲 */
    {0x7A7A, 0x92AA, 0x90827BD7}, /* 空 */
    {0x822A, 0x93E5, 0x663B874F}, /* 航 */
    {0x8239, 0x93EC, 0x2F7190C9}, /* 船 */
    {0x88C5, 0x94BE, 0x32CCDD79}, /* 装 */
    {0x8D3C, 0x957C, 0x57F5247F}, /* 贼 */
    {0x8F6E, 0x95BC, 0xA110F89E}, /* 轮 */
    {0x8F7B, 0x95C0, 0x72813CFC}, /* 轻 */
    {0x9556, 0x969D, 0x3B9E32F6}, /* 镖 */
    {0x9694, 0x96CF, 0xC3C040B0}, /* 隔 */
    {0x97F3, 0x96F9, 0x3C29FFEE}, /* 音 */
    {0x9ED1, 0x97AD, 0x5B998369}, /* 黑 */
};
const int skies_chinese_letter_count = (int)(sizeof(skies_chinese_letters) / sizeof(skies_chinese_letters[0]));

/* The menu words still in Japanese on the disc, which its font draws as unrelated characters
 * (2026-12-31): two enemies, a weapon, ship parts and cargo, the crew's posts and three labels. */
const SkiesChineseWord skies_chinese_words[] = {
    {0x802AFBA0, 6, 0x47067723, {0x4FDD, 0x9556}}, /* 保镖 */
    {0x802AFF48, 6, 0x47067723, {0x4FDD, 0x9556}}, /* 保镖 */
    {0x802C54C8, 10, 0xE992BF94, {0x6218, 0x58EB, 0x624B, 0x67AA}}, /* 战士手枪 */
    {0x802D6F4C, 8, 0xA53C7A21, {0x9ED1, 0x7A7A, 0x8D3C, 0x8239}}, /* 黑空贼船 */
    {0x802D6FC4, 10, 0x76890A8B, {0x714C, 0x9ED1, 0x7A7A, 0x8D3C, 0x8239}}, /* 煌黑空贼船 */
    {0x802D7A8C, 8, 0xDDF82A73, {0x56FA, 0x5B9A, 0x4E3B, 0x70AE}}, /* 固定主炮 */
    {0x802D7AB0, 6, 0x41C15518, {0x6807, 0x51C6, 0x4E3B, 0x70AE}}, /* 标准主炮 */
    {0x802D7BD0, 6, 0xC329C65A, {0xFF38, 0x4E3B, 0x70AE}}, /* Ｘ主炮 */
    {0x802D7EE8, 6, 0x0946FC6C, {0x6708, 0x714C, 0x70AE}}, /* 月煌炮 */
    {0x802D834C, 6, 0x4A39510F, {0x88C5, 0x7532, 0x677F}}, /* 装甲板 */
    {0x802D852C, 6, 0xCF905ED0, {0x5730, 0x6696}}, /* 地暖 */
    {0x802D85A4, 6, 0x80577D13, {0x9694, 0x97F3, 0x5899}}, /* 隔音墙 */
    {0x802D866C, 4, 0x9D4DE986, {0x70B8, 0x5F39}}, /* 炸弹 */
    {0x802D8690, 6, 0x3BC51A70, {0x5927, 0x70B8, 0x5F39}}, /* 大炸弹 */
    {0x802D87D4, 6, 0xD0A66CE0, {0x4FEE, 0x590D, 0x6750}}, /* 修复材 */
    {0x802D8A5C, 6, 0x0A5555B0, {0x6C34, 0x6676, 0x7403}}, /* 水晶球 */
    {0x8034BDE8, 6, 0x9F648C8F, {0x8F7B, 0x526F, 0x70AE}}, /* 轻副炮 */
    {0x802E93A8, 6, 0xB165A23C, {0x822A, 0x6D77, 0x58EB}}, /* 航海士 */
    {0x802E93B1, 6, 0x00A5AA0C, {0x8F6E, 0x673A, 0x5458}}, /* 轮机员 */
    {0x802E93BA, 4, 0xC0628D72, {0x70AE, 0x624B}}, /* 炮手 */
    {0x802E93D5, 4, 0x7DBB6432, {0x6728, 0x5320}}, /* 木匠 */
    {0x802E93E7, 4, 0xDF10D6FA, {0x5DE5, 0x5320}}, /* 工匠 */
    {0x802E93F0, 4, 0xCEAA4D85, {0x6C34, 0x624B}}, /* 水手 */
    {0x802E93F9, 6, 0x753F2932, {0x5F00, 0x5FC3, 0x679C}}, /* 开心果 */
    {0x802E8A80, 4, 0x041EB893, {0x5F85, 0x547D}}, /* 待命 */
    {0x802E8A85, 4, 0x20FAEBB1, {0x4E0A, 0x8239}}, /* 上船 */
    {0x80346230, 6, 0x37E71D12, {0x6708, 0x4E4B, 0x5B9E}}, /* 月之实 */
};
const int skies_chinese_word_count = (int)(sizeof(skies_chinese_words) / sizeof(skies_chinese_words[0]));

uint32_t skies_chinese_crc(const uint8_t *data, size_t length) {
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    int bit;
    for (i = 0; i < length; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
        }
    }
    return ~crc;
}

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* The rule text.c's japanese_kanji_glyph follows: 192 codes a lead byte, the first from 0x8890. */
int skies_chinese_slot(unsigned int code) {
    const unsigned int lead = code >> 8, trail = code & 0xFF;
    if (code < 0x8890 || code > 0x9872 || trail < 0x40) {
        return -1;
    }
    return (int)(lead == 0x88 ? trail - 0x90 : 112 + (lead - 0x89) * 192 + (trail - 0x40));
}

/* The header has the table list's offset at 8 and its count at 12; a table is its glyphs' offset
 * and count; a glyph is a halfword that says its bitmap is run-length coded, another, and the
 * bitmap's offset (src/formats/font_data.c). A run is a value and a count. */
int skies_chinese_glyph(const uint8_t *font, size_t length, int slot, uint8_t glyph[SKIES_CHINESE_GLYPH_BYTES]) {
    uint32_t list, tables, table, glyphs, count, at, filled;
    if (font == NULL || slot < 0 || length < 16 || memcmp(font, "AFNT", 4) != 0) {
        return 0;
    }
    list = be32(font + 8);
    tables = be32(font + 12);
    if (list > length || tables > (length - list) / 8) {
        return 0;
    }
    for (table = 2; table < tables; table++) {
        glyphs = be32(font + list + table * 8);
        count = be32(font + list + table * 8 + 4);
        if ((uint32_t)slot >= count) {
            slot -= (int)count;
            continue;
        }
        if (glyphs > length || (uint32_t)slot >= (length - glyphs) / 8) {
            return 0;
        }
        at = be32(font + glyphs + (uint32_t)slot * 8 + 4);
        if (at > length) {
            return 0;
        }
        if ((font[glyphs + (uint32_t)slot * 8] | font[glyphs + (uint32_t)slot * 8 + 1]) == 0) {
            if (length - at < SKIES_CHINESE_GLYPH_BYTES) {
                return 0;
            }
            memcpy(glyph, font + at, SKIES_CHINESE_GLYPH_BYTES);
            return 1;
        }
        for (filled = 0; filled < SKIES_CHINESE_GLYPH_BYTES; at += 2) {
            uint32_t run;
            if (length - at < 2 || font[at + 1] == 0) {
                return 0;
            }
            run = font[at + 1];
            if (run > SKIES_CHINESE_GLYPH_BYTES - filled) {
                run = SKIES_CHINESE_GLYPH_BYTES - filled;
            }
            memset(glyph + filled, font[at], run);
            filled += run;
        }
        return 1;
    }
    return 0;
}

/* Whether the font draws `letter` where the translation has it. One outside the kanji always is. */
static int has_letter(const uint8_t *font, size_t length, const SkiesChineseLetter *letter) {
    uint8_t glyph[SKIES_CHINESE_GLYPH_BYTES];
    const int slot = skies_chinese_slot(letter->code);
    return slot < 0 || (skies_chinese_glyph(font, length, slot, glyph) &&
                        skies_chinese_crc(glyph, sizeof(glyph)) == letter->glyph_crc);
}

int skies_chinese_font(const uint8_t *font, size_t length, const SkiesChineseLetter *letters, int letter_count) {
    int i, asked = 0, found = 0;
    for (i = 0; i < letter_count; i++) {
        if (skies_chinese_slot(letters[i].code) >= 0) {
            asked++;
            found += has_letter(font, length, &letters[i]);
        }
    }
    return asked > 0 && found * 4 >= asked * 3;
}

/* Where the DOL keeps `size` bytes of `address`: its 18 sections' offsets are at 0, their
 * addresses at 0x48 and their sizes at 0x90. NULL when no section holds them. */
static uint8_t *dol_at(uint8_t *dol, size_t length, uint32_t address, uint32_t size) {
    int i;
    for (i = 0; length >= 0x100 && i < 18; i++) {
        const uint32_t offset = be32(dol + i * 4), start = be32(dol + 0x48 + i * 4), bytes = be32(dol + 0x90 + i * 4);
        if (address >= start && address - start < bytes && size <= bytes - (address - start)) {
            const uint64_t at = (uint64_t)offset + (address - start);
            return at + size <= length ? dol + at : NULL;
        }
    }
    return NULL;
}

int skies_chinese_words_apply(uint8_t *dol, size_t dol_length, const uint8_t *font, size_t font_length,
                              const SkiesChineseWord *words, int word_count, const SkiesChineseLetter *letters,
                              int letter_count) {
    int i, written = 0;
    for (i = 0; i < word_count; i++) {
        const SkiesChineseWord *word = &words[i];
        uint8_t text[SKIES_CHINESE_WORD_LETTERS * 2];
        uint32_t size = 0, room, k;
        uint8_t *place;
        int whole = 1, n, j;
        for (n = 0; n < SKIES_CHINESE_WORD_LETTERS && word->chinese[n] != 0; n++) {
            for (j = 0; j < letter_count && letters[j].unicode != word->chinese[n]; j++) {
            }
            if (j == letter_count || !has_letter(font, font_length, &letters[j])) {
                whole = 0;
                break;
            }
            text[size++] = (uint8_t)(letters[j].code >> 8);
            text[size++] = (uint8_t)letters[j].code;
        }
        /* The place: the word, its NUL, and more NULs where the new word is longer. */
        room = (size > word->length ? size : word->length) + 1;
        place = whole && size > 0 ? dol_at(dol, dol_length, word->address, room) : NULL;
        if (place == NULL || skies_chinese_crc(place, word->length) != word->crc) {
            continue;
        }
        for (k = word->length; k < room && place[k] == 0; k++) {
        }
        if (k < room) {
            continue;
        }
        memset(place, 0, room);
        memcpy(place, text, size);
        written++;
    }
    return written;
}
