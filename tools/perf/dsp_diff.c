/*
 * Differential test of the DSP mixer (src/host/dsp.c) between two revisions: random
 * parameter blocks (every sample format, ADPCM and PCM, the three resamplers, loops,
 * addresses past ARAM's end, envelopes and volume ramps) run through both, and the
 * audio output, the blocks written back and the buffers the lists upload must match
 * byte for byte. tools/perf/dsp_diff.sh builds it against a base revision.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int16_t s16; typedef int32_t s32;
#define MEM1 (64u*1024*1024)
static u8 *g_mem1;
static u8 *g_aram; static u32 g_aram_size = 1u<<20;
void *OSPhysicalToCached(u32 a) { return g_mem1 + a; }
void *ARGetStorageAddress(void) { return g_aram; }
u32 ARGetSize(void) { return g_aram_size; }
void skies_log(int level, const char *m, const char *f, ...) { (void)level; (void)m; (void)f; }
unsigned skies_vi_frames(void) { return 0; }
static uint64_t g_out_hash; static uint64_t g_out_count;
void skies_audio_output(const s16 *frame, int n) { for (int i=0;i<n*2;i++){ g_out_hash = (g_out_hash ^ (u16)frame[i]) * 0x100000001B3ull; } g_out_count++; }
void skies_dsp_run_old(const void *); void skies_dsp_run_new(const void *);
static uint64_t rng = 88172645463325252ull;
static u32 rnd(void){ rng ^= rng<<13; rng ^= rng>>7; rng ^= rng<<17; return (u32)(rng>>16); }
static void put16(u8 *base, u32 off, u16 v){ memcpy(base+off,&v,2); }
int main(int argc, char **argv) {
  int iters = argc > 1 ? atoi(argv[1]) : 2000;
  u8 *a = calloc(1, MEM1), *b = calloc(1, MEM1);
  g_aram = malloc(g_aram_size); for (u32 i=0;i<g_aram_size;i++) g_aram[i]=(u8)rnd();
  u32 base_a = (u32)(uintptr_t)a, base_b = (u32)(uintptr_t)b;
  for (int it = 0; it < iters; it++) {
    /* scenario in a: list at 0x1000, depop record at 0x2000, blocks at 0x10000 + k*0x100, surround at 0x30000, lrs at 0x40000 */
    u8 *m = a; memset(m, 0, 0x100000);
    for (u32 i = 0x40000; i < 0x50000; i++) m[i] = (u8)rnd();
    for (u32 i = 0x2000; i < 0x2000+54; i++) m[i] = (u8)rnd();
    int nblocks = 1 + rnd()%8;
    for (int k = 0; k < nblocks; k++) {
      u32 off = 0x10000 + k*0x100; u16 *w = (u16*)(m+off);
      for (int j=0;j<0xBC/2;j++) w[j]=(u16)rnd();
      u32 next = k+1<nblocks ? 0x10000+(k+1)*0x100 : 0; /* filled per copy later as offsets */
      w[0]=(u16)(next>>16); w[1]=(u16)next; /* offset marker; relocated below */
      w[7]= (rnd()%8)?1:0; /* state */
      w[4]= rnd()%3; /* source_select */
      u16 fmts[] = {0x00,0x0A,0x19,0x01,0x02,0x09,0x11,0x21,0x00};
      u16 fmt = fmts[rnd()%9];
      /* format field index: find offset */
      w[0x6E/2 + 1] = fmt; /* format follows loop_flag */
      w[0x6E/2] = rnd()%2; /* loop_flag */
      u32 aw = (fmt&3)==0 ? g_aram_size*2 : (fmt&3)==1 ? g_aram_size : g_aram_size/2;
      u32 start = rnd()% (aw + 64), end = start + rnd()%4096, cur = start + rnd()%64;
      if (rnd()%4==0) end = rnd()%(aw+256);
      w[0x6E/2+2]=(u16)(start>>16); w[0x6E/2+3]=(u16)start;
      w[0x6E/2+4]=(u16)(end>>16); w[0x6E/2+5]=(u16)end;
      w[0x6E/2+6]=(u16)(cur>>16); w[0x6E/2+7]=(u16)cur;
      u32 ratio = rnd()% 0x30000; w[0xA6/2]=(u16)(ratio>>16); w[0xA6/2+1]=(u16)ratio;
      w[0x44/2+0]=w[0x44/2+1]=w[0x44/2+2]=w[0x44/2+3]=w[0x44/2+4]=0; /* no patches */
      w[0x48/2+5-5]=0;
    }
    /* command list */
    u16 *l = (u16*)(m+0x1000); int n=0;
    l[n++]=0x00; l[n++]=0x0000; l[n++]=0x2000; /* setup (offset, relocated) */
    l[n++]=0x02; l[n++]=0x0001; l[n++]=0x0000; /* pb addr 0x10000 */
    l[n++]=0x03;
    l[n++]=0x04; l[n++]=0x0004; l[n++]=0x8000; l[n++]=0x0004; l[n++]=0x0000; /* mix auxa write 0x48000 read 0x40000 */
    l[n++]=0x01; l[n++]=0x0004; l[n++]=0x4000; l[n++]=rnd(); l[n++]=rnd(); l[n++]=rnd();
    l[n++]=0x0E; l[n++]=0x0003; l[n++]=0x0000; l[n++]=0; l[n++]=0;
    l[n++]=0x0F;
    memcpy(b, a, 0x100000);
    /* relocate u32 address pairs to each base */
    struct { u8 *m; u32 base; } c[2] = {{a, base_a},{b, base_b}};
    for (int x=0;x<2;x++){
      u8 *mm=c[x].m; u32 bs=c[x].base; u16 *ll=(u16*)(mm+0x1000);
      int pos[] = {1, 4, 8, 10, 13, 19};
      for (int p=0;p<6;p++){ u32 off=((u32)ll[pos[p]]<<16)|ll[pos[p]+1]; u32 ad = bs+off; ll[pos[p]]=(u16)(ad>>16); ll[pos[p]+1]=(u16)ad; }
      for (int k=0;k<nblocks;k++){ u16 *w=(u16*)(mm+0x10000+k*0x100); u32 off=((u32)w[0]<<16)|w[1]; u32 ad = off? bs+off:0; w[0]=(u16)(ad>>16); w[1]=(u16)ad; }
    }
    int frames = 1 + rnd()%4;
    uint64_t ha, hb;
    g_out_hash = 0; g_mem1 = a; for (int f=0; f<frames; f++) skies_dsp_run_old(a+0x1000); ha = g_out_hash;
    g_out_hash = 0; g_mem1 = b; for (int f=0; f<frames; f++) skies_dsp_run_new(b+0x1000); hb = g_out_hash;
    /* compare blocks (minus the relocated words) and output regions */
    int bad = ha != hb;
    for (int k=0;k<nblocks && !bad;k++) if (memcmp(a+0x10000+k*0x100+4, b+0x10000+k*0x100+4, 0xBC-4)) bad = 1;
    if (!bad && memcmp(a+0x30000, b+0x30000, 0x30000)) bad = 1;
    if (bad) { printf("MISMATCH at iteration %d\n", it); return 1; }
  }
  printf("%d scenarios identical (%llu frames output)\n", iters, (unsigned long long)g_out_count);
  return 0;
}
