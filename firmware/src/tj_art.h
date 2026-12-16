/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: the animal friends, drawn from shapes (all of them ours: round, soft, friendly).
 *
 * A friend is a list of parts in its own little world (pixels at size 1, the middle of its head at 0, 0, y down):
 * ellipses, triangles, lines, eyes that blink and look happy, a mouth (or a beak, or a bill) that opens with its
 * voice, ears and wings that wiggle around a pivot, a tail that wags. draw_friend() places it on the screen at any
 * size, squashed or stretched, tilted. */
#pragma once

enum { P_END, P_ELL, P_TRI, P_LINE, P_EYE, P_EYEW, P_MOUTH, P_BEAK, P_BILL, P_RBOX };
#define F_MIR 0x10u                             /* and its mirror image (x -> -x) */
#define F_WIG 0x20u                             /* turns with the wiggle around its pivot (ears, wings) */
#define F_WAG 0x40u                             /* turns with the wag around its pivot (a tail) */
typedef struct { uint8_t t, c; int16_t v[8]; } part_t;

/* colours: 0..7 the friend's own, then these */
enum { CI_INK = 8, CI_WHITE, CI_BLUSH, CI_MOUTH, CI_TONGUE, CI_SHADE };
static const uint8_t GLOBAL_C[6][3] = {{58, 40, 48}, {255, 255, 255}, {255, 150, 165}, {120, 38, 56}, {245, 110, 125}, {0, 0, 0}};

#define DG(d) ((int16_t)(((d) * 256) / 360))
#define E(c, x, y, rx, ry) {P_ELL, c, {x, y, rx, ry, 0, 0, 0, 0}}
#define EM(c, x, y, rx, ry) {P_ELL | F_MIR, c, {x, y, rx, ry, 0, 0, 0, 0}}
#define ER(c, x, y, rx, ry, d) {P_ELL, c, {x, y, rx, ry, DG(d), 0, 0, 0}}
#define ERM(c, x, y, rx, ry, d) {P_ELL | F_MIR, c, {x, y, rx, ry, DG(d), 0, 0, 0}}
#define EWM(c, x, y, rx, ry, d, px, py) {P_ELL | F_MIR | F_WIG, c, {x, y, rx, ry, DG(d), 0, px, py}}
#define EW(c, x, y, rx, ry, d, px, py) {P_ELL | F_WAG, c, {x, y, rx, ry, DG(d), 0, px, py}}
#define T(c, a, b, cc, d, e, f) {P_TRI, c, {a, b, cc, d, e, f, 0, 0}}
#define TM(c, a, b, cc, d, e, f) {P_TRI | F_MIR, c, {a, b, cc, d, e, f, 0, 0}}
#define TWM(c, a, b, cc, d, e, f, px, py) {P_TRI | F_MIR | F_WIG, c, {a, b, cc, d, e, f, px, py}}
#define TW(c, a, b, cc, d, e, f, px, py) {P_TRI | F_WAG, c, {a, b, cc, d, e, f, px, py}}
#define LN(c, a, b, cc, d, w) {P_LINE, c, {a, b, cc, d, w, 0, 0, 0}}
#define LNM(c, a, b, cc, d, w) {P_LINE | F_MIR, c, {a, b, cc, d, w, 0, 0, 0}}
#define EYE(x, y, rx, ry, skin) {P_EYE | F_MIR, skin, {x, y, rx, ry, 0, 0, 0, 0}}
#define EYEW(x, y, rw, rp, iris, skin) {P_EYEW | F_MIR, skin, {x, y, rw, rp, iris, 0, 0, 0}}
#define MOUTH(x, y, w, h, skin) {P_MOUTH, skin, {x, y, w, h, 0, 0, 0, 0}}
#define BEAK(x, y, w, len, c, c2) {P_BEAK, c, {x, y, w, len, c2, 0, 0, 0}}
#define BILL(x, y, rx, ry, c, c2) {P_BILL, c, {x, y, rx, ry, c2, 0, 0, 0}}
#define RB(c, x, y, w, h, r) {P_RBOX, c, {x, y, w, h, r, 0, 0, 0}}
#define END {P_END, 0, {0, 0, 0, 0, 0, 0, 0, 0}}

