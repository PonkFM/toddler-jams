/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: the pictures. The four places the friends live (a farm, a backyard, a pond, a forest), by day and
 * by night; the rainbow xylophone and its smiling shapes; the blob's playroom; things that float (hearts, notes,
 * stars, bubbles, confetti); the surprises (a rainbow across the sky, curtains for peekaboo, stars).
 *
 * Nothing flashes: changes are slow fades or moves, and the night comes in over a second. Included by toddlerjams.c. */
#pragma once

#define C8(x) RGB(((x) >> 16) & 255u, ((x) >> 8) & 255u, (x) & 255u)
static int32_t nt;                              /* the night now, 0 (day) .. 256 */
static uint32_t frame_n;

static uint32_t mix888(uint32_t a, uint32_t b, int32_t t)       /* t 0..256 of b */
{
    uint32_t r = (((a >> 16) & 255u) * (uint32_t)(256 - t) + ((b >> 16) & 255u) * (uint32_t)t) >> 8;
    uint32_t g = (((a >> 8) & 255u) * (uint32_t)(256 - t) + ((b >> 8) & 255u) * (uint32_t)t) >> 8;
    uint32_t bl = ((a & 255u) * (uint32_t)(256 - t) + (b & 255u) * (uint32_t)t) >> 8;
    return r << 16 | g << 8 | bl;
}
static uint32_t dn(uint32_t day, uint32_t night) { return C8(mix888(day, night, nt)); }   /* a colour by day/night */
static uint32_t dark(uint32_t day) { return C8(mix888(day, mix888(day, 0x1A2250u, 190), nt)); }  /* the night veils it */
#define Q(x) ((int32_t)(x) * 256)

static int32_t wave8(uint32_t ph) { return SIN256[ph & 255u]; }   /* -32767..32767 */

/* ---------------------------------------------------------------------------------------------- sky things */
static void sky(int32_t horizon, uint32_t top, uint32_t bot)
{
    fill_vgrad(0, horizon, mix888(top, 0x0E1538u, nt), mix888(bot, 0x2A3470u, nt));
}
static void sun_moon(void)
{
    if (nt < 220) {
        int32_t y = 40 + (nt * 140) / 256;
        fill_circ(Q(42), Q(y), Q(26), dn(0xFFF2B0u, 0xE8A070u));
        fill_circ(Q(42), Q(y), Q(19), dn(0xFFD84Au, 0xE88040u));
    }
    if (nt > 40) {
        int32_t y = 170 - (nt * 130) / 256;
        uint32_t skyc = C8(mix888(0x9AD4F5u, 0x0E1538u, nt));
        fill_circ(Q(196), Q(y), Q(18), C8(0xFFF6D0u));
        fill_circ(Q(205), Q(y - 5), Q(15), skyc);
    }
    if (nt > 120) {                             /* stars, slowly breathing */
        static const uint8_t SX[12] = {20, 64, 96, 140, 172, 222, 34, 120, 160, 206, 82, 232};
        static const uint8_t SY[12] = {18, 40, 14, 30, 10, 56, 70, 58, 74, 22, 86, 96};
        uint32_t i;
        for (i = 0; i < 12u; i++) {
            int32_t tw = wave8(frame_n * 2u + i * 37u), r = 120 + ((tw + 32767) >> 9) + (nt - 120) / 2;
            uint32_t c = C8(0xFFF4C0u);
            fill_ell(Q(SX[i]), Q(SY[i]), r * 3, (r * 3) >> 2, c);
            fill_ell(Q(SX[i]), Q(SY[i]), (r * 3) >> 2, r * 3, c);
        }
    }
}
static void cloud(int32_t x, int32_t y, int32_t s, uint32_t c)  /* x, y in px; s Q8 */
{
    fill_circ(Q(x) - 22 * s, Q(y) + 4 * s, 14 * s, c);
    fill_circ(Q(x), Q(y) - 6 * s, 18 * s, c);
    fill_circ(Q(x) + 22 * s, Q(y) + 2 * s, 14 * s, c);
    fill_ell(Q(x), Q(y) + 8 * s, 36 * s, 10 * s, c);
}
static void clouds(int32_t y0)
{
    uint32_t c = dn(0xFFFFFFu, 0x4A5488u);
    int32_t d = (int32_t)(frame_n / 3u);
    cloud(((d + 60) % 330) - 45, y0, 256, c);
    cloud(((d * 2 / 3 + 240) % 330) - 45, y0 + 26, 200, c);
}

