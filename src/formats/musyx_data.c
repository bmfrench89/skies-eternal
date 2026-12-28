/*
 * MusyX sound banks in host byte order (src/game/include/musyx_data.h; plan section 5.3,
 * "Byte order of disc data").
 *
 * The sound manager loads a bank ("<name>.info", sound_track_load_stream) whole into one heap
 * block, and sound_bank_complete_load hands its parts to sndPushGroup (fn_8027B758). MusyX is the
 * decomp's C compiled for the host, so it reads the bank natively; the disc holds it
 * big-endian. This file converts a loaded bank in place, once, before the push.
 * Sample payloads are a separate buffer (".samp"), uploaded to ARAM for the DSP, and
 * stay big-endian; so do the byte-coded parts below (curves, MIDI setups, sequence
 * streams).
 *
 * The bank, as sound_bank_complete_load and the sound manager read it:
 *
 *   +0  u16 pool / 4      MusyX pool: POOL_DATA, then MEM_DATA chains
 *   +2  u16 project / 4   MusyX project: GROUP_DATA chain and what it references
 *   +4  u16 sdir / 4      MusyX sample directory: SDIR_DATA entries, ADPCM data
 *   +6  u16 song / 4 ...  one per song variant (sound_effect_play, sound_manager_update read
 *                         `*(u16 *)(table + 6 + variant * 2) << 2` and pass
 *                         `table + offset` to sndSeqPlayEx (fn_8027BF0C) as the
 *                         arrangement; offsets below 0x100 mean "no song")
 *
 * The halfwords run up to the first of the three sub-blocks. Every structure walk
 * and field width below follows the MusyX source in the decomp
 * (third_party/musyx-154, "MusyX/" below) or the decomp unit that reads it,
 * cited at each step. Retail MusyX is 1.5.4 here (the stream unit is 2.0.1), so the
 * structures are the ones those sources select for 1.5.4.
 *
 * Every field is converted through take16/take32, which keep a map of what has been
 * converted: each halfword of the file is untouched, a u16, or half of a u32. A
 * field reached twice (an id list or song two groups share, a song two variants
 * share) is converted once, and a field reached with two different widths is logged
 * and left alone. All offsets are checked against the file's length, and every walk
 * advances through the file, so a malformed bank cannot run past its end or loop.
 *
 * Fields MusyX writes at run time (SDIR_DATA ref_cnt and addr) are converted too:
 * they hold big-endian values on the disc, and MusyX reads them before its writes.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../game/include/musyx_data.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "musyx_data.c converts big-endian banks for a little-endian host"
#endif

#define MODULE "skies::musyx"
#define MAX_REPORTS 8

/* What each halfword of the file holds after conversion. */
enum { RAW = 0, U16, U32_FIRST, U32_SECOND };

typedef struct Bank {
    uint8_t *data;
    uint32_t length;
    uint8_t *width; /* one per halfword */
    unsigned problems;
} Bank;

static void problem(Bank *bank, const char *what, uint32_t offset) {
    if (bank->problems++ < MAX_REPORTS) {
        skies_log(SKIES_LOG_WARNING, MODULE, "bank %p: %s at +0x%X; left as it is", (void *)bank->data, what,
                  offset);
    }
}

/* base + offset, saturated so that an overflowing offset fails fits(). */
static uint32_t at(uint32_t base, uint32_t offset) {
    uint64_t sum = (uint64_t)base + offset;
    return sum > 0xFFFFFFFEu ? 0xFFFFFFFFu : (uint32_t)sum;
}

static int fits(const Bank *bank, uint32_t offset, uint32_t size) {
    return (offset & 1) == 0 && offset <= bank->length && size <= bank->length - offset;
}

static uint16_t swap16(uint16_t value) { return (uint16_t)(value >> 8 | value << 8); }

static uint32_t swap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

static uint32_t load16(const Bank *bank, uint32_t offset) {
    uint16_t value;
    memcpy(&value, bank->data + offset, sizeof(value));
    return value;
}

static uint32_t load32(const Bank *bank, uint32_t offset) {
    uint32_t value;
    memcpy(&value, bank->data + offset, sizeof(value));
    return value;
}

