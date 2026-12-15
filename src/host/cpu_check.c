/*
 * The Windows build's check for a processor it can run on (docs/windows.md, "The .exe").
 *
 * The Windows presets build everything for x86-64-v3, so the sources retail built with
 * multiply-add fusing round as the Gekko did (decisions 0013 and 0050). A processor
 * without AVX2, FMA or BMI2 would stop on the first such instruction, which can come in a
 * C++ global's constructor, before main() and the crash report: the player would see
 * nothing at all. So this runs from the C runtime's own list of C initialisers (.CRT$XI),
 * which it goes through before any C++ constructor (.CRT$XC), says what is wrong and ends
 * the program.
 *
 * CMake compiles this file for plain x86-64 whatever the preset's SKIES_CPU, and links it
 * into the program directly (a static library's object that nothing calls is left out).
 * SKIES_CPU_TEST=old shows the message on any PC.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <intrin.h>

static int cpu_is_supported(void) {
    int regs[4]; /* eax, ebx, ecx, edx */
    char test[8];

    if (GetEnvironmentVariableA("SKIES_CPU_TEST", test, sizeof(test)) == 3 && lstrcmpA(test, "old") == 0) {
        return 0;
    }
    /* AVX2 in the processor, and its registers kept by the system. */
    if (!IsProcessorFeaturePresent(PF_AVX2_INSTRUCTIONS_AVAILABLE)) {
        return 0;
    }
    __cpuid(regs, 1);
    if ((regs[2] & (1 << 12)) == 0) { /* FMA */
        return 0;
    }
    __cpuidex(regs, 7, 0);
    return (regs[1] & (1 << 8)) != 0; /* BMI2 */
}

static int __cdecl check_cpu(void) {
    if (!cpu_is_supported()) {
        MessageBoxW(NULL,
                    L"This PC's processor can't run Skies Eternal.\n\n"
                    L"The game needs a processor with AVX2 and FMA, which most PCs from 2013 on have "
                    L"(Intel Core 4th generation or newer, or any AMD Ryzen).",
                    L"Skies Eternal", MB_OK | MB_ICONERROR);
        ExitProcess(1);
    }
    return 0;
}

#pragma section(".CRT$XIS", long, read)
__declspec(allocate(".CRT$XIS")) int(__cdecl *const skies_check_cpu_at_start)(void) = check_cpu;
/* Keeps the pointer, which no code reads, through the link's /OPT:REF. */
#pragma comment(linker, "/include:skies_check_cpu_at_start")