/* ---------------------------------------------------------------------------------------------- the four places */
static void barn(int32_t x, int32_t y)
{
    uint32_t red = dark(0xD9534Au), roof = dark(0x8E3B3Bu), wh = dark(0xFFF6EAu);
    fill_tri(Q(x - 6), Q(y + 4), Q(x + 70), Q(y + 4), Q(x + 32), Q(y - 30), roof);
    fill_rect(x, y, 64, 62, red);
    fill_rbox(Q(x + 20), Q(y + 26), Q(24), Q(36), Q(2), wh);
    fill_rbox(Q(x + 23), Q(y + 29), Q(18), Q(33), Q(1), red);
    fill_line(Q(x + 23), Q(y + 30), Q(x + 41), Q(y + 61), Q(3), wh);
    fill_line(Q(x + 41), Q(y + 30), Q(x + 23), Q(y + 61), Q(3), wh);
    fill_rbox(Q(x + 26), Q(y + 6), Q(12), Q(12), Q(2), wh);
}
static void fence(int32_t x0, int32_t x1, int32_t y, uint32_t c)
{
    int32_t x;
    fill_rect(x0, y + 10, x1 - x0, 5, c);
    fill_rect(x0, y + 24, x1 - x0, 5, c);
    for (x = x0 + 2; x < x1; x += 20) {
        fill_rect(x, y, 10, 38, c);
        fill_tri(Q(x), Q(y), Q(x + 10), Q(y), Q(x + 5), Q(y - 7), c);
    }
}
static void tree(int32_t x, int32_t y, int32_t s, uint32_t leaf, uint32_t leaf2, uint32_t trunk)
{
    fill_rbox(Q(x) - 6 * s, Q(y), 12 * s, 40 * s, 3 * s, trunk);
    fill_circ(Q(x), Q(y) - 18 * s, 30 * s, leaf);
    fill_circ(Q(x) - 22 * s, Q(y) - 2 * s, 20 * s, leaf);
    fill_circ(Q(x) + 22 * s, Q(y) - 4 * s, 22 * s, leaf);
    fill_circ(Q(x) - 8 * s, Q(y) - 26 * s, 12 * s, leaf2);
}
static void flower(int32_t x, int32_t y, uint32_t petal)
{
    uint32_t k;
    for (k = 0; k < 5u; k++) {
        int32_t a = (int32_t)(k * 51u);
        fill_circ(Q(x) + ((5 * SIN256[(a + 64) & 255]) >> 7), Q(y) + ((5 * SIN256[a & 255]) >> 7), Q(4), petal);
    }
    fill_circ(Q(x), Q(y), Q(3), dark(0xFFD84Au));
}
static void mushroom(int32_t x, int32_t y, int32_t s)
{
    fill_rbox(Q(x) - 5 * s, Q(y) - 4 * s, 10 * s, 16 * s, 4 * s, dark(0xFFF2E0u));
    fill_ell(Q(x), Q(y) - 4 * s, 16 * s, 11 * s, dark(0xE8483Cu));
    fill_circ(Q(x) - 6 * s, Q(y) - 9 * s, 3 * s, dark(0xFFFFFFu));
    fill_circ(Q(x) + 6 * s, Q(y) - 6 * s, 2 * s, dark(0xFFFFFFu));
}

