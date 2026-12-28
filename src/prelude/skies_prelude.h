/*
 * Force-included into every decomp unit the port compiles.
 *
 * It supplies what CodeWarrior provided implicitly: its PowerPC intrinsics as host
 * code, and an empty __declspec for section placement. It also declares the hooks
 * the build-time transforms (tools/port/transforms.py, decision 0004) rewrite
 * hardware accesses into. Nothing here may depend on the decomp's own typedefs,
 * because units declare those themselves, often differently.
 */
#ifndef SKIES_PRELUDE_H
#define SKIES_PRELUDE_H

/* CodeWarrior section placement (`__declspec(section ".sdata2")`). The host linker
 * places data itself. clang-cl treats __declspec as a keyword; the macro wins. */
#define __declspec(x)

/* --- CodeWarrior PowerPC intrinsics -------------------------------------------- */

static inline int __cntlzw(unsigned int value) {
    return value == 0 ? 32 : __builtin_clz(value);
}

static inline unsigned int skies_rotl32(unsigned int value, int shift) {
    shift &= 31;
    return shift == 0 ? value : (value << shift) | (value >> (32 - shift));
}

/* PowerPC MASK(mb, me): bits mb..me set, bit 0 being the most significant. A
 * wrapping mask (mb > me) sets both ends. */
static inline unsigned int skies_ppc_mask(int mb, int me) {
    unsigned int begin = 0xFFFFFFFFu >> (mb & 31);
    unsigned int end = 0xFFFFFFFFu << (31 - (me & 31));
    return (mb & 31) <= (me & 31) ? (begin & end) : (begin | end);
}

static inline unsigned int __rlwinm(unsigned int value, int shift, int mb, int me) {
    return skies_rotl32(value, shift) & skies_ppc_mask(mb, me);
}

static inline unsigned int __rlwimi(unsigned int target, unsigned int value, int shift, int mb, int me) {
    unsigned int mask = skies_ppc_mask(mb, me);
    return (skies_rotl32(value, shift) & mask) | (target & ~mask);
}

static inline unsigned int __rlwnm(unsigned int value, int shift, int mb, int me) {
    return skies_rotl32(value, shift) & skies_ppc_mask(mb, me);
}

static inline double __fabs(double value) {
    return __builtin_fabs(value);
}

static inline double __fnabs(double value) {
    return -__builtin_fabs(value);
}

static inline int __abs(int value) {
    return value < 0 ? -value : value;
}

/* frsqrte is a hardware estimate. Callers refine it with Newton steps, so the exact
 * value seeds the same iteration; an exact model of the Gekko table can replace this
 * if a caller turns out to depend on the estimate's low bits. */
static inline double __frsqrte(double value) {
    return 1.0 / __builtin_sqrt(value);
}

static inline float __fres(float value) {
    return 1.0f / value;
}

static inline double __fsel(double test, double if_nonnegative, double if_negative) {
    return test >= 0.0 ? if_nonnegative : if_negative;
}

static inline unsigned short __lhbrx(const void *base, int offset) {
    return __builtin_bswap16(*(const unsigned short *)((const unsigned char *)base + offset));
}

static inline unsigned int __lwbrx(const void *base, int offset) {
    return __builtin_bswap32(*(const unsigned int *)((const unsigned char *)base + offset));
}

static inline void __sthbrx(unsigned short value, void *base, int offset) {
    *(unsigned short *)((unsigned char *)base + offset) = __builtin_bswap16(value);
}

static inline void __stwbrx(unsigned int value, void *base, int offset) {
    *(unsigned int *)((unsigned char *)base + offset) = __builtin_bswap32(value);
}

static inline void *__memcpy(void *dst, const void *src, __SIZE_TYPE__ size) {
    return __builtin_memcpy(dst, src, size);
}