/* ---------------------------------------------------------------------------------------------- the farm */
static const part_t A_COW[] = {             /* 0 white 1 spots 2 muzzle 3 horns 4 nostrils 5 inner ear */
    E(0, 0, 74, 50, 36), E(1, -24, 70, 15, 12), E(1, 26, 84, 11, 9),
    EWM(0, -58, -14, 24, 11, -18, -38, -14), EWM(5, -60, -13, 15, 6, -18, -38, -14),
    ERM(3, -30, -46, 7, 13, -28),
    E(0, 0, 0, 50, 46), E(1, 24, -26, 17, 14), E(1, -30, -34, 9, 7),
    E(2, 0, 25, 40, 25), EM(4, -14, 22, 6, 8),
    EYE(-21, -8, 7, 9, 0), MOUTH(0, 39, 10, 10, 2), END};
static const part_t A_PIG[] = {             /* 0 pink 1 darker 2 snout 3 nostril */
    E(0, 0, 72, 48, 36), TW(1, 44, 64, 58, 56, 52, 70, 44, 64),
    TWM(0, -46, -14, -16, -38, -50, -54, -30, -26), TWM(1, -42, -20, -24, -34, -46, -46, -30, -26),
    E(0, 0, 0, 52, 46),
    EM(CI_BLUSH, -34, 16, 10, 6),
    E(2, 0, 14, 22, 15), EM(3, -8, 14, 4, 6),
    EYE(-22, -12, 6, 8, 0), MOUTH(0, 35, 9, 9, 0), END};
static const part_t A_SHEEP[] = {           /* 0 wool 1 face 2 nose 3 legs */
    E(0, -36, 64, 24, 24), E(0, -12, 58, 26, 26), E(0, 14, 58, 26, 26), E(0, 38, 66, 24, 24), E(0, 0, 80, 36, 26),
    EWM(1, -50, 2, 20, 9, -14, -30, 0),
    E(0, 0, -40, 22, 20), EM(0, -26, -32, 20, 20), EM(0, -40, -12, 16, 16), EM(0, -14, -46, 18, 16),
    E(1, 0, 8, 33, 40),
    E(0, 0, -28, 18, 14), EM(0, -15, -24, 13, 12),
    EM(CI_BLUSH, -21, 22, 7, 5),
    E(2, 0, 26, 7, 4),
    EYE(-13, 4, 6, 8, 1), MOUTH(0, 36, 8, 8, 1), END};
static const part_t A_HORSE[] = {           /* 0 brown 1 mane 2 muzzle 3 blaze 4 nostril */
    E(0, 0, 76, 46, 34), ERM(1, -26, 44, 9, 18, 14),
    TWM(0, -32, -38, -14, -42, -30, -72, -24, -40), TWM(2, -28, -42, -18, -44, -28, -64, -24, -40),
    E(0, 0, -2, 38, 52),
    ERM(1, -12, -50, 12, 8, -20), E(1, 4, -52, 12, 8), E(1, 0, -44, 14, 9),
    E(3, 0, -12, 7, 22),
    E(2, 0, 34, 30, 22), EM(4, -11, 36, 4, 6),
    EYE(-22, -6, 6, 8, 0), MOUTH(0, 48, 9, 9, 2), END};
/* ---------------------------------------------------------------------------------------------- the backyard */
static const part_t A_PUPPY[] = {           /* 0 tan 1 brown 2 cream 3 nose */
    E(0, 0, 72, 46, 36), E(2, 0, 78, 24, 22), TW(0, 40, 60, 62, 44, 50, 70, 40, 62),
    E(0, 0, 0, 50, 46),
    E(1, 19, -10, 16, 15),
    EWM(1, -50, -2, 15, 31, 14, -40, -30),
    EM(CI_BLUSH, -32, 18, 9, 6),
    E(2, 0, 22, 26, 20), E(3, 0, 11, 9, 6), E(CI_WHITE, -3, 9, 3, 2),
    EYE(-18, -8, 7, 9, 0), MOUTH(0, 30, 9, 11, 2), END};