static void place(uint32_t hab)
{
    uint32_t c;
    switch (hab) {
    case H_FARM:
        sky(170, 0x8CCDF5u, 0xD6F0FFu);
        sun_moon();
        clouds(30);
        fill_ell(Q(40), Q(176), Q(130), Q(42), dark(0xA6DB80u));
        fill_ell(Q(220), Q(182), Q(120), Q(40), dark(0x98D274u));
        barn(176, 116);
        fence(0, 64, 134, dark(0xFFFFFFu));
        fill_vgrad(172, 240, mix888(0x8BD06Cu, 0x24402Eu, nt), mix888(0x6DB856u, 0x1C3426u, nt));
        break;
    case H_YARD:
        sky(150, 0x9AD4F5u, 0xE2F4FFu);
        sun_moon();
        clouds(26);
        tree(18, 112, 256, dark(0x6CC25Au), dark(0x86D46Eu), dark(0x9C6B46u));
        fence(0, 240, 132, dark(0xFFFFFFu));
        fill_vgrad(160, 240, mix888(0x93D873u, 0x26422Fu, nt), mix888(0x72BE5Au, 0x1C3426u, nt));
        flower(26, 196, dark(0xFF9AB8u)); flower(212, 204, dark(0xFFC857u)); flower(196, 226, dark(0xB79CFFu));
        flower(40, 228, dark(0x7EC8FFu));
        break;
    case H_POND:
        sky(140, 0x9AD4F5u, 0xE6F6FFu);
        sun_moon();
        clouds(24);
        c = dark(0x5EAE5Au);
        fill_circ(Q(10), Q(140), Q(22), c); fill_circ(Q(44), Q(136), Q(18), c); fill_circ(Q(200), Q(138), Q(20), c);
        fill_circ(Q(232), Q(134), Q(18), c);
        fill_rect(0, 138, 240, 10, dark(0x7CC464u));
        fill_vgrad(148, 240, mix888(0x72C8F0u, 0x1C3060u, nt), mix888(0x3E9AD6u, 0x14244Cu, nt));
        {
            int32_t d = (int32_t)((frame_n / 2u) % 40u), k;
            uint32_t rip = dark(0xA8E2FAu);
            for (k = 0; k < 4; k++) fill_ell(Q(30 + k * 60 + d), Q(162 + (k & 1) * 30), Q(18), Q(2), rip);
        }
        c = dark(0x5CBF5Au);
        fill_ell(Q(28), Q(210), Q(26), Q(8), c); fill_ell(Q(214), Q(186), Q(22), Q(7), c); fill_ell(Q(200), Q(228), Q(20), Q(6), c);
        flower(214, 182, dark(0xFF9AC8u));
        c = dark(0x5E9A44u);
        fill_line(Q(8), Q(200), Q(12), Q(150), Q(3), c); fill_line(Q(16), Q(204), Q(22), Q(156), Q(3), c);
        fill_ell(Q(12), Q(156), Q(4), Q(11), dark(0x8A5A36u)); fill_ell(Q(22), Q(162), Q(4), Q(10), dark(0x8A5A36u));
        break;
    default:                                    /* H_WOOD */
        sky(150, 0xA6DCC8u, 0xE6F6E6u);
        sun_moon();
        tree(20, 108, 300, dark(0x3F9A5Au), dark(0x54B06Eu), dark(0x7A5236u));
        tree(220, 104, 320, dark(0x3A9054u), dark(0x52AA6Au), dark(0x7A5236u));
        tree(176, 128, 200, dark(0x4CA866u), dark(0x62BA7Au), dark(0x86603Eu));
        fill_vgrad(160, 240, mix888(0x7EBE62u, 0x203A2Au, nt), mix888(0x5E9E4Cu, 0x182E22u, nt));
        mushroom(28, 200, 256);
        mushroom(214, 214, 200);
        break;
    }
}

/* ---------------------------------------------------------------------------------------------- floating things */
enum { PK_HEART, PK_NOTE, PK_STAR, PK_BUBBLE, PK_CONF, PK_SPARK, PK_PUFF, PK_ZZZ };
typedef struct { int16_t x, y, vx, vy; uint8_t kind, life, max, sz; uint32_t col; uint16_t ang; int16_t va; } prt_t;
#define NPRT 48u
static prt_t prt[NPRT];
static uint32_t vr_seed = 12345u;
static uint32_t vr(void) { vr_seed = vr_seed * 1103515245u + 12345u; return vr_seed >> 8; }
static const uint32_t CANDY[8] = {0xFF6B6Bu, 0xFFA94Du, 0xFFD43Bu, 0x69DB7Cu, 0x4DABF7u, 0xB197FCu, 0xF783ACu, 0x63E6BEu};

