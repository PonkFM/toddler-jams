/* SPDX-License-Identifier: GPL-3.0-only */
/* How long the audio interrupt takes at its busiest: the band, a toddler on every key at once (five voices talking,
 * the rest of the voices ringing), surprises on top. x86 cycles per sample (DRIFTLAND ran 170..590 here and plays
 * fine on the FM-1; LUCID TAPE ~250). */
#define main host_main
#include "../firmware/src/toddlerjams.c"
#undef main
#include <time.h>
#include <x86intrin.h>
int main(void)
{
    static int32_t blk[2u * HALF_FRAMES];
    uint32_t b, k, worst = 0, n = 0;
    uint64_t tot = 0, best_run = ~0ull;
    static uint32_t tb[1600];
    int run;
    for (run = 0; run < 3; run++) {
        memset(vo, 0, sizeof vo);
        tot = 0; worst = 0; n = 0;
        post(EV_BAND, 1, 2);
        for (b = 0; b < 1600u; b++) {
            if (b % 12u == 0u) for (k = 0; k < 3u; k++) post(EV_FRIEND, (b / 12u + k * 5u) % 16u, b & 2u);
            if (b % 7u == 0u) post(EV_RAINBOW, (b * 3u) % 27u, 0);
            if (b % 30u == 0u) post(EV_SILLY, (b / 30u) % 27u, 1);
            if (b % 200u == 0u) post(EV_SURPRISE, (b / 200u) % 9u, 0);
            memset(blk, 0, sizeof blk);
            {
                uint64_t t0 = __rdtsc();
                app_audio(blk, HALF_FRAMES);
                uint64_t d = __rdtsc() - t0;
                if (b > 100u) { tot += d; tb[n] = (uint32_t)d; n++; if (d > worst) worst = (uint32_t)d; }
            }
        }
        if (tot < best_run) best_run = tot;
        {
            uint32_t on = 0;
            for (k = 0; k < NV; k++) on += vo[k].stage != 0;
            uint32_t i2, j2;
            for (i2 = 1; i2 < n; i2++) { uint32_t x = tb[i2]; j2 = i2; while (j2 && tb[j2 - 1u] > x) { tb[j2] = tb[j2 - 1u]; j2--; } tb[j2] = x; }
            printf("run %d: mean %llu, median %u, 99%% %u, 99.9%% %u, worst %u x86 cycles a sample (%u voices on at the end)\n", run,
                   (unsigned long long)(tot / n / HALF_FRAMES), tb[n / 2u] / HALF_FRAMES, tb[n * 99u / 100u] / HALF_FRAMES,
                   tb[n * 999u / 1000u] / HALF_FRAMES, worst / HALF_FRAMES, on);
        }
    }
    return 0;
}