static const part_t A_KITTY[] = {           /* 0 orange 1 stripes 2 cream 3 pink nose 4 inner ear */
    EW(0, 42, 56, 8, 30, 20, 36, 80), E(0, 0, 72, 44, 34), E(2, 0, 70, 22, 22),
    TWM(0, -48, -18, -14, -40, -42, -58, -30, -32), TWM(4, -42, -22, -24, -34, -39, -48, -30, -32),
    E(0, 0, 0, 52, 44),
    E(1, 0, -34, 4, 10), ERM(1, -13, -32, 3, 8, 22),
    EM(CI_BLUSH, -32, 12, 9, 6),
    EM(2, -9, 18, 12, 9), T(3, -5, 9, 5, 9, 0, 15),
    LNM(CI_INK, -25, 15, -50, 9, 2), LNM(CI_INK, -25, 21, -50, 23, 2),
    EYE(-20, -6, 7, 9, 0), MOUTH(0, 27, 7, 9, 2), END};
static const part_t A_BUNNY[] = {           /* 0 grey 1 inner ear 2 white */
    E(0, 0, 72, 42, 34), E(2, 0, 80, 22, 20),
    EWM(0, -20, -60, 13, 38, -8, -18, -30), EWM(1, -20, -58, 7, 28, -8, -18, -30),
    E(0, 0, 0, 46, 42),
    EM(CI_BLUSH, -28, 14, 8, 6),
    EM(2, -8, 18, 11, 9), T(CI_BLUSH, -5, 10, 5, 10, 0, 15),
    RB(CI_WHITE, -6, 26, 12, 9, 3), LN(CI_SHADE, 0, 27, 0, 34, 1),
    EYE(-18, -6, 7, 9, 0), END};
static const part_t A_BIRD[] = {            /* 0 blue 1 belly 2 wing 3 beak 4 feet */
    ERM(4, -14, 74, 8, 4, 0),
    EWM(2, -50, 26, 14, 26, 20, -44, 8),
    E(0, 0, 20, 54, 56),
    T(0, -8, -32, 6, -34, -6, -50), T(0, 0, -32, 12, -32, 8, -46),
    E(1, 0, 38, 34, 32),
    EM(CI_BLUSH, -30, 12, 8, 6),
    EYE(-18, -4, 7, 9, 0), BEAK(0, 6, 9, 13, 3, 4), END};
/* ---------------------------------------------------------------------------------------------- the pond */
static const part_t A_DUCK[] = {            /* 0 yellow 1 wing 2 bill 3 lower bill */
    E(0, 0, 72, 46, 34), ERM(1, -40, 70, 14, 24, 20),
    E(0, 0, 0, 48, 46), ER(0, 2, -46, 7, 12, 20), ER(0, 10, -48, 5, 9, 45),
    EM(CI_BLUSH, -32, 8, 9, 6),
    EYE(-18, -12, 7, 9, 0), BILL(0, 16, 24, 10, 2, 3), END};
static const part_t A_FROG[] = {            /* 0 green 1 belly 2 spots */
    EM(0, -42, 92, 16, 8), E(0, 0, 64, 52, 34), E(1, 0, 72, 32, 22),
    EM(0, -28, -26, 20, 20),
    E(0, 0, 6, 60, 40),
    E(2, 20, -4, 6, 5), E(2, -30, 12, 4, 4), E(2, 36, 18, 3, 3),
    EM(CI_BLUSH, -40, 16, 9, 6),
    EYEW(-28, -28, 14, 7, 0, 0), MOUTH(0, 22, 26, 20, 0), END};
static const part_t A_TURTLE[] = {          /* 0 shell 1 pattern 2 skin 3 rim */
    EM(2, -50, 92, 16, 12),
    E(0, 0, 50, 66, 48),
    E(1, 0, 40, 18, 15), EM(1, -34, 54, 14, 12), EM(1, -20, 22, 12, 10),
    E(3, 0, 88, 64, 13),
    E(2, 0, -8, 38, 34),
    EM(CI_BLUSH, -24, 6, 7, 5),
    EYE(-14, -12, 6, 8, 2), MOUTH(0, 10, 8, 8, 2), END};