static void spawn(uint32_t kind, int32_t x, int32_t y, int32_t vx, int32_t vy, uint32_t col, uint32_t life, uint32_t sz)
{
    uint32_t i, best = 0, bl = 255;
    for (i = 0; i < NPRT; i++) {
        if (!prt[i].life) { best = i; break; }
        if (prt[i].life < bl) { bl = prt[i].life; best = i; }
    }
    prt[best].x = (int16_t)(x * 16); prt[best].y = (int16_t)(y * 16);
    prt[best].vx = (int16_t)vx; prt[best].vy = (int16_t)vy;
    prt[best].kind = (uint8_t)kind; prt[best].life = prt[best].max = (uint8_t)life; prt[best].sz = (uint8_t)sz;
    prt[best].col = col; prt[best].ang = (uint16_t)(vr() & 255u); prt[best].va = (int16_t)((int32_t)(vr() % 13u) - 6);
}
static void burst(uint32_t kind, int32_t x, int32_t y, uint32_t n, uint32_t spread)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t vx = (int32_t)(vr() % (spread * 2u + 1u)) - (int32_t)spread, vy = -8 - (int32_t)(vr() % 12u);
        if (kind == PK_CONF) vy = -30 - (int32_t)(vr() % 30u);
        if (kind == PK_SPARK) vy = (int32_t)(vr() % 41u) - 20;
        spawn(kind, x, y, vx, vy, CANDY[vr() & 7u], kind == PK_CONF ? 60u : 34u + (vr() & 15u), kind == PK_BUBBLE ? 8u + (vr() & 7u) : 9u + (vr() & 3u));
    }
}
static void confetti_rain(uint32_t n)           /* confetti from the top, all across */
{
    uint32_t i;
    for (i = 0; i < n; i++)
        spawn(PK_CONF, 6 + (int32_t)(vr() % 228u), -6 - (int32_t)(vr() % 50u), (int32_t)(vr() % 17u) - 8, 8 + (int32_t)(vr() % 16u),
              CANDY[vr() & 7u], 90u, 9u + (vr() & 3u));
}
static void prt_step(void)
{
    uint32_t i;
    for (i = 0; i < NPRT; i++) {
        prt_t *p = &prt[i];
        if (!p->life) continue;
        p->life--;
        p->x = (int16_t)(p->x + p->vx);
        p->y = (int16_t)(p->y + p->vy);
        p->ang = (uint16_t)(p->ang + p->va);
        switch (p->kind) {
        case PK_CONF: p->vy = (int16_t)(p->vy + 2); if (p->vy > 26) p->vy = 26; p->vx = (int16_t)(p->vx + (wave8(frame_n * 11u + i * 50u) >> 14)); break;
        case PK_STAR: break;
        case PK_SPARK: p->vx = (int16_t)((p->vx * 7) / 8); p->vy = (int16_t)((p->vy * 7) / 8); break;
        case PK_PUFF: p->sz = (uint8_t)(p->sz < 30u ? p->sz + 1u : p->sz); break;
        default: p->vx = (int16_t)(p->vx + (int32_t)(wave8(frame_n * 9u + i * 40u) >> 13)); if (p->vy > -14) p->vy = (int16_t)(p->vy - 1); break;
        }
        if (p->y < -40 * 16 || p->y > 280 * 16) p->life = 0;
    }
}
static void heart(int32_t x, int32_t y, int32_t r, uint32_t c)  /* Q8 */
{
    fill_circ(x - r / 2, y - r / 4, (r * 9) / 16, c);
    fill_circ(x + r / 2, y - r / 4, (r * 9) / 16, c);
    fill_tri(x - (r * 17) / 16, y - r / 16, x + (r * 17) / 16, y - r / 16, x, y + (r * 18) / 16, c);
}
static void star(int32_t x, int32_t y, int32_t r, uint32_t rot, uint32_t c)   /* Q8, five points */
{
    int32_t p[10], k;
    for (k = 0; k < 5; k++) {
        uint32_t a = rot + 192u + (uint32_t)k * 256u / 5u, b0 = a + 128u / 5u, b1 = a - 128u / 5u;
        int32_t ri = (r * 46) / 100;
        fill_tri(x + ((r * SIN256[(a + 64u) & 255u]) >> 15), y + ((r * SIN256[a & 255u]) >> 15),
                 x + ((ri * SIN256[(b0 + 64u) & 255u]) >> 15), y + ((ri * SIN256[b0 & 255u]) >> 15),
                 x + ((ri * SIN256[(b1 + 64u) & 255u]) >> 15), y + ((ri * SIN256[b1 & 255u]) >> 15), c);
        p[2 * k] = x + ((((ri * 21) >> 4) * SIN256[(b0 + 64u) & 255u]) >> 15);
        p[2 * k + 1] = y + ((((ri * 21) >> 4) * SIN256[b0 & 255u]) >> 15);
    }
    {
        int32_t pp[10];
        for (k = 0; k < 5; k++) { pp[2 * k] = x + (((p[2 * k] - x) * 13) >> 4); pp[2 * k + 1] = y + (((p[2 * k + 1] - y) * 13) >> 4); }
        fill_poly(pp, 5, c);
    }
}
static void note_glyph(int32_t x, int32_t y, int32_t r, uint32_t c)
{
    fill_rell(x, y, (r * 9) / 10, (r * 7) / 10, 236u, c);
    fill_line(x + (r * 7) / 10, y - r / 8, x + (r * 7) / 10, y - r * 3, r / 3, c);
    fill_line(x + (r * 7) / 10, y - r * 3, x + (r * 18) / 10, y - (r * 19) / 10, r / 3, c);
}
static void bubble(int32_t x, int32_t y, int32_t r)
{
    fill_circ(x, y, r, dn(0xBFE9FFu, 0x5A78B8u));
    fill_circ(x + r / 8, y + r / 8, (r * 13) / 16, dn(0xE4F6FFu, 0x7C96CCu));
    fill_circ(x - r / 3, y - r / 3, r / 4, C8(0xFFFFFFu));
}
static void prt_draw(void)
{
    uint32_t i;
    for (i = 0; i < NPRT; i++) {
        const prt_t *p = &prt[i];
        int32_t x, y, r;
        uint32_t c;
        if (!p->life) continue;
        x = (int32_t)p->x * 16; y = (int32_t)p->y * 16;
        r = (int32_t)p->sz << 8;
        if (p->life < 8u && p->kind != PK_CONF) r = (r * (int32_t)p->life) >> 3;
        if (p->max - p->life < 4u) r = (r * (int32_t)(p->max - p->life + 2u)) / 6;
        c = C8(p->col);
        switch (p->kind) {
        case PK_HEART: heart(x, y, r, c); break;
        case PK_NOTE: note_glyph(x, y, (r * 2) / 3, c); break;
        case PK_STAR: star(x, y, r, p->ang, C8(0xFFD43Bu)); break;
        case PK_BUBBLE: bubble(x, y, r); break;
        case PK_CONF: fill_rell(x, y, r / 2, r / 4, p->ang, c); break;
        case PK_SPARK: fill_ell(x, y, r / 2, r / 8, C8(0xFFF3B0u)); fill_ell(x, y, r / 8, r / 2, C8(0xFFF3B0u)); break;
        case PK_PUFF: fill_circ(x, y, r, dn(0xFFFFFFu, 0x8090B8u)); break;
        default: tj_text(x >> 8, y >> 8, &TJF_S, "Z", C8(0xFFFFFFu), C8(0x3A3260u)); break;
        }
    }
}