/* Cache and ordering instructions have no host meaning. */
static inline void __sync(void) {}
static inline void __isync(void) {}
static inline void __eieio(void) {}
static inline void __dcbf(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbst(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbi(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbt(const void *base, int offset) { (void)base; (void)offset; }

/* --- hooks for the build-time transforms --------------------------------------- */

/* `wgpipe`: stores to the GX write-gather pipe at 0xCC008000 (src/sdk/gx_draw.c). While a
 * primitive is open its vertex bytes collect in a buffer, big-endian as the FIFO has them:
 * skies_fifo_next is where the next byte goes and skies_fifo_end where the buffer ends
 * (both NULL when no primitive is open). A store that fits is written here, inline; the
 * rest (no primitive open, or the buffer full) go to gx_draw.c. */
extern unsigned char *skies_fifo_next;
extern unsigned char *skies_fifo_end;
void skies_fifo_u8_slow(unsigned char value);
void skies_fifo_u16_slow(unsigned short value);
void skies_fifo_u32_slow(unsigned int value);

static inline void skies_fifo_u8(unsigned char value) {
    unsigned char *next = skies_fifo_next;
    if ((__UINTPTR_TYPE__)skies_fifo_end - (__UINTPTR_TYPE__)next >= 1) {
        *next = value;
        skies_fifo_next = next + 1;
    } else {
        skies_fifo_u8_slow(value);
    }
}

static inline void skies_fifo_u16(unsigned short value) {
    unsigned char *next = skies_fifo_next;
    if ((__UINTPTR_TYPE__)skies_fifo_end - (__UINTPTR_TYPE__)next >= 2) {
        unsigned short big = __builtin_bswap16(value);
        __builtin_memcpy(next, &big, 2);
        skies_fifo_next = next + 2;
    } else {
        skies_fifo_u16_slow(value);
    }
}

static inline void skies_fifo_u32(unsigned int value) {
    unsigned char *next = skies_fifo_next;
    if ((__UINTPTR_TYPE__)skies_fifo_end - (__UINTPTR_TYPE__)next >= 4) {
        unsigned int big = __builtin_bswap32(value);
        __builtin_memcpy(next, &big, 4);
        skies_fifo_next = next + 4;
    } else {
        skies_fifo_u32_slow(value);
    }
}

static inline void skies_fifo_f32(float value) {
    unsigned int bits;
    __builtin_memcpy(&bits, &value, 4);
    skies_fifo_u32(bits);
}

/* `layout`: a view of a retail-layout object keeps a guest address in each 4-byte
 * address slot (decisions 0008, 0014); reads go through skies_host_address and
 * stores through skies_guest_address (src/game/include/guest.h, src/formats/retail_data.c).
 * A heap block in MEM1 (guest 0x90000000 plus its offset) converts here, inline, once
 * retail_data.c has set skies_mem1_host; anything else goes to retail_data.c. */
extern unsigned char *skies_mem1_host;
unsigned int skies_guest_address_slow(const void *host);
void *skies_host_address_slow(unsigned int guest);

static inline void *skies_host_address(unsigned int guest) {
    unsigned int offset = guest - 0x90000000u; /* SKIES_GUEST_MEM1 */
    if (offset < 64u * 1024 * 1024 && skies_mem1_host != 0) { /* SKIES_MEM1_SIZE */
        return skies_mem1_host + offset;
    }
    return skies_host_address_slow(guest);
}

static inline unsigned int skies_guest_address(const void *host) {
    __UINTPTR_TYPE__ offset = (__UINTPTR_TYPE__)host - (__UINTPTR_TYPE__)skies_mem1_host;
    if (skies_mem1_host != 0 && offset < 64u * 1024 * 1024) {
        return 0x90000000u + (unsigned int)offset;
    }
    return skies_guest_address_slow(host);
}

/* `busclock`: __OSBusClock at 0x800000F8. Aurora emulates low memory at
 * OSBaseAddress and stores the bus clock there in host byte order. */
extern __UINTPTR_TYPE__ OSBaseAddress;
#define SKIES_BUS_CLOCK (*(volatile unsigned int *)(OSBaseAddress + 0xF8))

/* --- C library calls with 32-bit sizes ------------------------------------------ */

/* Units declare these with the SDK's `u32` length (or call them unprototyped), but the
 * host functions take a 64-bit size_t. A 32-bit argument's upper register half is
 * unspecified on x86-64 and arm64, so calls go through wrappers that take the GameCube
 * width (src/host/libc.c). Copies and fills the compiler emits itself still call
 * the host functions with a proper size_t.
 *
 * memcpy and memset, the game's most frequent (485 calls, many of a few bytes), are
 * wrapped here, inline: the size narrowed to 32 bits as the out-of-line wrappers do, then
 * the compiler's own copy or fill, which it expands in place for a small constant size
 * (not in the MusyX units). -fno-builtin stays: the units' own declarations of library functions need it. */
#define memcpy skies_memcpy
#define memset skies_memset
#ifndef SKIES_MUSYX_UNIT /* MusyX's own sources include the host <string.h>, whose size_t
                          * declarations must stay out of line (src/host/libc.c) */
static inline void *skies_memcpy(void *dst, const void *src, unsigned int size) {
    return __builtin_memcpy(dst, src, size);
}
static inline void *skies_memset(void *dst, int value, unsigned int size) {
    return __builtin_memset(dst, value, size);
}
#endif
#define memmove skies_memmove
#define memcmp skies_memcmp
#define strncpy skies_strncpy
#define strncmp skies_strncmp
#define strncat skies_strncat

/* --- Polling calls the game makes by SDK name ------------------------------------ */

/* The game busy-waits on DVDGetDriveStatus while a load completes (audio_system_start through
 * disc_error_message_for_status). Aurora defines it under the same name, so the call would skip the
 * port's interrupt delivery and the completion would never run; the bridge's version
 * delivers pending interrupts first (src/sdk/dvd.c). */
#define DVDGetDriveStatus skies_dvd_get_drive_status

/* --- Time ----------------------------------------------------------------------- */

/* The game reads the time base through OSGetTime and OSGetTick (the battle RNG seed,
 * battle_mode_state_machine; MusyX's DMA timestamps; the play-time alarm). Aurora defines both under
 * the same names on its own clock; the port's versions (src/host/os.c) return the
 * virtual clock instead under --fast, so a scripted run is reproducible. */
#define OSGetTime skies_os_get_time
#define OSGetTick skies_os_get_tick

/* --- Music sequence calls ---------------------------------------------------------- */

/* The game starts, stops, fades, pauses and polls its music only through these MusyX
 * calls (docs/audio.md, "How the game plays music"). Outside MusyX's own units
 * (SKIES_MUSYX_UNIT, from tools/port/xform.py), they go through the Dreamcast music
 * (src/features/music/dc_music.c, decision 0018), which passes every sequence it does not
 * play itself on to MusyX. */
#ifndef SKIES_MUSYX_UNIT
#define fn_8027BF0C skies_music_seq_play           /* sndSeqPlayEx */
#define fn_8026DB6C skies_music_seq_get_valid      /* sndSeqGetValid */
#define fn_8026DB9C skies_music_seq_pause          /* sndSeqPause */
#define fn_8026DBD4 skies_music_seq_stop           /* sndSeqStop */
#define fn_8026DC54 skies_music_seq_continue       /* sndSeqContinue */
#define fn_8026DCE4 skies_music_seq_volume         /* sndSeqVolume */
#define fn_8026DD4C skies_music_seq_set_midi_ctrl14 /* sndSeqSetMidiCtrl14 */
#endif

/* --- Save states ----------------------------------------------------------------------- */

/* The game's own statics go to sections of their own, so that a save state can find them all
 * (src/features/savestate/save_state.c). Either pragma makes a tentative definition a strong one,
 * so the units that share MusyX's (-fcommon) go without: save_state.c names each of their commons,
 * their zeroed statics are working space filled again at every call, and their others are tables. */
#if defined(__APPLE__) && !defined(MUSY_VERSION_MAJOR)
#pragma clang section bss = "__DATA,__skies_bss" data = "__DATA,__skies_data"
#elif defined(__linux__) && !defined(MUSY_VERSION_MAJOR)
#pragma clang section bss = "skies_bss" data = "skies_data"
#elif defined(_WIN32) && !defined(MUSY_VERSION_MAJOR)
/* clang's own pragma gives a Windows object nameless sections. The linker puts what is after the
 * "$" in order, between the marks of save_state_program.c. */
#pragma bss_seg(".skbss$m")
#pragma data_seg(".skdat$m")
#endif

#endif /* SKIES_PRELUDE_H */