/* Converts the u16 at `offset` unless it already is, and returns its value. */
static int take16(Bank *bank, uint32_t offset, uint32_t *value) {
    uint8_t *width;
    uint16_t raw;

    if (!fits(bank, offset, 2)) {
        problem(bank, "u16 outside the file", offset);
        return 0;
    }
    width = &bank->width[offset / 2];
    if (width[0] == RAW) {
        raw = (uint16_t)load16(bank, offset);
        raw = swap16(raw);
        memcpy(bank->data + offset, &raw, sizeof(raw));
        width[0] = U16;
    } else if (width[0] != U16) {
        problem(bank, "u16 inside a converted u32", offset);
        return 0;
    }
    if (value != NULL) {
        *value = load16(bank, offset);
    }
    return 1;
}

/* Converts the u32 at `offset` unless it already is, and returns its value. */
static int take32(Bank *bank, uint32_t offset, uint32_t *value) {
    uint8_t *width;
    uint32_t raw;

    if (!fits(bank, offset, 4)) {
        problem(bank, "u32 outside the file", offset);
        return 0;
    }
    width = &bank->width[offset / 2];
    if (width[0] == RAW && width[1] == RAW) {
        raw = swap32(load32(bank, offset));
        memcpy(bank->data + offset, &raw, sizeof(raw));
        width[0] = U32_FIRST;
        width[1] = U32_SECOND;
    } else if (width[0] != U32_FIRST || width[1] != U32_SECOND) {
        problem(bank, "u32 overlapping another converted field", offset);
        return 0;
    }
    if (value != NULL) {
        *value = load32(bank, offset);
    }
    return 1;
}

/*
 * Whether the field at `offset` is all 0xFF bytes: the end marker of a list or chain.
 * It reads the same in either byte order, so it is not converted and not claimed in
 * the map. Lists can share one: in retail banks the last MIDISETUP of a song group
 * ends where the group chain's 0xFFFFFFFF does, and MusyX reads those bytes as a
 * u16 songId (seqPlaySong) and as a u32 nextOff (sndPushGroup).
 */
static int end_marker(const Bank *bank, uint32_t offset, uint32_t size) {
    uint32_t i;
    if (!fits(bank, offset, size)) {
        return 0;
    }
    for (i = 0; i < size; i++) {
        if (bank->data[offset + i] != 0xFF) {
            return 0;
        }
    }
    return 1;
}

/* Reads a field's value without converting it, whether or not it has been. */
static int peek16(const Bank *bank, uint32_t offset, uint32_t *value) {
    if (!fits(bank, offset, 2)) {
        return 0;
    }
    switch (bank->width[offset / 2]) {
    case RAW: *value = swap16((uint16_t)load16(bank, offset)); return 1;
    case U16: *value = load16(bank, offset); return 1;
    default: return 0;
    }
}