/* ---------------------------------------------------------------------------------------------- the rainbow */
static const uint32_t RAINBOW_C[7] = {0xFF5A5Au, 0xFF9F43u, 0xFFD93Bu, 0x5CD65Cu, 0x4DA3FFu, 0xA478F5u, 0xFF7EB6u};
static const char *const COLOUR_NAME[7] = {"RED", "ORANGE", "YELLOW", "GREEN", "BLUE", "PURPLE", "PINK"};
static const char *const SHAPE_NAME[4] = {"CIRCLE", "HEART", "STAR", "SQUARE"};

static void rainbow_arc(int32_t cx, int32_t cy, int32_t r0, uint32_t reveal)   /* reveal 0..256 left to right */
{
    int32_t b;
    uint32_t segs = (20u * reveal) >> 8, k;
    for (b = 0; b < 7; b++) {
        int32_t ro = r0 - b * 7, ri = ro - 7;
        uint32_t c = C8(mix888(RAINBOW_C[b], 0x303A70u, nt / 2));
        for (k = 0; k < segs; k++) {
            uint32_t a0 = 128u + k * 128u / 20u, a1 = 128u + (k + 1u) * 128u / 20u + 1u;
            int32_t q[8];
            q[0] = Q(cx) + ((Q(ro) * SIN256[(a0 + 64u) & 255u]) >> 15); q[1] = Q(cy) + ((Q(ro) * SIN256[a0 & 255u]) >> 15);
            q[2] = Q(cx) + ((Q(ro) * SIN256[(a1 + 64u) & 255u]) >> 15); q[3] = Q(cy) + ((Q(ro) * SIN256[a1 & 255u]) >> 15);
            q[4] = Q(cx) + ((Q(ri) * SIN256[(a1 + 64u) & 255u]) >> 15); q[5] = Q(cy) + ((Q(ri) * SIN256[a1 & 255u]) >> 15);
            q[6] = Q(cx) + ((Q(ri) * SIN256[(a0 + 64u) & 255u]) >> 15); q[7] = Q(cy) + ((Q(ri) * SIN256[a0 & 255u]) >> 15);
            fill_quad(q, c);
        }
    }
}

