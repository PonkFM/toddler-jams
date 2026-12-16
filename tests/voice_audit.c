/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: every voice (tj_voices.h) and instrument alone, through the real engines: a WAV each
 * (build/host/voices/NN.wav), its peak, loudness and length. cc -O2 -Ifirmware/src tests/voice_audit.c */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "tj_tables.h"
#include "tj_sound.h"
static int16_t buf[44100 * 6];
static void wav(const char *path, const int16_t *x, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t b = n * 2u, v;
    fwrite("RIFF", 1, 4, f); v = 36u + b; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); { uint16_t h[2] = {1, 1}; fwrite(h, 2, 2, f); }
    v = 44100; fwrite(&v, 4, 1, f); v = 88200; fwrite(&v, 4, 1, f); { uint16_t h[2] = {2, 16}; fwrite(h, 2, 2, f); }
    fwrite("data", 1, 4, f); fwrite(&b, 4, 1, f); fwrite(x, 2, n, f); fclose(f);
}
static uint32_t render(void)
{
    uint32_t n = 0, last = 0, i, c;
    memset(buf, 0, sizeof buf);
    while (n + 16u <= sizeof buf / 2u) {
        int32_t L[16] = {0}, R[16] = {0}, any = 0;
        for (i = 0; i < NV; i++) if (vo[i].stage) { voice_chunk(&vo[i], L, R); any = 1; }
        for (c = 0; c < 16u; c++) { int32_t s = (L[c] + R[c]) >> 1; buf[n + c] = sat16(s); if (s > 300 || s < -300) last = n + c; }
        n += 16u;
        if (!any) break;
    }
    return last + 1u;
}
static void stats(const char *name, uint32_t n)
{
    uint32_t i;
    int32_t pk = 0;
    double ss = 0;
    for (i = 0; i < n; i++) { int32_t a = buf[i] < 0 ? -buf[i] : buf[i]; if (a > pk) pk = a; ss += (double)buf[i] * buf[i]; }
    printf("%-14s peak %5d  rms %5.0f  %5u ms\n", name, pk, n ? __builtin_sqrt(ss / n) : 0.0, n * 10u / 441u);
}
int main(int argc, char **argv)
{
    uint32_t i, n;
    char p[128];
    int32_t shift = argc > 1 ? atoi(argv[1]) : 0, fsh = argc > 2 ? atoi(argv[2]) : 0, rate = argc > 3 ? atoi(argv[3]) : 256;
    system("mkdir -p build/host/voices");
    for (i = 0; i < N_VOICE; i++) {
        memset(vo, 0, sizeof vo);
        crit_start(i, shift, fsh, (uint32_t)rate, 127, SRC_KEY, 0, 0, 0);
        n = render();
        snprintf(p, sizeof p, "build/host/voices/%02u.wav", i);
        wav(p, buf, n);
        {
            static const char *const NM[] = {"COW", "PIG", "SHEEP", "HORSE", "PUPPY", "KITTY", "BUNNY", "BIRD", "DUCK", "FROG",
                                             "TURTLE", "FISH", "BEAR", "OWL", "FOX", "HEDGEHOG"};
            stats(i < VC_SILLY ? NM[i] : i < VC_EXTRA ? SILLY_NAME[i - VC_SILLY] : i == VX_ROOSTER ? "ROOSTER" : i == VX_GIGGLE ? "GIGGLE" : "SHH", n);
        }
    }
    for (i = 0; i < N_SND; i++) {
        memset(vo, 0, sizeof vo);
        voice_start(&SND[i], i < 7u ? 72u : SND[i].note, 127, SRC_KEY, 0, 0, 0);
        n = render();
        snprintf(p, sizeof p, "build/host/voices/snd%02u.wav", i);
        wav(p, buf, n);
        snprintf(p, sizeof p, "SND %u", i);
        stats(p, n);
    }
    return 0;
}
