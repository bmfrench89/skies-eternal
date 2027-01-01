/*
 * Tests of --music-volume and --effects-volume (src/features/music/volume.c): what each voice belongs to, and how a volume
 * moves. Made-up tables only. tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target volume_tests
 *     build/units-only/volume_tests
 */

#include "../../src/features/music/volume.c"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition, what)                                                                                         \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, what);                                                           \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* The game's tables. */
#define VOICES 8
static DspVoice dsp_voices[VOICES];
static DspParameterBlockPrefix blocks[VOICES];
static MusyxSynthVoice synth_voices[VOICES];
DspVoice *lbl_80347D8C = dsp_voices;
MusyxSynthVoice *lbl_80347CB0 = synth_voices;
u8 lbl_8032B388[0x218];
SoundTrack sound_tracks[TRACKS];
AudioStreamPool audio_stream_pool;
AudioStreamRequest audio_stream_requests[2];
char audio_stream_left_names[2][0x20];
StreamInfo lbl_8032C730[64];
SequenceInstance lbl_8031ED08[SEQUENCES];

/* Guest addresses, here: what they stand for, plus one. */
static unsigned char memory[0x1000];
void *skies_host_address(unsigned int guest) {
    return guest == 0 ? NULL : guest >= 0x10000 ? (unsigned char *)audio_stream_requests + (guest - 0x10000) : memory + guest - 1;
}
unsigned int skies_guest_address(const void *host) { return (unsigned int)((const unsigned char *)host - memory) + 1; }
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    (void)level, (void)module, (void)format;
}

static void bank(int index, const char *name, unsigned int at, int state) {
    snprintf(sound_tracks[index].name, sizeof(sound_tracks[index].name), "%s", name);
    sound_tracks[index].table = skies_guest_address(memory + at);
    sound_tracks[index].state = state;
}

static void settle(void) {
    for (int i = 0; i < 100; i++) {
        skies_volume_frame();
    }
}

static int of(int voice) { return skies_volume_voice(&blocks[voice]); }

int main(void) {
    const int quarter = FULL / 4;
    lbl_8032B388[0x210] = VOICES;
    for (int i = 0; i < VOICES; i++) {
        dsp_voices[i].parameter_block = &blocks[i];
        synth_voices[i].prefix.volumeGroup = (u8)(FIRST_SEQUENCE_GROUP + i);
    }
    for (int i = 0; i < TRACKS; i++) {
        sound_tracks[i].state = -1;
    }
    bank(1, "/sound/s1000000.info", 0x100, 0);
    bank(2, "/sound/m0231.info", 0x200, 1);
    bank(5, "/sound/m5010000.info", 0x300, 2);
    bank(4, "/sound/m0458.info", 0x280, -1); /* let go: its place is another's now */
    lbl_8031ED08[0].arrangement = (void *)(memory + 0x240);
    lbl_8031ED08[1].arrangement = (void *)(memory + 0x140);
    lbl_8031ED08[2].arrangement = (void *)(memory + 0x340);
    lbl_8031ED08[3].arrangement = (void *)(memory + 0x2C0);

    CHECK(of(0) == FULL && of(1) == FULL && skies_volume_music() == FULL, "as the game has it until told otherwise");
    CHECK(!skies_volume_turned_down(), "nothing is turned down");
    CHECK(!skies_volume_set(101, 100) && !skies_volume_set(100, -1), "a percent is 0 to 100");
    CHECK(skies_volume_set(100, 50), "half the effects");
    skies_volume_frame();
    CHECK(of(1) == FULL - STEP, "a volume moves in small steps");
    settle();
    CHECK(skies_volume_turned_down(), "one is turned down");
    CHECK(of(0) == FULL, "a song's voice is music");
    CHECK(of(1) == quarter, "the resident effects are effects");
    CHECK(of(2) == quarter, "an m5 bank is effects");
    CHECK(of(3) == FULL, "a bank that was let go is not looked at");

    /* The title's song and a voice line, each on a stream of its own. */
    strcpy(audio_stream_left_names[0], "/sound/m02_L.dsp");
    strcpy(audio_stream_left_names[1], "/sound/b7020700_L.dsp");
    for (int i = 0; i < 2; i++) {
        lbl_8032C730[i].state = 2;
        lbl_8032C730[i].voice = (u32)(4 + i);
        lbl_8032C730[i].streamId = (u32)(70 + i);
        audio_stream_pool.streams[i].state = 4;
        audio_stream_pool.streams[i].musyx_handle = (unsigned int)(70 + i);
        audio_stream_pool.streams[i].channel = 0x10000 + (unsigned int)(i * sizeof(AudioStreamRequest) + sizeof(AudioStreamChannel));
    }
    CHECK(of(4) == FULL, "the title's stream is music");
    CHECK(of(5) == quarter, "a voice line is not");
    lbl_8032C730[2].state = 3;
    lbl_8032C730[2].voice = 0;
    CHECK(of(0) == FULL, "a stream that has stopped no longer has its voice");

    skies_volume_set(0, 100);
    settle();
    CHECK(of(0) == 0 && of(4) == 0 && skies_volume_music() == 0 && of(1) == FULL && of(5) == FULL, "no music, all the rest");
    skies_volume_set(100, 100);
    settle();
    CHECK(of(0) == FULL && of(1) == FULL && !skies_volume_turned_down(), "and back");

    printf(failures == 0 ? "volume tests passed\n" : "%d volume tests failed\n", failures);
    return failures != 0;
}