/* a shape with a face (RAINBOW): kind 0 circle, 1 heart, 2 star, 3 square */
static void face_on(int32_t x, int32_t y, int32_t r, uint32_t happy, uint32_t skin)
{
    int32_t ex = (r * 3) / 10, ey = -r / 10, er = r / 9 + 64;
    uint32_t ink = C8(0x3A2840u);
    if (happy) {
        fill_ell(x - ex, y + ey, er, (er * 2) / 3, ink); fill_ell(x - ex, y + ey + er / 2, (er * 9) / 8, (er * 2) / 3, skin);
        fill_ell(x + ex, y + ey, er, (er * 2) / 3, ink); fill_ell(x + ex, y + ey + er / 2, (er * 9) / 8, (er * 2) / 3, skin);
    } else {
        fill_ell(x - ex, y + ey, (er * 3) / 4, er, ink); fill_ell(x + ex, y + ey, (er * 3) / 4, er, ink);
        fill_circ(x - ex - er / 4, y + ey - er / 3, er / 3, C8(0xFFFFFFu)); fill_circ(x + ex - er / 4, y + ey - er / 3, er / 3, C8(0xFFFFFFu));
    }
    fill_ell(x, y + r / 4, (r * 2) / 9, (r * 2) / 15, ink);
    fill_ell(x, y + r / 4 - r / 13, (r * 2) / 8, (r * 2) / 15, skin);
    fill_ell(x - (r * 5) / 11, y + r / 7, r / 9, r / 14, C8(0xFF9AB0u));
    fill_ell(x + (r * 5) / 11, y + r / 7, r / 9, r / 14, C8(0xFF9AB0u));
}
static void shape_draw(uint32_t kind, int32_t x, int32_t y, int32_t r, uint32_t col888, uint32_t happy, uint32_t rot)
{
    uint32_t c = C8(col888), sh = C8(mix888(col888, 0x000000u, 40));
    switch (kind & 3u) {
    case 0: fill_circ(x, y + r / 14, r, sh); fill_circ(x, y, r, c); face_on(x, y, r, happy, c); break;
    case 1: heart(x, y + r / 14, (r * 9) / 10, sh); heart(x, y, (r * 9) / 10, c); face_on(x, y - r / 8, (r * 8) / 10, happy, c); break;
    case 2: star(x, y + r / 14, (r * 12) / 10, rot, sh); star(x, y, (r * 12) / 10, rot, c); face_on(x, y + r / 12, (r * 7) / 10, happy, c); break;
    default: fill_rbox(x - r, y - r + r / 14, 2 * r, 2 * r, r / 4, sh); fill_rbox(x - r, y - r, 2 * r, 2 * r, r / 4, c); face_on(x, y, r, happy, c); break;
    }
}
static void xylophone(const uint32_t *lit, int32_t y0)          /* seven bars, lit[] 0..256 */
{
    uint32_t i;
    uint32_t rail = dn(0x9C6B46u, 0x4A3A3Au);
    fill_rbox(Q(14), Q(y0 + 10), Q(212), Q(7), Q(3), rail);
    fill_rbox(Q(14), Q(y0 + 36), Q(212), Q(7), Q(3), rail);
    for (i = 0; i < 7u; i++) {
        int32_t x = 20 + (int32_t)i * 29, h = 52 - (int32_t)i * 3, bounce = (int32_t)(lit[i] >> 5), y = y0 + 26 - h / 2 - bounce;
        uint32_t col = mix888(mix888(RAINBOW_C[i], 0x1A2250u, nt / 3), 0xFFFFFFu, (int32_t)(lit[i] >> 2));
        fill_rbox(Q(x), Q(y + 2), Q(25), Q(h), Q(6), C8(mix888(RAINBOW_C[i], 0x000000u, 70)));
        fill_rbox(Q(x), Q(y), Q(25), Q(h), Q(6), C8(col));
        fill_circ(Q(x + 12), Q(y + 6), Q(2), C8(0xEEEEEEu));
        fill_circ(Q(x + 12), Q(y + h - 7), Q(2), C8(0xEEEEEEu));
    }
}