static const part_t A_FISH[] = {            /* 0 orange 1 fins 2 stripe 3 eye white */
    TW(1, 40, 10, 84, -22, 84, 42, 44, 10), TW(0, 44, 10, 78, -10, 78, 30, 44, 10),
    T(1, -24, -26, 18, -28, 6, -46),
    E(0, -6, 10, 56, 40),
    ER(2, 10, 10, 6, 36, 0),
    EW(1, -8, 26, 14, 8, 30, -2, 20),
    E(CI_BLUSH, -36, 24, 8, 5),
    {P_EYEW, 0, {-30, -2, 12, 6, 0, 0, 0, 0}},
    MOUTH(-56, 16, 6, 9, 0), END};
/* ---------------------------------------------------------------------------------------------- the forest */
static const part_t A_BEAR[] = {            /* 0 brown 1 muzzle 2 nose 3 inner ear */
    E(0, 0, 72, 48, 36), E(1, 0, 80, 28, 22),
    EWM(0, -38, -36, 15, 15, 0, -30, -26), EWM(3, -38, -36, 8, 8, 0, -30, -26),
    E(0, 0, 0, 50, 46),
    EM(CI_BLUSH, -32, 14, 9, 6),
    E(1, 0, 20, 24, 18), E(2, 0, 11, 10, 7), E(CI_WHITE, -3, 9, 3, 2),
    EYE(-20, -8, 6, 8, 0), MOUTH(0, 28, 8, 10, 1), END};
static const part_t A_OWL[] = {             /* 0 brown 1 face 2 wing 3 beak 4 iris 5 belly */
    EM(3, -14, 80, 7, 4),
    EWM(2, -50, 30, 14, 34, 10, -42, 4),
    E(0, 0, 18, 52, 62),
    TWM(0, -46, -28, -22, -40, -46, -62, -36, -34),
    E(5, 0, 50, 32, 28),
    TM(2, -12, 44, -4, 44, -8, 52), T(2, -4, 56, 4, 56, 0, 64), TM(2, -20, 56, -12, 56, -16, 64),
    EM(1, -18, -6, 23, 23),
    EYEW(-18, -6, 15, 7, 4, 1), BEAK(0, 10, 6, 12, 3, 3), END};
static const part_t A_FOX[] = {             /* 0 orange 1 white 2 dark 3 inner ear */
    EW(0, 44, 66, 14, 34, 40, 30, 86), EW(1, 64, 44, 9, 10, 40, 30, 86),
    E(0, 0, 72, 42, 34), E(1, 0, 68, 22, 22),
    TWM(0, -46, -12, -18, -36, -46, -66, -34, -26), TWM(3, -42, -18, -26, -32, -42, -54, -34, -26),
    TWM(2, -46, -58, -42, -52, -46, -66, -34, -26),
    E(0, 0, 0, 52, 40),
    ERM(1, -22, 16, 24, 15, 20), T(1, -16, 12, 16, 12, 0, 36),
    EYE(-20, -6, 6, 8, 0), E(2, 0, 31, 7, 5), MOUTH(0, 39, 6, 7, 1), END};
static const part_t A_HEDGEHOG[] = {        /* 0 spikes 1 face 2 nose 3 tips */
    TM(0, -30, -30, -8, -40, -28, -66), TM(0, -50, -12, -30, -30, -62, -46), TM(0, -60, 10, -48, -14, -78, -18),
    TM(0, -60, 34, -60, 8, -82, 22), T(0, -12, -36, 12, -36, 0, -70),
    E(0, 0, 18, 60, 56),
    TM(3, -24, -18, -10, -26, -22, -40), TM(3, -42, -2, -28, -14, -46, -26),
    E(1, 0, 26, 40, 36),
    EM(1, -32, 0, 7, 7),
    EM(CI_BLUSH, -24, 34, 7, 5),
    E(1, 0, 42, 14, 10), E(2, 0, 38, 6, 4),
    EYE(-14, 14, 5, 7, 1), MOUTH(0, 50, 6, 7, 1), END};

