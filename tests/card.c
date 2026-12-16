/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: the hub card (docs/card.png): three friends and the name. cc -O2 -Ifirmware/src tests/card.c */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define CV_MAX (240u * 60u)
static uint16_t cv_px[CV_MAX];
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }
#include "tj_tables.h"
#include "tj_font.h"
#include "tj_gfx.h"
#include "tj_art.h"
#include "tj_scene.h"
int main(void)
{
    static uint16_t fb[240 * 240];
    static uint8_t rgb[240 * 240 * 3];
    uint32_t s, i;
    for (s = 0; s < 4u; s++) {
        pose_t a = {Q(56), Q(148), 150, 256, 256, -6, 0, 0, 256, 0, 0, 0, 0, 50, 0, 256};
        pose_t b = {Q(184), Q(150), 150, 256, 256, 6, 0, 0, 256, 200, 1, 0, 0, 50, 0, 256};
        pose_t c = {Q(120), Q(160), 175, 256, 256, 0, 0, 0, 256, 0, 1, 0, 0, 50, 0, 256};
        g_y0 = (int32_t)s * 60; g_y1 = g_y0 + 60;
        place(H_YARD);
        rainbow_arc(120, 200, 150, 256);
        draw_friend(A_BUNNY_, &a);
        draw_friend(A_DUCK_, &b);
        draw_friend(A_COW_, &c);
        heart(Q(30), Q(96), Q(9), C8(0xFF6B6Bu)); heart(Q(212), Q(92), Q(8), C8(0xF783ACu));
        note_glyph(Q(98), Q(108), Q(5), C8(0x4DABF7u)); note_glyph(Q(150), Q(104), Q(5), C8(0xB197FCu));
        tj_text_c(120, 14, &TJF_L, "TODDLER", C8(0xFFD43Bu), C8(0x3A2840u));
        tj_text_c(120, 50, &TJF_L, "JAMS", C8(0xFF7EB6u), C8(0x3A2840u));
        memcpy(fb + s * 60u * 240u, cv_px, sizeof cv_px);
    }
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t c = swap16(fb[i]), r = (c >> 11) << 3, g = ((c >> 5) & 63u) << 2, b = (c & 31u) << 3;
        rgb[3u * i] = (uint8_t)(r | r >> 5); rgb[3u * i + 1u] = (uint8_t)(g | g >> 6); rgb[3u * i + 2u] = (uint8_t)(b | b >> 5);
    }
    {
        FILE *f = fopen("build/host/card.ppm", "wb");
        fprintf(f, "P6 240 240 255\n");
        fwrite(rgb, 1, sizeof rgb, f);
        fclose(f);
    }
    return 0;
}
