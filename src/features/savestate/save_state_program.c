/*
 * Save states: the program in memory (save_state_program.h).
 *
 * A state holds pointers to the game's functions and statics, and the program lies elsewhere in
 * the next process (address space layout randomisation). On Linux and Windows its addresses are
 * far above any number the game holds, so whatever looks like one is one, and is corrected
 * (save_state.c). On macOS the program lies just above 4 GB, so any two words of game data whose
 * second is 1 may look like an address in it (40 to 160 in a state; a wrong world map sky after a
 * load of s35's frame 14000 came of one). So there the program is started again in place without
 * the randomisation (skies_save_state_place), lies where it lay, and a state from a program at
 * another address is refused. Android puts it near 0x7000000000, whose upper word is a small
 * number too, and cannot start it again: a state there is for the run that saved it.
 */

#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "save_state_program.h"

#include "../../host/platform.h"
#include "save_state.h"

#include <stdlib.h>
#include <string.h>

#define MODULE "skies::state"

#if defined(__APPLE__)

#include <crt_externs.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <mach-o/loader.h>
#include <spawn.h>

extern const struct mach_header_64 _mh_execute_header;
extern char game_bss_begin[] __asm("section$start$__DATA$__skies_bss");
extern char game_bss_end[] __asm("section$end$__DATA$__skies_bss");
extern char game_data_begin[] __asm("section$start$__DATA$__skies_data");
extern char game_data_end[] __asm("section$end$__DATA$__skies_data");

static void find(SkiesProgram *program) {
    const struct load_command *command = (const struct load_command *)(&_mh_execute_header + 1);
    uint64_t first = UINT64_MAX, last = 0;
    for (uint32_t i = 0; i < _mh_execute_header.ncmds; i++) {
        if (command->cmd == LC_SEGMENT_64) {
            const struct segment_command_64 *segment = (const struct segment_command_64 *)command;
            if (segment->initprot != 0) { /* not __PAGEZERO */
                first = segment->vmaddr < first ? segment->vmaddr : first;
                last = segment->vmaddr + segment->vmsize > last ? segment->vmaddr + segment->vmsize : last;
            }
        } else if (command->cmd == LC_UUID) {
            memcpy(program->id, ((const struct uuid_command *)command)->uuid, sizeof(program->id));
        }
        command = (const struct load_command *)((const char *)command + command->cmdsize);
    }
    program->base = (uint64_t)(uintptr_t)&_mh_execute_header;
    program->size = last - first;
    program->fixed = 1;
}

int skies_state_writable(const void *data) {
    unsigned long size = 0;
    const uint8_t *begin = getsegmentdata(&_mh_execute_header, "__DATA", &size);
    return begin != NULL && (uintptr_t)data - (uintptr_t)begin < size;
}

#elif defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* The linker puts a section's parts together in the order of what follows the "$". */
#pragma section(".skbss$a", read, write)
#pragma section(".skbss$z", read, write)
#pragma section(".skdat$a", read, write)
#pragma section(".skdat$z", read, write)
__declspec(allocate(".skbss$a")) char game_bss_begin[16] = {0};
__declspec(allocate(".skbss$z")) char game_bss_end[16] = {0};
__declspec(allocate(".skdat$a")) char game_data_begin[16] = {0};
__declspec(allocate(".skdat$z")) char game_data_end[16] = {0};

static const IMAGE_NT_HEADERS *headers(const uint8_t *base) {
    return (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
}

/* The id: the debug record's (its symbol file's), and without one the header's time and sums. */
static void find(SkiesProgram *program) {
    const uint8_t *base = (const uint8_t *)GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS *nt = headers(base);
    const IMAGE_DATA_DIRECTORY *debug = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    const uint32_t made[4] = {nt->FileHeader.TimeDateStamp, nt->OptionalHeader.CheckSum,
                              nt->OptionalHeader.SizeOfCode, nt->OptionalHeader.AddressOfEntryPoint};
    program->base = (uint64_t)(uintptr_t)base;
    program->size = nt->OptionalHeader.SizeOfImage;
    memcpy(program->id, made, sizeof(program->id));
    for (DWORD i = 0; i < debug->Size / sizeof(IMAGE_DEBUG_DIRECTORY); i++) {
        const IMAGE_DEBUG_DIRECTORY *entry = (const IMAGE_DEBUG_DIRECTORY *)(base + debug->VirtualAddress) + i;
        if (entry->Type == IMAGE_DEBUG_TYPE_CODEVIEW && entry->AddressOfRawData != 0 && entry->SizeOfData >= 20 &&
            memcmp(base + entry->AddressOfRawData, "RSDS", 4) == 0) {
            memcpy(program->id, base + entry->AddressOfRawData + 4, sizeof(program->id));
        }
    }
}

int skies_state_writable(const void *data) {
    const uint8_t *base = (const uint8_t *)GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS *nt = headers(base);
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    const uintptr_t at = (uintptr_t)data - (uintptr_t)base;
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (at - section[i].VirtualAddress < section[i].Misc.VirtualSize) {
            return (section[i].Characteristics & IMAGE_SCN_MEM_WRITE) != 0;
        }
    }
    return 0;
}

#else /* Linux and Android */

#include <elf.h>
#include <link.h>

extern char __start_skies_bss[] __attribute__((visibility("hidden")));
extern char __stop_skies_bss[] __attribute__((visibility("hidden")));
extern char __start_skies_data[] __attribute__((visibility("hidden")));
extern char __stop_skies_data[] __attribute__((visibility("hidden")));
#define game_bss_begin __start_skies_bss
#define game_bss_end __stop_skies_bss
#define game_data_begin __start_skies_data
#define game_data_end __stop_skies_data