/* ---- the friends */
enum { H_FARM, H_YARD, H_POND, H_WOOD };
typedef struct {
    const char *name, *word;
    const part_t *parts;
    uint8_t hab, voice;
    int8_t mouth_dy;                            /* (unused for now) */
    uint8_t pal[8][3];
} friend_t;
enum { A_COW_, A_PIG_, A_SHEEP_, A_HORSE_, A_PUPPY_, A_KITTY_, A_BUNNY_, A_BIRD_, A_DUCK_, A_FROG_, A_TURTLE_, A_FISH_,
       A_BEAR_, A_OWL_, A_FOX_, A_HEDGEHOG_, N_FRIEND };
static const friend_t FRIENDS[N_FRIEND] = {
    {"COW", "MOO!", A_COW, H_FARM, 0, 0, {{250, 248, 242}, {66, 58, 66}, {250, 188, 192}, {240, 222, 175}, {205, 110, 125}, {250, 190, 195}}},
    {"PIG", "OINK!", A_PIG, H_FARM, 1, 0, {{250, 182, 192}, {232, 138, 160}, {242, 150, 170}, {176, 80, 104}}},
    {"SHEEP", "BAA!", A_SHEEP, H_FARM, 2, 0, {{252, 250, 245}, {255, 224, 212}, {214, 130, 130}}},
    {"HORSE", "NEIGH!", A_HORSE, H_FARM, 3, 0, {{186, 122, 82}, {92, 56, 44}, {232, 196, 156}, {250, 245, 240}, {110, 70, 60}}},
    {"PUPPY", "WOOF!", A_PUPPY, H_YARD, 4, 0, {{226, 176, 116}, {150, 96, 62}, {252, 238, 218}, {60, 40, 44}}},
    {"KITTY", "MEOW!", A_KITTY, H_YARD, 5, 0, {{246, 168, 86}, {216, 124, 56}, {255, 240, 220}, {250, 140, 160}, {250, 180, 185}}},
    {"BUNNY", "HOP HOP!", A_BUNNY, H_YARD, 6, 0, {{222, 214, 222}, {250, 178, 190}, {255, 255, 255}}},
    {"BIRD", "TWEET!", A_BIRD, H_YARD, 7, 0, {{106, 168, 232}, {255, 232, 196}, {74, 126, 206}, {252, 172, 58}, {236, 140, 50}}},
    {"DUCK", "QUACK!", A_DUCK, H_POND, 8, 0, {{255, 214, 76}, {240, 186, 54}, {252, 150, 48}, {222, 112, 38}}},
    {"FROG", "RIBBIT!", A_FROG, H_POND, 9, 0, {{118, 200, 92}, {222, 242, 170}, {84, 162, 72}}},
    {"TURTLE", "BLOOP!", A_TURTLE, H_POND, 10, 0, {{76, 150, 92}, {130, 196, 112}, {176, 216, 132}, {200, 168, 98}}},
    {"FISH", "BLUB BLUB!", A_FISH, H_POND, 11, 0, {{252, 140, 56}, {255, 192, 112}, {255, 236, 210}}},
    {"BEAR", "RAWR!", A_BEAR, H_WOOD, 12, 0, {{164, 112, 76}, {230, 196, 156}, {64, 42, 40}, {214, 160, 120}}},
    {"OWL", "HOO HOO!", A_OWL, H_WOOD, 13, 0, {{150, 118, 98}, {236, 216, 184}, {116, 88, 72}, {250, 186, 60}, {255, 160, 40}, {214, 190, 160}}},
    {"FOX", "YIP YIP!", A_FOX, H_WOOD, 14, 0, {{242, 132, 58}, {255, 246, 236}, {66, 44, 44}, {255, 210, 190}}},
    {"HEDGEHOG", "SNIFF!", A_HEDGEHOG, H_WOOD, 15, 0, {{140, 100, 74}, {238, 204, 164}, {60, 40, 44}, {196, 160, 128}}},
};