static int peek32(const Bank *bank, uint32_t offset, uint32_t *value) {
    const uint8_t *width;
    if (!fits(bank, offset, 4)) {
        return 0;
    }
    width = &bank->width[offset / 2];
    if (width[0] == RAW && width[1] == RAW) {
        *value = swap32(load32(bank, offset));
        return 1;
    }
    if (width[0] == U32_FIRST && width[1] == U32_SECOND) {
        *value = load32(bank, offset);
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Project (MusyX/src/s_data.c sndPushGroup, sndPopGroup, seqPlaySong) */

/*
 * An id list: u16 ids up to 0xFFFF; an id with bit 15 set starts a range whose
 * last id is the next u16 (MusyX/src/s_data.c ScanIDList, ScanIDListReverse; also
 * synthKillVoicesByMacroReferences).
 */
static void convert_id_list(Bank *bank, uint32_t list) {
    uint32_t id;

    for (;;) {
        if (end_marker(bank, list, 2) || !take16(bank, list, &id)) {
            return;
        }
        if (id & 0x8000) {
            if (!take16(bank, at(list, 2), NULL)) {
                return;
            }
            list = at(list, 4);
        } else {
            list = at(list, 2);
        }
    }
}

/*
 * PAGE (MusyX/include/musyx/seq.h, 6 bytes): u16 macro, then the bytes prio,
 * maxVoices, index, reserved. The table ends at index 0xFF (MusyX/src/seq.c
 * BuildTransTab); DoPrgChange reads macro.
 */
static void convert_pages(Bank *bank, uint32_t page) {
    for (;; page = at(page, 6)) {
        if (!fits(bank, page, 6)) {
            problem(bank, "program page outside the file", page);
            return;
        }
        if (bank->data[page + 4] == 0xFF) {
            return;
        }
        if (!take16(bank, page, NULL)) {
            return;
        }
    }
}

/*
 * MIDISETUP (MusyX/include/musyx/seq.h, 0x54 bytes): u16 songId, u16 reserved,
 * then 16 five-byte channel setups. The list ends at songId 0xFFFF
 * (MusyX/src/s_data.c seqPlaySong). sound_bank_complete_load reads the first songId.
 */
static void convert_midi_setups(Bank *bank, uint32_t setup) {
    uint32_t song;

    for (;; setup = at(setup, 0x54)) {
        if (end_marker(bank, setup, 2) || !take16(bank, setup, &song)) {
            return;
        }
        if (!take16(bank, at(setup, 2), NULL)) {
            return;
        }
    }
}

/*
 * FX_DATA (MusyX/include/musyx/synthdata.h): u16 num, u16 reserved, then num
 * FX_TABs of 0xA bytes: u16 id, u16 macro, then bytes (s_data.c InsertFXTab,
 * dataInsertFX fn_80272F90, dataGetFX fn_80273AC8, synth.c).
 */
static void convert_fx(Bank *bank, uint32_t fx) {
    uint32_t count;
    uint32_t i;

    if (!take16(bank, fx, &count) || !take16(bank, at(fx, 2), NULL)) {
        return;
    }
    for (i = 0; i < count; i++) {
        uint32_t entry = at(fx, 4 + i * 0xA);
        if (!take16(bank, entry, NULL) || !take16(bank, at(entry, 2), NULL)) {
            return;
        }
    }
}

/*
 * GROUP_DATA (MusyX/include/musyx/synthdata.h, 0x28 bytes): u32 nextOff, u16 id,
 * u16 type, u32 macroOff, sampleOff, curveOff, keymapOff, layerOff, then three u32
 * (song: normpageOff, drumpageOff, midiSetupOff; FX: tableOff in the first). Every
 * offset is from the project's start, nextOff included, and the chain ends at
 * nextOff 0xFFFFFFFF (s_data.c sndPushGroup). sound_bank_complete_load reads id at +4 and
 * midiSetupOff at +0x24 of the first group.
 */
static void convert_project(Bank *bank, uint32_t project) {
    uint32_t group = project;
    uint32_t next;
    uint32_t type;
    uint32_t field[8];
    uint32_t i;

    for (;;) {
        if (end_marker(bank, group, 4) || !take32(bank, group, &next)) {
            return;
        }
        if (!take16(bank, at(group, 4), NULL) || !take16(bank, at(group, 6), &type)) {
            return;
        }
        for (i = 0; i < 8; i++) {
            if (!take32(bank, at(group, 8 + i * 4), &field[i])) {
                return;
            }
        }
        for (i = 0; i < 5; i++) {
            convert_id_list(bank, at(project, field[i]));
        }
        if (type == 0) {
            convert_pages(bank, at(project, field[5]));
            convert_pages(bank, at(project, field[6]));
            convert_midi_setups(bank, at(project, field[7]));
        } else if (type == 1) {
            convert_fx(bank, at(project, field[5]));
        }
        if (at(project, next) <= group) {
            problem(bank, "group chain going backwards", group);
            return;
        }
        group = at(project, next);
    }
}

/* --------------------------------------------------------------------------- */
/* Pool (MusyX/src/s_data.c GetPoolAddr, InsertData) */

enum { MACROS, TABLES, KEYMAPS, LAYERS };

/* A macro: MSTEPs, each two u32 (MusyX/include/musyx/synth.h), read as words by
 * macHandle (MusyX/src/synthmacros.c) through dataGetMacro (fn_802737A0). */
static void convert_macro(Bank *bank, uint32_t data, uint32_t size) {
    uint32_t i;
    for (i = 0; i + 4 <= size; i += 4) {
        if (!take32(bank, at(data, i), NULL)) {
            return;
        }
    }
}

/*
 * A table of the curve pool (dataGetCurve), which holds three kinds MusyX tells apart
 * only by the macro command that uses it (MusyX/src/synthmacros.c):
 * - a curve, u8[128] read as bytes (TranslateVolume): nothing to convert;
 * - an ADSR_INFO (MusyX/include/musyx/adsr.h), stored LITTLE-endian on the disc.
 *   mcmdSetADSR and mcmdSetPitchADSR read its s32 fields byte by byte as
 *   little-endian (correct on any host: left alone), and its u16 fields natively,
 *   then swap them (`x >> 8 | x << 8`). The swap undoes the console's big-endian
 *   load; on the host it would scramble a correct load, so those u16 are stored
 *   byte-reversed here and the unchanged code reads the disc value. Linear ADSR:
 *   u16 atime, dtime, slevel, rtime (8 bytes); DLS ADSR: s32 atime, dtime, u16
 *   slevel, rtime, s32 ascale, dscale (0x14 bytes).
 * The kind follows from the size: below 0x14 bytes linear, below 0x80 DLS (a curve
 * is indexed up to 0x7F), else a curve.
 */
static void convert_table(Bank *bank, uint32_t data, uint32_t size) {
    uint32_t i;

    if (size < 0x14) {
        for (i = 0; i + 2 <= size && i < 8; i += 2) {
            if (!take16(bank, at(data, i), NULL)) {
                return;
            }
        }
    } else if (size < 0x80) {
        if (take16(bank, at(data, 8), NULL)) {
            take16(bank, at(data, 0xA), NULL);
        }
    }
}

/* A keymap: up to 128 KEYMAPs (MusyX/include/musyx/synthdata.h, 8 bytes): u16 id,
 * s8 transpose, u8 panning, s16 prioOffset, two reserved bytes (synth.c
 * StartKeymap, indexed by key). */
static void convert_keymap(Bank *bank, uint32_t data, uint32_t size) {
    uint32_t i;
    for (i = 0; i < 128 && (i + 1) * 8 <= size; i++) {
        uint32_t entry = at(data, i * 8);
        if (!take16(bank, entry, NULL) || !take16(bank, at(entry, 4), NULL)) {
            return;
        }
    }
}

/* A layer: u32 num, then num LAYERs (MusyX/include/musyx/synthdata.h, 0xC bytes):
 * u16 id, u8 keyLow, keyHigh, s8 transpose, u8 volume, s16 prioOffset, u8 panning,
 * three reserved bytes (s_data.c InsertData, dataInsertLayer fn_80272244, synth.c
 * StartLayer). */
static void convert_layer(Bank *bank, uint32_t data, uint32_t size) {
    uint32_t count;
    uint32_t i;

    if (!take32(bank, data, &count)) {
        return;
    }
    if (count > (size - 4) / 0xC) {
        problem(bank, "layer count beyond its entry", data);
        count = (size - 4) / 0xC;
    }
    for (i = 0; i < count; i++) {
        uint32_t entry = at(data, 4 + i * 0xC);
        if (!take16(bank, entry, NULL) || !take16(bank, at(entry, 6), NULL)) {
            return;
        }
    }
}

/*
 * A MEM_DATA chain (MusyX/include/musyx/synthdata.h): u32 nextOff (from this entry),
 * u16 id, u16 reserved, then the data, up to the next entry. It ends at nextOff
 * 0xFFFFFFFF (s_data.c GetPoolAddr). The whole chain is converted, whatever the
 * groups' id lists select, since a lookup walks every header before its match.
 */
static void convert_chain(Bank *bank, uint32_t entry, int kind) {
    uint32_t next;
    uint32_t data;
    uint32_t size;

    for (;;) {
        if (end_marker(bank, entry, 4) || !take32(bank, entry, &next)) {
            return;
        }
        if (!take16(bank, at(entry, 4), NULL) || !take16(bank, at(entry, 6), NULL)) {
            return;
        }
        if (next < 8 || !fits(bank, entry, next)) {
            problem(bank, "pool entry with a bad size", entry);
            return;
        }
        data = entry + 8;
        size = next - 8;
        switch (kind) {
        case MACROS: convert_macro(bank, data, size); break;
        case TABLES: convert_table(bank, data, size); break;
        case KEYMAPS: convert_keymap(bank, data, size); break;
        case LAYERS:
            if (size >= 4) {
                convert_layer(bank, data, size);
            }
            break;
        }
        entry += next;
    }
}

/*
 * POOL_DATA (MusyX/include/musyx/synthdata.h): u32 macroOff, curveOff, keymapOff,
 * layerOff, each from the pool's start (s_data.c GetMacroAddr and siblings). An
 * offset inside POOL_DATA itself means the pool has no such chain: retail banks
 * without keymaps have keymapOff 0. MusyX would walk one only for an id in a group's
 * list, and those lists are then empty; walking it would read POOL_DATA as MEM_DATA.
 */
#define POOL_SIZE 0x10

static void convert_pool(Bank *bank, uint32_t pool) {
    static const int kinds[4] = {MACROS, TABLES, KEYMAPS, LAYERS};
    uint32_t offset[4];
    uint32_t i;

    for (i = 0; i < 4; i++) {
        if (!take32(bank, at(pool, i * 4), &offset[i])) {
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        if (offset[i] >= POOL_SIZE) {
            convert_chain(bank, at(pool, offset[i]), kinds[i]);
        }
    }
}

/* --------------------------------------------------------------------------- */
/* Sample directory */

/*
 * A sample's ADPCM data, at the directory's start + SDIR_DATA.extraData
 * (dataGetSample fn_8027383C), read by hw_dspctrl.c (MusyX/src) by compression type,
 * the top byte of the header's length:
 * - 0, 4, 5: SNDADPCMinfo (MusyX/include/musyx/stream.h, 0x28 bytes): u16 numCoef,
 *   u8 initialPS, loopPS, s16 loopY0, loopY1, s16 coefTab[8][2];
 * - 1: DSPADPCMplusInfo (MusyX/include/musyx/hardware.h): the same 0x28 bytes, then
 *   one DSPADPCMblock per 14-sample frame (s16 Y0, Y1, u8 PS, reserved), indexed by
 *   the start offset rounded up to a frame;
 * - 2, 3: PCM, no extra data read.
 * The frame count is the sample's length in frames, clipped to the file.
 */
static void convert_adpcm(Bank *bank, uint32_t info, uint32_t type, uint32_t samples) {
    uint32_t blocks;
    uint32_t i;

    switch (type) {
    case 0:
    case 4:
    case 5: blocks = 0; break;
    case 1: blocks = (samples + 13) / 14; break;
    case 2:
    case 3: return;
    default: problem(bank, "sample of unknown compression type", info); return;
    }
    if (!take16(bank, info, NULL) || !take16(bank, at(info, 4), NULL) || !take16(bank, at(info, 6), NULL)) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if (!take16(bank, at(info, 8 + i * 2), NULL)) {
            return;
        }
    }
    for (i = 0; i < blocks && fits(bank, at(info, 0x28 + i * 6), 6); i++) {
        if (!take16(bank, at(info, 0x28 + i * 6), NULL) || !take16(bank, at(info, 0x2A + i * 6), NULL)) {
            return;
        }
    }
}

/*
 * SDIR_DATA (MusyX/include/musyx/synthdata.h, 0x20 bytes on the disc): u16 id, u16
 * ref_cnt, u32 offset, u32 addr (written by MusyX), SAMPLE_HEADER (u32 info, length,
 * loopOffset, loopLength), u32 extraData. The directory ends at id 0xFFFF
 * (dataInsertSDir fn_802729D0, dataAddSampleReference fn_80272E20, dataGetSample
 * fn_8027383C, and the upload size in fn_802842AC).
 */
static void convert_sdir(Bank *bank, uint32_t sdir) {
    uint32_t entry;
    uint32_t id;
    uint32_t length;
    uint32_t extra;
    uint32_t i;

    for (entry = sdir;; entry = at(entry, 0x20)) {
        if (end_marker(bank, entry, 2) || !take16(bank, entry, &id)) {
            return;
        }
        if (!take16(bank, at(entry, 2), NULL)) {
            return;
        }
        length = 0;
        extra = 0;
        for (i = 4; i < 0x20; i += 4) {
            uint32_t *value = i == 0x10 ? &length : i == 0x1C ? &extra : NULL;
            if (!take32(bank, at(entry, i), value)) {
                return;
            }
        }
        if (extra != 0) {
            convert_adpcm(bank, at(sdir, extra), length >> 24, length & 0xFFFFFF);
        }
    }
}

/* --------------------------------------------------------------------------- */
/* Songs (MusyX/src/seq.c, as compiled for 1.5.4) */

/*
 * A track: TENTRYs (MusyX/include/musyx/seq.h, 0xC bytes): u32 time, u8 prgChange,
 * velocity, two reserved bytes, u16 pattern, s8 transpose, s8 velocityAdd. Pattern
 * 0xFFFF ends the track; 0xFFFE loops back to the entry whose index is the u16 that
 * overlays transpose and velocityAdd, and nothing after it is read
 * (GenerateNextTrackEvent). Returns through `patterns` the pattern count it uses.
 */
static void convert_track(Bank *bank, uint32_t entry, uint32_t *patterns) {
    uint32_t pattern;

    for (;; entry = at(entry, 0xC)) {
        if (end_marker(bank, at(entry, 8), 2) || !take16(bank, at(entry, 8), &pattern)) {
            return;
        }
        if (!take32(bank, entry, NULL)) {
            return;
        }
        if (pattern == 0xFFFE) {
            take16(bank, at(entry, 0xA), NULL);
            return;
        }
        if (pattern + 1 > *patterns) {
            *patterns = pattern + 1;
        }
    }
}

/*
 * A pattern: SEQ_PATTERN (MusyX/include/musyx/seq.h): u32 headerLen, pitchBend,
 * modulation (stream offsets from the song; the streams are bytes, GetStreamValue),
 * then NOTE_DATA from +0xC: u16 time, u8 key, u8 velocity, u16 length. Key and
 * velocity 0xFF end it; a key with bit 7 set (a controller) or key and velocity both
 * 0 (a time step) is 4 bytes long, a note 6 (GenerateNextTrackEvent, HandleEvent).
 */
static void convert_pattern(Bank *bank, uint32_t pattern) {
    uint32_t note;
    uint8_t key;
    uint8_t velocity;
    uint32_t i;

    for (i = 0; i < 3; i++) {
        if (!take32(bank, at(pattern, i * 4), NULL)) {
            return;
        }
    }
    for (note = at(pattern, 0xC);;) {
        if (!fits(bank, note, 4)) {
            problem(bank, "pattern running past the file", note);
            return;
        }
        key = bank->data[note + 2];
        velocity = bank->data[note + 3];
        if (!take16(bank, note, NULL) || (key == 0xFF && velocity == 0xFF)) {
            return;
        }
        if ((key & 0x80) != 0 || (key | velocity) == 0) {
            note = at(note, 4);
            continue;
        }
        if (!take16(bank, at(note, 4), NULL)) {
            return;
        }
        note = at(note, 6);
    }
}

/*
 * ARR (MusyX/include/musyx/seq.h; Arrangement in the decomp's
 * include/musyx_sequence_types.h): u32 tTab, pTab, tmTab, mTrack, info,
 * loopPoint[16], tsTab, offsets from the song's start (seqStartPlay). Only a song
 * with sections (info bit 31) uses the whole 0x58 bytes: without them the sequencer
 * runs section 0 alone (seqHandle, HandleTrackEvents(0)), reading loopPoint[0] and
 * never tsTab. Retail songs without sections are packed that way: the header stops
 * after loopPoint[0] and tTab follows at +0x18, over loopPoint[1..15] and tsTab.
 */
#define ARR_SIZE 0x58
#define ARR_SIZE_ONE_SECTION 0x18
#define ARR_SECTIONS 0x80000000u

static int song_plausible(const Bank *bank, uint32_t song, uint32_t *header_size) {
    uint32_t track_table, pattern_table, track_midi, master, info, sections;
    uint32_t span;

    if ((song & 3) != 0 || !fits(bank, song, ARR_SIZE_ONE_SECTION)) {
        return 0;
    }
    if (!peek32(bank, song + 0x00, &track_table) || !peek32(bank, song + 0x04, &pattern_table) ||
        !peek32(bank, song + 0x08, &track_midi) || !peek32(bank, song + 0x0C, &master) ||
        !peek32(bank, song + 0x10, &info)) {
        return 0;
    }
    *header_size = (info & ARR_SECTIONS) != 0 ? ARR_SIZE : ARR_SIZE_ONE_SECTION;
    span = bank->length - song;
    if (span < *header_size || span < 64 * 4) {
        return 0;
    }
    if ((info & ARR_SECTIONS) != 0 && (!peek32(bank, song + 0x54, &sections) || sections > span - 64)) {
        return 0;
    }
    return track_table >= *header_size && track_table <= span - 64 * 4 && pattern_table >= *header_size &&
           pattern_table < span && track_midi >= *header_size && track_midi <= span - 64 && master < span;
}

/*
 * A song (an arrangement, sndSeqPlayEx's arrfile): the ARR header; tTab, 64 u32
 * track offsets (0 for none); the tracks; pTab, u32 pattern offsets indexed by
 * TENTRY.pattern; the patterns; mTrack, MTRACK_DATA pairs of u32 time and bpm up to
 * time 0xFFFFFFFF (HandleMasterTrack). tmTab and tsTab are u8[64].
 */
static void convert_song(Bank *bank, uint32_t song) {
    uint32_t header[ARR_SIZE / 4];
    uint32_t header_size;
    uint32_t limit;
    uint32_t patterns = 0;
    uint32_t offset;
    uint32_t entry;
    uint32_t i;

    if (!song_plausible(bank, song, &header_size)) {
        problem(bank, "song offset not pointing at a song", song);
        return;
    }
    for (i = 0; i < header_size / 4; i++) {
        if (!take32(bank, song + i * 4, &header[i])) {
            return;
        }
    }
    /* pTab's extent: the sequencer reads the entries its tracks name, but retail
     * songs also carry patterns no track plays, listed in pTab and packed after it.
     * To leave none of them big-endian, pTab runs until the first structure of the
     * song that starts after it (a pattern, track, table or the master track),
     * taking at least the entries the tracks use. */
    limit = bank->length - song;
    if (header[0] > header[1] && header[0] < limit) {
        limit = header[0];
    }
    if (header[2] > header[1] && header[2] < limit) {
        limit = header[2];
    }
    if (header[3] > header[1] && header[3] < limit) {
        limit = header[3];
    }
    for (i = 0; i < 64; i++) {
        if (take32(bank, at(song, header[0] + i * 4), &offset) && offset != 0) {
            convert_track(bank, at(song, offset), &patterns);
            if (offset > header[1] && offset < limit) {
                limit = offset;
            }
        }
    }
    for (i = 0; i < patterns || header[1] + (i + 1) * 4 <= limit; i++) {
        if (i >= patterns &&
            (!peek32(bank, at(song, header[1] + i * 4), &offset) || offset <= header[1] + i * 4 ||
             offset >= bank->length - song || (offset & 1) != 0)) {
            break;
        }
        if (!take32(bank, at(song, header[1] + i * 4), &offset)) {
            break;
        }
        if (offset > header[1] && offset < limit) {
            limit = offset;
        }
        convert_pattern(bank, at(song, offset));
    }
    if (header[3] != 0) {
        for (entry = at(song, header[3]);; entry = at(entry, 8)) {
            if (end_marker(bank, entry, 4) || !take32(bank, entry, NULL) || !take32(bank, at(entry, 4), NULL)) {
                break;
            }
        }
    }
}

/* --------------------------------------------------------------------------- */
/* The container */

/* The three sub-block halfwords, then the song halfwords up to the first sub-block.
 * Nothing is converted unless all three sub-blocks start inside the file. */
static int convert_header(Bank *bank, uint32_t block[3], uint32_t *extent) {
    uint32_t offset;
    uint32_t i;

    *extent = 0xFFFFFFFF;
    for (i = 0; i < 3; i++) {
        if (!peek16(bank, i * 2, &block[i])) {
            return 0;
        }
        block[i] *= 4;
        if (block[i] < 6 || block[i] >= bank->length) {
            skies_log(SKIES_LOG_ERROR, MODULE, "bank %p: sub-block %u at +0x%X is outside its 0x%X bytes; not converted",
                      (void *)bank->data, i, block[i], bank->length);
            return 0;
        }
        if (block[i] < *extent) {
            *extent = block[i];
        }
    }
    for (offset = 0; offset + 2 <= *extent; offset += 2) {
        take16(bank, offset, NULL);
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Files already converted */

/*
 * The bank loader converts each file once, right after its read completes, so a
 * second call for the same data would only come from a new caller. Rather than rely
 * on that, each conversion is recorded: the block, its length and its first bytes
 * as converted. A call for a recorded block whose first bytes still match is
 * skipped. A new file read into the same block has those bytes big-endian, which
 * differ from the converted ones unless every halfword and word there is a byte
 * palindrome (the three sub-block offsets would all have to be), so it is converted.
 * No hook on the heap's free is needed, and a stale record costs nothing.
 */
#define RECORDS 16
#define PREFIX 0x40

typedef struct Converted {
    const void *file;
    uint32_t length;
    uint8_t prefix[PREFIX];
} Converted;

static Converted converted[RECORDS];
static unsigned next_record;

static uint32_t prefix_length(uint32_t length) { return length < PREFIX ? length : PREFIX; }

static int already_converted(const void *file, uint32_t length) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file && converted[i].length == length &&
            memcmp(converted[i].prefix, file, prefix_length(length)) == 0) {
            return 1;
        }
    }
    return 0;
}

static void remember(const void *file, uint32_t length) {
    unsigned i;
    Converted *record = NULL;

    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file) {
            record = &converted[i];
        }
    }
    if (record == NULL) {
        record = &converted[next_record];
        next_record = (next_record + 1) % RECORDS;
    }
    record->file = file;
    record->length = length;
    memcpy(record->prefix, file, prefix_length(length));
}

