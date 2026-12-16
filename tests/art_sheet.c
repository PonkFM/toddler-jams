/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: every friend on one sheet (build/host/art_sheet.ppm), to look at the drawings without the app.
 *   cc -O2 -Ifirmware/src -o build/host/art_sheet tests/art_sheet.c && build/host/art_sheet [open happy blink] */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CV_MAX (240u * 60u)
static uint16_t cv_px[CV_MAX];
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }
#include "tj_tables.h"
#include "tj_font.h"
#include "tj_gfx.h"
#include "tj_art.h"
static uint16_t frame[240 * 240];
int main(int argc, char **argv)
{
    uint32_t open = argc > 1 ? (uint32_t)atoi(argv[1]) : 0, happy = argc > 2 ? (uint32_t)atoi(argv[2]) : 0;
    uint32_t blink = argc > 3 ? (uint32_t)atoi(argv[3]) : 256, i, s, x, y;
    static uint8_t sheet[960 * 960 * 3];
    for (i = 0; i < N_FRIEND; i++) {
        pose_t p = {120 << 8, 118 << 8, 256, 256, 256, 0, 0, 0, blink, open, happy, 0, 0, 50, 0, 256};
        for (s = 0; s < 4u; s++) {
            g_y0 = (int32_t)s * 60; g_y1 = g_y0 + 60;
            fill_vgrad(0, 160, 0x9AD4F5u, 0xD8F0FFu);
            fill_vgrad(160, 240, 0x8CCF6Eu, 0x6DB858u);
            fill_ell(120 << 8, 196 << 8, 64 << 8, 9 << 8, RGB(90, 160, 80));
            draw_friend(i, &p);
            tj_text_c(120, 202, &TJF_L, FRIENDS[i].name, RGB(255, 255, 255), RGB(60, 44, 70));
            tj_text_c(120, 6, &TJF_M, FRIENDS[i].word, RGB(255, 236, 120), RGB(60, 44, 70));
            memcpy(frame + s * 60u * 240u, cv_px, 240u * 60u * 2u);
        }
        for (y = 0; y < 240u; y++)
            for (x = 0; x < 240u; x++) {
                uint32_t c = frame[y * 240u + x], r, g, b;
                uint8_t *o = sheet + (((i / 4u) * 240u + y) * 960u + (i % 4u) * 240u + x) * 3u;
                c = (c >> 8 | c << 8) & 0xFFFFu;
                r = (c >> 11) << 3; g = ((c >> 5) & 63u) << 2; b = (c & 31u) << 3;
                o[0] = (uint8_t)(r | r >> 5); o[1] = (uint8_t)(g | g >> 6); o[2] = (uint8_t)(b | b >> 5);
            }
    }
    {
        FILE *f = fopen(argc > 4 ? argv[4] : "build/host/art_sheet.ppm", "wb");
        fprintf(f, "P6 960 960 255\n");
        fwrite(sheet, 1, sizeof sheet, f);
        fclose(f);
    }
    return 0;
}