/* ---- placing one on the screen */
typedef struct {
    int32_t cx, cy;                             /* the screen point of its 0, 0 (Q8) */
    int32_t s, sx, sy;                          /* size, squash x, stretch y (Q8, 256 = 1) */
    int32_t tilt;                               /* a lean, 0..255 a full turn (small: +-12) */
    int32_t wig, wag;                           /* the ears' and the tail's turn */
    uint32_t blink;                             /* 256 open .. 0 shut */
    uint32_t open;                              /* the mouth, 0 .. 256 */
    uint32_t happy;                             /* eyes squeezed shut, smiling */
    int32_t lookx;                              /* the glints shift (Q8 px) */
    uint32_t tint;                              /* night: 0 = day .. 20 = deep night (a blue veil) */
    int32_t pivot;                              /* where it leans from (its world y): 50 its feet, 0 its middle */
    uint32_t frown;                             /* the mouth turns down */
    int32_t eye_k;                              /* its eyes' size (Q8, 256 as drawn) */
} pose_t;

static uint32_t fr_col[16];
static void friend_colours(const uint8_t (*pal)[3], uint32_t tint)
{
    uint32_t i;
    for (i = 0; i < 14u; i++) {
        const uint8_t *c = i < 8u ? pal[i] : GLOBAL_C[i - 8u];
        uint32_t col = RGB(c[0], c[1], c[2]);
        if (i == CI_SHADE) col = RGB(200, 200, 205);
        fr_col[i] = tint ? mix565(col, RGB(40, 50, 110), tint) : col;
    }
}

static const pose_t *pz;
static int32_t pz_kx, pz_ky, pz_ca, pz_sa, pz_mx;
static void xf(int32_t x, int32_t y, int32_t *ox, int32_t *oy)    /* its world (px) -> the screen (Q8) */
{
    int32_t X = x * pz_mx * pz_kx, Y = (y - pz->pivot) * pz_ky;     /* (it leans from its pivot) */
    *ox = pz->cx + ((X * pz_ca - Y * pz_sa) >> 15);
    *oy = pz->cy + pz->pivot * pz_ky + ((X * pz_sa + Y * pz_ca) >> 15);
}
static void rot_about(int32_t *x, int32_t *y, int32_t px, int32_t py, int32_t a)   /* in its world, a in 1/256 turns */
{
    int32_t dx = *x - px, dy = *y - py, c = SIN256[(a + 64) & 255], s = SIN256[a & 255];
    *x = px + ((dx * c - dy * s) >> 15);
    *y = py + ((dx * s + dy * c) >> 15);
}

static void draw_eye(int32_t x, int32_t y, int32_t rx, int32_t ry, uint32_t skin, int32_t white, int32_t iris)
{
    int32_t X, Y, kx = pz_kx, ky = pz_ky;
    uint32_t b = pz->blink;
    xf(x, y, &X, &Y);
    if (pz->eye_k && pz->eye_k != 256) { rx = (rx * pz->eye_k) >> 8; ry = (ry * pz->eye_k) >> 8; }
    if (pz->happy || b < 70u) {                 /* shut: an arc (happy: up, asleep: down) */
        int32_t w = rx * kx, h = (ry * ky * 5) >> 3, up = pz->happy ? 1 : -1;
        if (white) { w = (w * 4) / 5; }
        fill_ell(X, Y, w, h, fr_col[CI_INK]);
        fill_ell(X, Y + up * ((h * 6) >> 3), (w * 9) >> 3, h, fr_col[skin]);
        return;
    }
    if (white) {
        fill_ell(X, Y, rx * kx, rx * ky * (int32_t)b >> 8, fr_col[CI_WHITE]);
        if (iris) fill_ell(X + (pz->lookx >> 1), Y + (ry * ky >> 2), (ry * kx * 3) >> 1, (ry * ky * 3 * (int32_t)b) >> 9, fr_col[iris]);
        fill_ell(X + (pz->lookx >> 1), Y + (ry * ky >> 2), ry * kx, (ry * ky * (int32_t)b) >> 8, fr_col[CI_INK]);
        fill_circ(X - ((ry * kx) >> 1) + (pz->lookx >> 1), Y - ((ry * ky) >> 2), (ry * kx * 2) / 5, fr_col[CI_WHITE]);
        return;
    }
    fill_ell(X, Y, rx * kx, (ry * ky * (int32_t)b) >> 8, fr_col[CI_INK]);
    fill_circ(X - ((rx * kx * 3) / 10) + pz->lookx, Y - ((ry * ky * 3) / 8), (rx * kx * 2) / 5, fr_col[CI_WHITE]);
    fill_circ(X + ((rx * kx * 3) / 10) + pz->lookx, Y + ((ry * ky * 3) / 10), (rx * kx) / 6, fr_col[CI_WHITE]);
}

