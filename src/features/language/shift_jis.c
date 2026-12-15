/*
 * Shift-JIS to Unicode, for the port's own text (the dialogue log with Japanese, decision
 * 0048). The game itself never converts: it draws each code from its font.
 */

#include "language.h"

#include "shift_jis_table.h"

/*
 * skies_shift_jis_unicode (port).
 * Game: none.
 * In: code, a two-byte Shift-JIS code as text_read_character_code reads it (lead byte high).
 * Out: the Unicode character it reads as in Microsoft's code page 932, or 0 for a lead byte
 *   outside 0x81-0x98 or a code that is not a character.
 * Side effects: none.
 * Confirmed: tools/language/test_shift_jis.py (the table against Python's cp932 codec).
 */
unsigned int skies_shift_jis_unicode(unsigned int code) {
    const unsigned int lead = code >> 8;
    const unsigned int trail = code & 0xFF;
    if (lead < SKIES_SHIFT_JIS_LEAD_FIRST || lead > SKIES_SHIFT_JIS_LEAD_LAST || trail < SKIES_SHIFT_JIS_TRAIL_FIRST) {
        return 0;
    }
    return skies_shift_jis_table[lead - SKIES_SHIFT_JIS_LEAD_FIRST][trail - SKIES_SHIFT_JIS_TRAIL_FIRST];
}

/*
 * skies_shift_jis_characters (port).
 * Game: none.
 * In: visit, called for each character; context, passed on.
 * Out: none.
 * Side effects: calls visit once for each two-byte code that is a character, in code order
 *   (a character can come twice: code page 932 gives a few two codes).
 * Confirmed: read from code.
 */
void skies_shift_jis_characters(void (*visit)(unsigned int unicode, void *context), void *context) {
    for (unsigned int lead = 0; lead <= SKIES_SHIFT_JIS_LEAD_LAST - SKIES_SHIFT_JIS_LEAD_FIRST; ++lead) {
        for (unsigned int trail = 0; trail < SKIES_SHIFT_JIS_TRAIL_COUNT; ++trail) {
            if (skies_shift_jis_table[lead][trail] != 0) {
                visit(skies_shift_jis_table[lead][trail], context);
            }
        }
    }
}