void skies_musyx_bank_to_host(void *file, unsigned int length) {
    Bank bank;
    uint32_t block[3];
    uint32_t extent;
    uint32_t offset;
    uint32_t song;

    if (file == NULL || length < 6) {
        skies_log(SKIES_LOG_ERROR, MODULE, "bank %p of 0x%X bytes is too short; not converted", file, length);
        return;
    }
    if (already_converted(file, length)) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "bank %p is already in host order", file);
        return;
    }
    bank.data = file;
    bank.length = length;
    bank.problems = 0;
    bank.width = calloc(length / 2 + 1, 1);
    if (bank.width == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "no memory to convert a bank of 0x%X bytes", length);
        skies_exit(1);
    }
    if (convert_header(&bank, block, &extent)) {
        convert_project(&bank, block[1]);
        convert_pool(&bank, block[0]);
        convert_sdir(&bank, block[2]);
        uint32_t songs = 0;

        for (offset = 6; offset + 2 <= extent; offset += 2) {
            song = load16(&bank, offset) * 4;
            if (song >= 0x100 && song >= extent) {
                convert_song(&bank, song);
                songs++;
            }
        }
        remember(file, length);
        skies_log(SKIES_LOG_DEBUG, MODULE, "bank %p of 0x%X bytes in host order, %u songs", file, length, songs);
        if (bank.problems != 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "bank %p: %u fields left as they were", file, bank.problems);
        }
    }
    free(bank.width);
}

/* Save states (src/features/savestate): the blocks already converted. */
void skies_state_musyx_data(SkiesState *state) {
    SKIES_STATE_VALUE(state, converted);
    SKIES_STATE_VALUE(state, next_record);
}