static void draw_mouth(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t skin)
{
    int32_t X, Y, kx = pz_kx, ky = pz_ky, o = (int32_t)pz->open;
    xf(x, y, &X, &Y);
    if (o < 40 && !(pz->happy && o)) {          /* a smile (or a frown) */
        int32_t ww = w * kx, hh = (w * ky * 9) >> 4, d = pz->frown ? 1 : -1;
        fill_ell(X, Y, ww, hh, fr_col[CI_INK]);
        fill_ell(X, Y + d * ((w * ky * 5) >> 4), (ww * 9) >> 3, hh, fr_col[skin]);
        return;
    }
    {
        int32_t oh = ((h * o * 3) >> 9) + (w >> 2) + 1, mw = (w * 14) >> 4;
        fill_ell(X, Y + ((oh * ky) >> 2), mw * kx, oh * ky, fr_col[CI_MOUTH]);
        fill_ell(X, Y + ((oh * ky * 3) >> 2), (mw * kx * 5) >> 3, (oh * ky * 3) >> 3, fr_col[CI_TONGUE]);
    }
}

static void draw_part(const part_t *p, int32_t mir)
{
    int32_t v[8], i, X0, Y0, X1, Y1, X2, Y2;
    uint32_t col = fr_col[p->c & 15u];
    for (i = 0; i < 8; i++) v[i] = p->v[i];
    pz_mx = mir ? -1 : 1;
    switch (p->t & 15u) {
    case P_ELL: {
        int32_t a = v[4];
        if (p->t & (F_WIG | F_WAG)) {           /* (in its world, before the mirror) */
            int32_t t = p->t & F_WIG ? pz->wig : pz->wag;
            rot_about(&v[0], &v[1], v[6], v[7], t);
            a += t;
        }
        xf(v[0], v[1], &X0, &Y0);
        fill_rell(X0, Y0, v[2] * pz_kx, v[3] * pz_ky, (uint32_t)(a * pz_mx + pz->tilt) & 255u, col);
        break;
    }
    case P_TRI:
        if (p->t & (F_WIG | F_WAG)) {
            int32_t t = p->t & F_WIG ? pz->wig : pz->wag;
            rot_about(&v[0], &v[1], v[6], v[7], t);
            rot_about(&v[2], &v[3], v[6], v[7], t);
            rot_about(&v[4], &v[5], v[6], v[7], t);
        }
        xf(v[0], v[1], &X0, &Y0);
        xf(v[2], v[3], &X1, &Y1);
        xf(v[4], v[5], &X2, &Y2);
        fill_tri(X0, Y0, X1, Y1, X2, Y2, col);
        break;
    case P_LINE:
        xf(v[0], v[1], &X0, &Y0);
        xf(v[2], v[3], &X1, &Y1);
        fill_line(X0, Y0, X1, Y1, v[4] * pz_kx, col);
        break;
    case P_EYE: draw_eye(v[0], v[1], v[2], v[3], p->c, 0, 0); break;
    case P_EYEW: draw_eye(v[0], v[1], v[2], v[3], p->c, 1, v[4]); break;
    case P_MOUTH: draw_mouth(v[0], v[1], v[2], v[3], p->c); break;
    case P_BEAK: {
        int32_t op = (v[3] * (int32_t)pz->open) >> 9, w = v[2], ln = v[3];
        uint32_t c2 = fr_col[v[4] & 15];
        xf(v[0] - (w * 3) / 4, v[1] + op, &X0, &Y0); xf(v[0] + (w * 3) / 4, v[1] + op, &X1, &Y1); xf(v[0], v[1] + (ln * 3) / 4 + op, &X2, &Y2);
        fill_tri(X0, Y0, X1, Y1, X2, Y2, c2);
        if (op > 1) { xf(v[0], v[1] + (ln >> 2) + (op >> 1), &X0, &Y0); fill_ell(X0, Y0, (w * pz_kx * 5) >> 3, ((ln >> 2) + (op >> 1)) * pz_ky, fr_col[CI_MOUTH]); }
        xf(v[0] - w, v[1], &X0, &Y0); xf(v[0] + w, v[1], &X1, &Y1); xf(v[0], v[1] + ln, &X2, &Y2);
        fill_tri(X0, Y0, X1, Y1, X2, Y2, col);
        break;
    }
    case P_BILL: {
        int32_t op = (v[3] * (int32_t)pz->open * 3) >> 9;
        uint32_t c2 = fr_col[v[4] & 15];
        xf(v[0], v[1] + (v[3] * 3) / 4 + op, &X0, &Y0);
        fill_ell(X0, Y0, (v[2] * pz_kx * 7) >> 3, (v[3] * pz_ky * 3) >> 2, c2);
        if (op > 1) { xf(v[0], v[1] + (v[3] >> 1) + (op >> 1), &X0, &Y0); fill_ell(X0, Y0, (v[2] * pz_kx * 3) >> 2, ((v[3] >> 1) + (op >> 1)) * pz_ky, fr_col[CI_MOUTH]); }
        xf(v[0], v[1], &X0, &Y0);
        fill_ell(X0, Y0, v[2] * pz_kx, v[3] * pz_ky, col);
        xf(v[0] - v[2] / 3, v[1] - v[3] / 4, &X0, &Y0); fill_ell(X0, Y0, 2 * pz_kx, (3 * pz_ky) >> 1, c2);
        xf(v[0] + v[2] / 3, v[1] - v[3] / 4, &X0, &Y0); fill_ell(X0, Y0, 2 * pz_kx, (3 * pz_ky) >> 1, c2);
        break;
    }
    case P_RBOX:
        xf(v[0], v[1], &X0, &Y0);
        fill_rbox(X0, Y0, v[2] * pz_kx, v[3] * pz_ky, v[4] * pz_kx, col);
        break;
    default: break;
    }
}