#define PARTS 8
static struct {
    uintptr_t begin, end;
} written[PARTS], sealed[PARTS]; /* the parts the program may write, and of them those made read-only at the start */
static int written_count, sealed_count;

static void read_note(SkiesProgram *program, const uint8_t *at, size_t size) {
    while (size >= sizeof(ElfW(Nhdr))) {
        const ElfW(Nhdr) *note = (const ElfW(Nhdr) *)at;
        const size_t name = (note->n_namesz + 3u) & ~(size_t)3, whole = sizeof(*note) + name + ((note->n_descsz + 3u) & ~(size_t)3);
        if (whole > size) {
            return;
        }
        if (note->n_type == NT_GNU_BUILD_ID && note->n_namesz == 4 && memcmp(at + sizeof(*note), "GNU", 4) == 0) {
            memcpy(program->id, at + sizeof(*note) + name,
                   note->n_descsz < sizeof(program->id) ? note->n_descsz : sizeof(program->id));
        }
        at += whole;
        size -= whole;
    }
}

static int look(struct dl_phdr_info *info, size_t info_size, void *user) {
    SkiesProgram *program = user;
    uintptr_t first = UINTPTR_MAX, last = 0;
    (void)info_size;
    for (int i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *part = &info->dlpi_phdr[i];
        if (part->p_type == PT_LOAD) {
            const uintptr_t begin = info->dlpi_addr + part->p_vaddr;
            first = begin < first ? begin : first;
            last = begin + part->p_memsz > last ? begin + part->p_memsz : last;
        }
    }
    if ((uintptr_t)&written < first || (uintptr_t)&written >= last) {
        return 0; /* another library */
    }
    program->base = first;
    program->size = last - first;
    for (int i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *part = &info->dlpi_phdr[i];
        const uintptr_t begin = info->dlpi_addr + part->p_vaddr;
        if (part->p_type == PT_LOAD && (part->p_flags & PF_W) != 0 && written_count < PARTS) {
            written[written_count].begin = begin;
            written[written_count++].end = begin + part->p_memsz;
        } else if (part->p_type == PT_GNU_RELRO && sealed_count < PARTS) {
            sealed[sealed_count].begin = begin;
            sealed[sealed_count++].end = begin + part->p_memsz;
        } else if (part->p_type == PT_NOTE) {
            read_note(program, (const uint8_t *)begin, part->p_memsz);
        }
    }
    return 1;
}

static void find(SkiesProgram *program) {
    dl_iterate_phdr(look, program);
#ifdef __ANDROID__
    program->fixed = 1;
#endif
}

int skies_state_writable(const void *data) {
    const uintptr_t at = (uintptr_t)data;
    int writable = 0;
    skies_state_program(); /* finds the parts */
    for (int i = 0; i < written_count; i++) {
        writable |= at >= written[i].begin && at < written[i].end;
    }
    for (int i = 0; i < sealed_count; i++) {
        writable &= !(at >= sealed[i].begin && at < sealed[i].end);
    }
    return writable;
}

#endif

const SkiesProgram *skies_state_program(void) {
    static SkiesProgram program;
    if (program.size == 0) {
        find(&program);
    }
    return &program;
}

void skies_state_statics(int which, void **begin, size_t *size) {
    *begin = which ? game_data_begin : game_bss_begin;
    *size = which ? (size_t)(game_data_end - game_data_begin) : (size_t)(game_bss_end - game_bss_begin);
}

/*
 * skies_save_state_place (port; save states).
 * Game: none.
 * In: the command line: nothing is done with --no-save-states, unless SKIES_STATE
 *   asks for states.
 * Out: none. Returns when there is nothing to do, or in the second start.
 * Side effects: on macOS, replaces this process by the same program with the same arguments and
 *   address space layout randomisation off, so that the program lies at the address it was linked
 *   for in every run. The process keeps its id. A failure is logged, and a state is then only for
 *   a program that happens to lie where it lay.
 * Confirmed: the development notes, "The program".
 */
void skies_save_state_place(char *argv[]) {
#if defined(__APPLE__) && !__has_feature(address_sanitizer)
    static const char Placed[] = "SKIES_STATE_PLACED";
    const int again = getenv(Placed) != NULL;
    const char *jobs = getenv("SKIES_STATE");
    const int asked = jobs != NULL && *jobs != '\0';
    char path[4096];
    uint32_t size = sizeof(path);
    posix_spawnattr_t attributes;
    int error;

    unsetenv(Placed); /* a restart (skies_restart) places itself again */
    for (int i = 1; !asked && argv[i] != NULL; i++) {
        if (strcmp(argv[i], "--no-save-states") == 0) {
            return;
        }
    }
    if (again || _dyld_get_image_vmaddr_slide(0) == 0) {
        if (_dyld_get_image_vmaddr_slide(0) != 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "the program is not at a fixed address");
        }
        return;
    }
    if (_NSGetExecutablePath(path, &size) != 0 || posix_spawnattr_init(&attributes) != 0) {
        return;
    }
    setenv(Placed, "1", 1);
    /* 0x0100 is _POSIX_SPAWN_DISABLE_ASLR, which the SDK's header leaves out. */
    error = posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETEXEC | 0x0100);
    if (error == 0) {
        error = posix_spawn(NULL, path, NULL, &attributes, argv, *_NSGetEnviron());
    }
    unsetenv(Placed);
    posix_spawnattr_destroy(&attributes);
    skies_log(SKIES_LOG_WARNING, MODULE, "the program could not be started at a fixed address: %s", strerror(error));
#else
    (void)argv;
#endif
}