/* ---------------------------------------------------------------------------------------------- the playroom (SILLY) */
static void playroom(void)
{
    int32_t x, y;
    uint32_t dot = dn(0xF6EEFFu, 0x34306Au);
    fill_vgrad(0, 176, mix888(0xE4D6FFu, 0x1E1A48u, nt), mix888(0xF6E8FFu, 0x2A2660u, nt));
    for (y = 18; y < 170; y += 34)
        for (x = ((y / 34) & 1) * 20 + 12; x < 240; x += 40) fill_circ(Q(x), Q(y), Q(6), dot);
    sun_moon();
    fill_rect(0, 170, 240, 6, dn(0xC9A0DCu, 0x3A2E5Au));
    fill_vgrad(176, 240, mix888(0xE8B98Au, 0x3A2C2Au, nt), mix888(0xD49E6Cu, 0x2C2020u, nt));
    fill_ell(Q(120), Q(204), Q(100), Q(22), dn(0x7EC8FFu, 0x2A4A80u));
    fill_ell(Q(120), Q(204), Q(84), Q(16), dn(0xA8DCFFu, 0x3A5A90u));
}

/* ---------------------------------------------------------------------------------------------- words on the screen */
static void word_bubble(int32_t cx, int32_t y, const char *s, int32_t k)   /* k: Q8 size (pops in) */
{
    int32_t w = tj_text_w(&TJF_M, s) + 26, h = 38, ww = (w * k) >> 8, hh = (h * k) >> 8;
    if (ww < 8 || hh < 8) return;
    fill_rbox(Q(cx) - Q(ww) / 2 - Q(2), Q(y) + Q(h / 2 - hh / 2) - Q(2), Q(ww + 4), Q(hh + 4), Q(14), C8(0x3A2840u));
    fill_tri(Q(cx - 8), Q(y + h / 2 + hh / 2 - 2), Q(cx + 8), Q(y + h / 2 + hh / 2 - 2), Q(cx + 2), Q(y + h / 2 + hh / 2 + 11), C8(0x3A2840u));
    fill_rbox(Q(cx) - Q(ww) / 2, Q(y) + Q(h / 2 - hh / 2), Q(ww), Q(hh), Q(12), C8(0xFFFFFFu));
    fill_tri(Q(cx - 6), Q(y + h / 2 + hh / 2 - 3), Q(cx + 6), Q(y + h / 2 + hh / 2 - 3), Q(cx + 2), Q(y + h / 2 + hh / 2 + 7), C8(0xFFFFFFu));
    if (k > 200) tj_text_c(cx, y + 6, &TJF_M, s, C8(0x3A2840u), C8(0xFFFFFFu));
}
static void label(int32_t y, const char *s, uint32_t col)          /* a big word, as big as fits */
{
    const tjfont_t *f = tj_text_w(&TJF_L, s) <= 232 ? &TJF_L : &TJF_M;
    tj_text_c(120, y + (f == &TJF_L ? 0 : 6), f, s, col, C8(0x3A2840u));
}
static void curtains(int32_t closed)            /* 0 open .. 256 shut */
{
    int32_t w = (124 * closed) >> 8, x;
    uint32_t c1 = C8(0xE8486Au), c2 = C8(0xC93A5Cu);
    if (w <= 0) return;
    fill_rect(0, 0, w, 240, c1);
    for (x = w - 14; x > -14; x -= 28) fill_rect(x, 0, 8, 240, c2);
    fill_rect(240 - w, 0, w, 240, c1);
    for (x = 240 - w + 6; x < 240; x += 28) fill_rect(x, 0, 8, 240, c2);
    fill_rect(0, 0, 240, 14, C8(0xFFC857u));
}
static void veil(void)                          /* halves what is under it (the grown-up pages) */
{
    int32_t y, x;
    for (y = g_y0; y < g_y1; y++) {
        uint16_t *r = GROW(y);
        for (x = 0; x < 240; x++) r[x] = swap16(blend565(swap16(r[x]), RGB(16, 14, 40), 24));
    }
}