static void draw_parts(const part_t *parts, const uint8_t (*pal)[3], const pose_t *p)
{
    const part_t *q;
    int32_t top, bot;
    pz = p;
    pz_kx = (p->s * p->sx) >> 8;
    pz_ky = (p->s * p->sy) >> 8;
    top = p->cy - 110 * pz_ky;                  /* (none of it is outside these) */
    bot = p->cy + 110 * pz_ky;
    if (bot < (g_y0 << 8) || top > (g_y1 << 8)) return;
    pz_ca = SIN256[(p->tilt + 64) & 255];
    pz_sa = SIN256[p->tilt & 255];
    friend_colours(pal, p->tint);
    for (q = parts; q->t != P_END; q++) {
        if (q->t & F_MIR) draw_part(q, 1);
        draw_part(q, 0);
    }
}
static void draw_friend(uint32_t idx, const pose_t *p)
{
    const friend_t *f = &FRIENDS[idx % N_FRIEND];
    draw_parts(f->parts, f->pal, p);
}

/* the blob (SILLY): round, with a sprout on top */
static const part_t A_BLOB[] = {            /* 0 body 1 darker 2 lighter */
    EM(1, -26, 52, 16, 9),
    LN(1, 0, -50, 4, -70, 4), E(2, 5, -74, 9, 9),
    E(0, 0, 0, 64, 56), E(2, -24, -24, 18, 12),
    EM(CI_BLUSH, -36, 14, 10, 6),
    EYEW(-22, -6, 15, 8, 0, 0), MOUTH(0, 22, 13, 16, 0), END};

