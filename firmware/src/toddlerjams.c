/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: a music toy for very small hands, for the M-VAVE FM-1.
 *
 * Every key does something happy, nothing is a menu, nothing flashes, and the sound never gets louder than the
 * ceiling a grown-up sets. Three games:
 *
 *   ANIMALS   the white keys are 16 friends (farm, backyard, pond, forest): each pops up, says its name and its
 *             sound; the black keys are their babies
 *   RAINBOW   a rainbow xylophone: every key a colour and a note of C major, and a smiling shape (RED CIRCLE ...)
 *   SILLY     boings, pops, bubbles, whistles, honks, squeaks ..., and a blob that does them all
 *
 *   SEL               the next game (a grown-up can lock it)
 *   OCT- OCT+         BIG and LITTLE (bigger and lower, or smaller and squeakier)
 *   PLAY              a band to jam with          SEQ    a sing-along (Old MacDonald, Twinkle Twinkle, Pop Goes the Weasel)
 *   REC  TA-DA        FX  bubbles      LFO  stars       ENV  a rainbow     ARP  peekaboo     SAVE  day / night
 *   EDIT hearts (held 2 s: how to play)          GLO  yay! (held 2 s: the grown-ups' page)
 *   HOME              quiet: the music stops
 *   any knob          spins: through the friends, up and down the xylophone, a ratchet for the blob
 *
 * Built on Dinghy (zvenson), on Felucca (Leo Kuroshita, Hügelton Instruments) and SLOOP (isod89).
 * Integers only (no FPU), no 64-bit division. tests/host.c runs this file on a computer. */
#include <stdint.h>
#ifndef APP_NAME
#define APP_NAME "TODDLER JAMS"
#endif
#define STORE_MAGIC 0x4A4D444Au                 /* "JDMJ": our settings, never another firmware's */
#define CV_MAX (240u * 60u)                     /* a strip of the screen; the picture goes out in four */
#define LCD_MIRROR 1
#include "platform.c"

#define POOL __attribute__((section(".pool")))

/* =====================================================================================================================
 * Parameters (the main loop writes, the audio ISR reads) and the queues between them
 * ===================================================================================================================== */
static volatile uint8_t g_loud = 1, g_speed = 1;
static volatile int8_t g_oct;

#define EVQ 64u
static volatile uint32_t evq[EVQ], evq_w, evq_r;
static void post(uint32_t type, uint32_t a, uint32_t b)
{
    uint32_t w = evq_w;
    if (w - evq_r >= EVQ) return;
    evq[w % EVQ] = type << 16 | (a & 255u) << 8 | (b & 255u);
    evq_w = w + 1u;
}
#define VISQ 32u
static volatile uint32_t visq[VISQ], visq_w;
static void vis_push(uint32_t kind, uint32_t a, uint32_t b)
{
    uint32_t w = visq_w;
    visq[w % VISQ] = kind << 16 | (a & 255u) << 8 | (b & 255u);
    visq_w = w + 1u;
}

#include "tj_tables.h"
#include "tj_font.h"
#include "tj_gfx.h"
#include "tj_sound.h"
#include "tj_music.h"
#include "kit_mirror.h"
#include "tj_art.h"
#include "tj_scene.h"

/* =====================================================================================================================
 * Settings
 * ===================================================================================================================== */
enum { G_ANIMALS, G_RAINBOW, G_SILLY, N_GAME };
static const char *const GAME_NAME[N_GAME] = {"ANIMALS", "RAINBOW", "SILLY"};
#define SET_VER 1u
static struct { uint8_t ver, game, loud, lock, speed, nap, night, size; } set;
static void set_defaults(void) { set.ver = SET_VER; set.game = 0; set.loud = 1; set.lock = 0; set.speed = 1; set.nap = 1; set.night = 0; set.size = 1; }
static void set_check(void)
{
    if (set.game >= N_GAME) set.game = 0;
    if (set.loud > 2u) set.loud = 1;
    set.lock &= 1u;
    if (set.speed > 2u) set.speed = 1;
    if (set.nap > 2u) set.nap = 1;
    set.night &= 1u;
    if (set.size > 2u) set.size = 1;
}
static void set_apply(void) { g_loud = set.loud; g_speed = set.speed; g_oct = (int8_t)((int32_t)set.size - 1); }
static const char *const LOUD_NAME[3] = {"SOFT", "MEDIUM", "LOUD"};
static const char *const SPEED_NAME[3] = {"SLOW", "MEDIUM", "FAST"};
static const char *const NAP_NAME[3] = {"2 MIN", "5 MIN", "NEVER"};
static const uint32_t NAP_MS[3] = {120000u, 300000u, 0u};

/* =====================================================================================================================
 * The keys: white and black
 * ===================================================================================================================== */
static uint8_t key_white[27], key_idx[27];      /* white or black; its number among its kind */
static void keys_init(void)
{
    uint32_t k, w = 0, b = 0;
    for (k = 0; k < 27u; k++) {                 /* F3 .. G5: F is 5 */
        uint32_t pc = (5u + k) % 12u, black = pc == 1u || pc == 3u || pc == 6u || pc == 8u || pc == 10u;
        key_white[k] = (uint8_t)!black;
        key_idx[k] = (uint8_t)(black ? b++ : w++);
    }
}
static uint32_t rainbow_key(uint32_t note)      /* the key that plays this note now (255: none) */
{
    uint32_t k;
    for (k = 0; k < 27u; k++) if (rainbow_pitch(k, g_oct) == note) return k;
    return 255u;
}

/* =====================================================================================================================
 * What is on the screen, and how it moves
 * ===================================================================================================================== */
static uint32_t now_ms;
#define STAMP() ((now_ms - 1u) | 1u)          /* now, never 0 (and never ahead of now) */
static struct {
    uint32_t friend, baby, shown_t, word_t, blink_at, blink_t, hop_dir;
    int32_t pop, popv, jy, jv, tilt, tiltv;
} fr = {0, 0, 0, 0, 3000, 0, 0, 0, 0, 0, 0, 0, 0};
typedef struct { int16_t x, y, vy, s, sv; uint8_t kind, col, life, key; uint16_t rot; } shp_t;
#define NSHP 8u
static shp_t shp[NSHP];
static uint32_t lit[7], rb_kind, rb_col, rb_t;
static struct {
    int32_t x, vx, y, vy, sx, vsx, sy, vsy, rot, spin, tilt, vtilt;
    uint32_t col, t, react, open_t, frown_t, big_t, shut_t, bounces, hide, sound;
} bl = {0, 0, 0, 0, 256, 0, 256, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t rain_t, curt_t, title_t = 1, pop_t;
static char pop_s[20];
static uint32_t last_input, napping, page, page_t;

static void popup(const char *s) { uint32_t i = 0; while (s[i] && i < 19u) { pop_s[i] = s[i]; i++; } pop_s[i] = 0; pop_t = STAMP(); }

static void friend_show(uint32_t f, uint32_t baby)
{
    fr.friend = f % N_FRIEND;
    fr.baby = baby;
    fr.pop = -120; fr.popv = 30;
    fr.jv = -2300;
    fr.shown_t = fr.word_t = now_ms;
    fr.tiltv += (vr() & 1u) ? 3 : -3;
    burst(PK_HEART, 120, 96, 3, 18);
    if ((vr() & 3u) == 0u) burst(PK_NOTE, 120, 90, 2, 24);
}

static void shape_spawn(uint32_t key)
{
    uint32_t i, best = 0, bl_ = 255;
    for (i = 0; i < NSHP; i++) {
        if (!shp[i].life) { best = i; break; }
        if (shp[i].life < bl_) { bl_ = shp[i].life; best = i; }
    }
    shp[best].key = (uint8_t)key;
    shp[best].kind = (uint8_t)((key / 7u) & 3u);
    shp[best].col = (uint8_t)(key % 7u);
    shp[best].x = (int16_t)((26 + (int32_t)key * 188 / 26) * 16);
    shp[best].y = (int16_t)(132 * 16);
    shp[best].vy = (int16_t)(-8 - (int32_t)(vr() & 7u));
    shp[best].s = 70; shp[best].sv = 46;
    shp[best].life = 80;
    shp[best].rot = (uint16_t)(vr() & 255u);
    lit[key % 7u] = 256;
    rb_kind = shp[best].kind; rb_col = shp[best].col; rb_t = STAMP();
}

/* the blob's reactions */
enum { R_JUMP, R_SQUASH, R_STRETCH, R_SHAKE, R_WOBBLE, R_DASH, R_SPIN, R_DROOP, R_BOUNCE, R_TILT, R_HIC, R_YAWN, R_SHRINK, R_LOOK };
static const uint8_t SILLY_REACT[27] = {R_JUMP, R_SQUASH, R_STRETCH, R_SQUASH, R_SHAKE, R_SQUASH, R_WOBBLE, R_DASH, R_WOBBLE,
                                        R_JUMP, R_LOOK, R_SHAKE, R_JUMP, R_SHRINK, R_SPIN, R_DROOP, R_SQUASH, R_JUMP, R_TILT,
                                        R_WOBBLE, R_SQUASH, R_BOUNCE, R_SHAKE, R_JUMP, R_HIC, R_YAWN, R_JUMP};
static const uint8_t SILLY_PRT[27] = {255, PK_SPARK, PK_NOTE, PK_NOTE, 255, 255, PK_BUBBLE, PK_SPARK, 255, PK_NOTE, PK_STAR, PK_PUFF,
                                      PK_SPARK, PK_SPARK, PK_STAR, 255, 255, PK_SPARK, 255, PK_NOTE, PK_BUBBLE, 255, 255, PK_STAR,
                                      255, 255, PK_STAR};
static const char *const SILLY_WORD[27] = {"BOING!", "POP!", "WHISTLE!", "WHISTLE!", "HONK!", "SQUEAK!", "BUBBLES!", "ZIP!",
                                           "WOBBLE!", "CUCKOO!", "DING DONG!", "CHOO CHOO!", "BEEP BEEP!", "PEW!", "WHEE!",
                                           "WAH WAH!", "BOOM!", "CLAP!", "TICK TOCK!", "KAZOO!", "SPLASH!", "BOUNCE!", "RATTLE!",
                                           "BLING!", "HIC!", "YAWN!", "TA-DA!"};
static void blob_react(uint32_t s)
{
    uint32_t r = SILLY_REACT[s % 27u];
    bl.sound = s % 27u;
    bl.t = now_ms;
    bl.col = (bl.col + 1u + (vr() % 4u)) % 6u;
    bl.open_t = now_ms + 500u;
    bl.frown_t = 0; bl.shut_t = 0; bl.big_t = 0;
    switch (r) {
    case R_JUMP: bl.vy = -2600; bl.vsy += 40; break;
    case R_SQUASH: bl.vsy -= 70; bl.vsx += 50; break;
    case R_STRETCH: bl.vsy += 80; bl.vsx -= 40; break;
    case R_SHAKE: bl.vx = 2200; break;
    case R_WOBBLE: bl.vsx += 60; bl.vsy -= 60; bl.vtilt += 6; break;
    case R_DASH: bl.vx = 4200; break;
    case R_SPIN: bl.spin = 256; bl.vy = -1600; break;
    case R_DROOP: bl.vsy -= 40; bl.frown_t = now_ms + 1800u; break;
    case R_BOUNCE: bl.bounces = 5; bl.vy = -2400; break;
    case R_TILT: bl.vtilt += 10; break;
    case R_HIC: bl.vy = -1400; bl.big_t = now_ms + 300u; break;
    case R_YAWN: bl.vsy += 50; bl.shut_t = now_ms + 1500u; bl.open_t = now_ms + 1500u; break;
    case R_SHRINK: bl.vsx -= 60; bl.vsy -= 60; break;
    default: bl.big_t = now_ms + 900u; bl.vtilt -= 5; break;   /* R_LOOK */
    }
    if (SILLY_PRT[s % 27u] != 255u) burst(SILLY_PRT[s % 27u], 120, 110, SILLY_PRT[s % 27u] == PK_BUBBLE ? 6u : 5u, 30);
    if (s % 27u == 26u) confetti_rain(20);
}

/* springs, a frame at a time (20 a second) */
static void spring(int32_t *x, int32_t *v, int32_t rest, int32_t k, int32_t d)
{
    *v += ((rest - *x) * k >> 8) - (*v * d >> 8);
    *x += *v;
}
static void motion(uint32_t band, uint32_t amp)
{
    uint32_t i;
    /* the friend */
    spring(&fr.pop, &fr.popv, 0, 70, 70);
    fr.jv += 520;
    fr.jy += fr.jv;
    if (fr.jy > 0) { fr.jy = 0; fr.jv = 0; }
    spring(&fr.tilt, &fr.tiltv, 0, 30, 50);
    if (now_ms > fr.blink_at) { fr.blink_t = now_ms; fr.blink_at = now_ms + 2200u + (vr() % 3000u); }
    /* the shapes */
    for (i = 0; i < NSHP; i++) {
        shp_t *s = &shp[i];
        int32_t sv = s->sv, sc = s->s;
        if (!s->life) continue;
        s->life--;
        spring(&sc, &sv, 256, 60, 60);
        s->s = (int16_t)sc; s->sv = (int16_t)sv;
        s->y = (int16_t)(s->y + s->vy);
        s->rot = (uint16_t)(s->rot + 1u);
    }
    for (i = 0; i < 7u; i++) lit[i] = (lit[i] * 7u) >> 3;
    /* the blob */
    spring(&bl.sx, &bl.vsx, 256, 50, 36);
    spring(&bl.sy, &bl.vsy, bl.hide ? 150 : 256, 50, 36);
    spring(&bl.x, &bl.vx, 0, 40, 30);
    spring(&bl.tilt, &bl.vtilt, 0, 30, 40);
    bl.vy += 560;
    bl.y += bl.vy;
    if (bl.y > 0) {
        if (bl.vy > 900) bl.vsy -= bl.vy / 40;  /* lands: squash */
        bl.y = 0; bl.vy = 0;
        if (bl.bounces) { bl.bounces--; bl.vy = -(int32_t)(bl.bounces * 520u); }
    }
    if (bl.spin > 0) bl.spin -= 24;
    if (bl.spin < 0) bl.spin = 0;
    (void)band; (void)amp;
    prt_step();
}

/* =====================================================================================================================
 * Drawing a frame (a strip at a time)
 * ===================================================================================================================== */
static char name_buf[24];
static const char *friend_name(void)
{
    char *p = name_buf;
    const char *s = FRIENDS[fr.friend].name;
    if (fr.baby) { const char *b = "BABY "; while (*b) *p++ = *b++; }
    while (*s) *p++ = *s++;
    *p = 0;
    return name_buf;
}

static void draw_animals(uint32_t amp, uint32_t idle)
{
    pose_t p;
    int32_t k = 256 + fr.pop, sz = set.size == 0u ? 300 : set.size == 2u ? 205 : 256;
    uint32_t talking = amp > 24u, sleepy = idle > 25000u;
    if (fr.baby) sz = (sz * 185) >> 8;
    place(FRIENDS[fr.friend].hab);
    if (rain_t) rainbow_arc(120, 190, 150, now_ms - rain_t < 900u ? ((now_ms - rain_t) * 256u) / 900u : now_ms - rain_t > 7000u ? 0u : 256u);
    fill_ell(Q(120), Q(194), (60 * sz * k) >> 8, Q(9), dark(FRIENDS[fr.friend].hab == H_POND ? 0x3A8AC0u : 0x5A9E48u));
    p.cx = Q(120); p.cy = Q(fr.baby ? 136 : 122) + ((fr.jy * sz) >> 8) + (fr.baby ? 0 : (256 - sz) * 20);
    p.s = (sz * k) >> 8;
    p.sx = 256 + (fr.pop > 0 ? fr.pop / 3 : 0);
    p.sy = 256 - (fr.pop > 0 ? fr.pop / 3 : 0) + ((wave8(frame_n * 5u) * 3) >> 15);
    p.tilt = fr.tilt + (talking ? wave8(frame_n * 24u) >> 13 : 0);
    p.wig = talking ? wave8(frame_n * 40u) >> 12 : (frame_n % 90u < 6u ? wave8(frame_n * 64u) >> 12 : 0);
    p.wag = wave8(frame_n * (talking ? 48u : 16u)) >> 11;
    p.blink = sleepy ? 20u : now_ms - fr.blink_t < 130u ? 40u : 256u;
    p.open = amp * 3u > 256u ? 256u : amp * 3u;
    p.happy = talking || (curt_t && now_ms - curt_t > 900u && now_ms - curt_t < 2000u);
    p.lookx = wave8(frame_n * 2u) >> 6;
    p.tint = (uint32_t)(nt * 13) >> 8;
    p.pivot = 50; p.frown = 0; p.eye_k = 256;
    draw_friend(fr.friend, &p);
    prt_draw();
    if (now_ms - fr.word_t < 1600u && !sleepy) {
        uint32_t t = now_ms - fr.word_t;
        word_bubble(120, 6, FRIENDS[fr.friend].word, t < 150u ? (int32_t)(t * 256u / 150u) + 40 : 256);
    }
    label(202, friend_name(), C8(0xFFFFFFu));
}

static void draw_rainbow(void)
{
    uint32_t i;
    sky(240, 0xA8DDF8u, 0xFFF0F6u);
    sun_moon();
    clouds(34);
    if (rain_t) rainbow_arc(120, 190, 150, now_ms - rain_t < 900u ? ((now_ms - rain_t) * 256u) / 900u : now_ms - rain_t > 7000u ? 0u : 256u);
    xylophone(lit, 180);
    for (i = 0; i < NSHP; i++) {
        const shp_t *s = &shp[i];
        int32_t r;
        if (!s->life) continue;
        r = (34 + (int32_t)(s->kind == 2u) * 4) * 256;
        r = (r * s->s) >> 8;
        if (s->life < 10u) r = (r * (int32_t)s->life) / 10;
        if (set.size == 0u) r = (r * 5) >> 2;
        if (set.size == 2u) r = (r * 3) >> 2;
        shape_draw(s->kind, (int32_t)s->x * 16, (int32_t)s->y * 16, r, mix888(RAINBOW_C[s->col], 0x1A2250u, nt / 4), s->life > 60u, s->rot);
    }
    prt_draw();
    if (rb_t && now_ms - rb_t < 1800u) {
        static char s[24];
        char *p = s;
        const char *a = COLOUR_NAME[rb_col % 7u], *b = SHAPE_NAME[rb_kind & 3u];
        while (*a) *p++ = *a++;
        *p++ = ' ';
        while (*b) *p++ = *b++;
        *p = 0;
        tj_text_c(120, 8, tj_text_w(&TJF_L, s) <= 232 ? &TJF_L : &TJF_M, s, C8(RAINBOW_C[rb_col % 7u]), C8(0x3A2840u));
    }
}

static void draw_silly(uint32_t amp)
{
    pose_t p;
    static const uint8_t BLOB_C[6][3][3] = {
        {{142, 224, 122}, {104, 186, 90}, {196, 244, 176}}, {{255, 154, 200}, {226, 112, 166}, {255, 204, 228}},
        {{126, 200, 255}, {84, 160, 226}, {190, 228, 255}}, {{255, 200, 87}, {232, 160, 50}, {255, 230, 160}},
        {{183, 156, 255}, {144, 116, 226}, {222, 208, 255}}, {{255, 138, 101}, {226, 102, 70}, {255, 196, 176}}};
    uint8_t pal[8][3];
    uint32_t i, j, t = now_ms - bl.t;
    int32_t sz = set.size == 0u ? 300 : set.size == 2u ? 200 : 256;
    for (i = 0; i < 3u; i++) for (j = 0; j < 3u; j++) pal[i][j] = BLOB_C[bl.col % 6u][i][j];
    playroom();
    if (rain_t) rainbow_arc(120, 176, 150, now_ms - rain_t < 900u ? ((now_ms - rain_t) * 256u) / 900u : now_ms - rain_t > 7000u ? 0u : 256u);
    fill_ell(Q(120), Q(194), (58 * sz * bl.sx) >> 8, Q(8), dn(0x5A9AD0u, 0x203A60u));
    p.cx = Q(120) + bl.x; p.cy = Q(128) + bl.y + (256 - sz) * 30 + ((256 - bl.sy) * 56 * sz >> 8);
    p.s = sz; p.sx = bl.sx; p.sy = bl.sy;
    p.tilt = bl.tilt + (256 - bl.spin) * (bl.spin > 0);
    p.wig = 0; p.wag = 0;
    p.blink = (bl.shut_t && now_ms < bl.shut_t) ? 30u : (frame_n % 70u) < 2u ? 40u : 256u;
    p.open = now_ms < bl.open_t ? (amp * 3u > 256u ? 256u : amp * 3u) : 0u;
    p.happy = (curt_t && now_ms - curt_t > 900u && now_ms - curt_t < 2000u) || (t < 400u && SILLY_REACT[bl.sound] == R_JUMP);
    p.lookx = bl.big_t && now_ms < bl.big_t ? 0 : wave8(frame_n * 3u) >> 6;
    p.tint = (uint32_t)(nt * 10) >> 8;
    p.pivot = bl.spin ? 0 : 50;
    p.frown = bl.frown_t && now_ms < bl.frown_t;
    p.eye_k = bl.big_t && now_ms < bl.big_t ? 340 : 256;
    draw_parts(A_BLOB, (const uint8_t (*)[3])pal, &p);
    prt_draw();
    if (t < 1500u && bl.t) label(202, SILLY_WORD[bl.sound], C8(0xFFFFFFu));
}

static void draw_page(void)
{
    char s[44], *q;
    veil();
    if (page == 1u) {
        static const char *const H[] = {"KEYS  FRIENDS, NOTES, SILLY", "SEL   THE NEXT GAME", "OCT- OCT+  BIG / LITTLE",
                                        "PLAY  BAND    SEQ  A SONG", "REC   TA-DA   FX  BUBBLES", "LFO   STARS   ENV RAINBOW",
                                        "ARP PEEKABOO  SAVE NIGHT", "EDIT  HEARTS  GLO  YAY!", "HOME  QUIET, MUSIC STOPS",
                                        "KNOBS SPIN THROUGH THINGS", "HOLD GLO: GROWN-UPS PAGE"};
        uint32_t i;
        tj_text_c(120, 4, &TJF_M, "HOW TO PLAY", C8(0xFFD43Bu), C8(0x3A2840u));
        for (i = 0; i < 11u; i++) cv_text(6, 38 + (int32_t)i * 17, &FONT_S, H[i], RGB(235, 235, 245));
        cv_text(6, 226, &FONT_S, "ANY KEY: BACK TO PLAY", RGB(160, 200, 255));
        return;
    }
    tj_text_c(120, 4, &TJF_M, "GROWN-UPS", C8(0xFFD43Bu), C8(0x3A2840u));
    q = s; { const char *a = "K1 LOUDEST    "; while (*a) *q++ = *a++; } { const char *a = LOUD_NAME[set.loud]; while (*a) *q++ = *a++; } *q = 0;
    cv_text(10, 44, &FONT_S, s, RGB(240, 240, 250));
    cv_text(10, 66, &FONT_S, set.lock ? "K2 GAME (SEL)  LOCKED" : "K2 GAME (SEL)  FREE", RGB(240, 240, 250));
    q = s; { const char *a = "K3 BAND SPEED  "; while (*a) *q++ = *a++; } { const char *a = SPEED_NAME[set.speed]; while (*a) *q++ = *a++; } *q = 0;
    cv_text(10, 88, &FONT_S, s, RGB(240, 240, 250));
    q = s; { const char *a = "K4 NAP AFTER   "; while (*a) *q++ = *a++; } { const char *a = NAP_NAME[set.nap]; while (*a) *q++ = *a++; } *q = 0;
    cv_text(10, 110, &FONT_S, s, RGB(240, 240, 250));
    cv_text(10, 140, &FONT_S, "MASTER IS THE VOLUME,", RGB(190, 190, 210));
    cv_text(10, 157, &FONT_S, "NEVER PAST 'LOUDEST'", RGB(190, 190, 210));
    cv_text(10, 186, &FONT_S, "HOLD EDIT: HOW TO PLAY", RGB(190, 190, 210));
    cv_text(10, 206, &FONT_S, "ANY KEY: BACK TO PLAY", RGB(160, 200, 255));
    q = s; { const char *a = "TODDLER JAMS v"; while (*a) *q++ = *a++; } { const char *a = APP_VER; while (*a) *q++ = *a++; } *q = 0;
    cv_text(10, 224, &FONT_S, s, RGB(130, 130, 160));
}

static void draw_nap(void)
{
    int32_t save = nt;
    nt = 256;
    if (set.game == G_ANIMALS) {
        pose_t p = {Q(120), Q(122), 256, 256, 256, 0, 0, 0, 20, 0, 0, 0, 13, 50, 0, 256};
        place(FRIENDS[fr.friend].hab);
        draw_friend(fr.friend, &p);
    } else {
        sky(240, 0x0E1538u, 0x2A3470u);
        sun_moon();
    }
    tj_text(168, 70, &TJF_M, "Z", C8(0xFFFFFFu), C8(0x3A3260u));
    tj_text(186, 50, &TJF_L, "Z", C8(0xFFFFFFu), C8(0x3A3260u));
    label(202, "NIGHT NIGHT", C8(0xD8D8FFu));
    nt = save;
}

static void render(uint32_t amp, uint32_t idle)
{
    uint32_t s;
    for (s = 0; s < 4u; s++) {
        cv_begin(240, 60, C_BLACK);
        g_y0 = (int32_t)s * 60;
        g_y1 = g_y0 + 60;
        cv_oy = -g_y0;
        if (napping) draw_nap();
        else {
            if (set.game == G_ANIMALS) draw_animals(amp, idle);
            else if (set.game == G_RAINBOW) draw_rainbow();
            else draw_silly(amp);
            if (curt_t) {
                uint32_t t = now_ms - curt_t;
                int32_t c = t < 400u ? (int32_t)(t * 256u / 400u) : t < 900u ? 256 : t < 1300u ? (int32_t)((1300u - t) * 256u / 400u) : 0;
                curtains(c);
                if (t > 900u && t < 2300u) tj_text_c(120, 70, &TJF_L, "PEEKABOO!", C8(0xFFD43Bu), C8(0x3A2840u));
            }
            if (title_t) {
                tj_text_c(120, 70, &TJF_L, "TODDLER", C8(0xFFD43Bu), C8(0x3A2840u));
                tj_text_c(120, 108, &TJF_L, "JAMS", C8(0xFF7EB6u), C8(0x3A2840u));
            } else if (pop_t && now_ms - pop_t < 1400u) {
                uint32_t t = now_ms - pop_t;
                int32_t y = t < 160u ? 130 + (int32_t)t / 8 : 150;
                tj_text_c(120, y, &TJF_L, pop_s, C8(0xFFFFFFu), C8(0x3A2840u));
            }
            if (page) draw_page();
        }
        cv_oy = 0;
        cv_blit(0, s * 60u);
    }
}

/* =====================================================================================================================
 * The main loop
 * ===================================================================================================================== */
static void game_set(uint32_t g)
{
    set.game = (uint8_t)(g % N_GAME);
    post(EV_SONG, 255, 0);
    popup(GAME_NAME[set.game]);
    post(EV_SURPRISE, SP_HEARTS, 0);
    bl.hide = 0;
}

static void press_key(uint32_t k)
{
    if (set.game == G_ANIMALS) {
        uint32_t w = key_white[k] ? key_idx[k] : key_idx[k - 1u], baby = !key_white[k];
        post(EV_FRIEND, w | baby << 7, set.size);
        friend_show(w, baby);
    } else if (set.game == G_RAINBOW) {
        post(EV_RAINBOW, k, set.night);
        shape_spawn(k);
    } else {
        uint32_t s = key_white[k] ? key_idx[k] : 16u + key_idx[k];
        post(EV_SILLY, s, set.size);
        blob_react(s);
    }
}

static void again_at_size(void)                 /* BIG / LITTLE: hear it at once */
{
    if (set.game == G_ANIMALS) { post(EV_FRIEND, fr.friend | fr.baby << 7, set.size); friend_show(fr.friend, fr.baby); }
    else if (set.game == G_RAINBOW) { post(EV_RAINBOW, 7, set.night); shape_spawn(7); }
    else { post(EV_SILLY, bl.sound, set.size); blob_react(bl.sound); }
}

static void app_main(void)
{
    uint32_t prev = 0, k, dirty = 0, t_change = 0, last_frame = 0, vis_r = 0, hold_t[14] = {0}, held_fired = 0;
    uint32_t spin_t = 0, spin_wait = 0, nt_target;
    int32_t spin_pos = 7;
    keys_init();
    set_defaults();
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) set_defaults();
    set_check();
    set_apply();
    nt = set.night ? 256 : 0;
    nt_target = (uint32_t)nt;
    now_ms = fm1_ms;
    last_input = now_ms;
    title_t = STAMP();
    fr.friend = 0;
    friend_show(0, 0);
    fr.word_t = now_ms - 100000u;
    for (k = 0; k < NPRT; k++) prt[k].life = 0;
    lcd_fill(0, 0, 240, 240, C_BLACK);

    for (;;) {
        uint32_t keys, down, edges, rel, b, input = 0, amp;
        int32_t e = 0, ee;
        if (mirror_poll()) last_frame = fm1_ms - 1000u;
        platform_poll();
        now_ms = fm1_ms;

        /* the keys */
        keys = fm1_in.notes;
        edges = fm1_input_note_edges();
        down = (keys & ~prev) | (edges & ~prev);
        prev = keys;
        for (k = 0; k < 27u; k++)
            if (down >> k & 1u) {
                input = 1;
                if (page) page = 0;
                if (!napping) press_key(k);
            }

        /* the buttons: a tap does its thing; EDIT and GLO held 2 s open a page instead */
        b = fm1_input_edges(&rel);
        if (b || rel) input = 1;
        for (k = 0; k < 14u; k++) if (b >> k & 1u) hold_t[k] = STAMP();
        if (!napping) {
            if ((fm1_in.buttons >> BTN_EDIT & 1u) && hold_t[BTN_EDIT] && now_ms - hold_t[BTN_EDIT] > 2000u && !(held_fired & 1u << BTN_EDIT)) {
                held_fired |= 1u << BTN_EDIT; page = 1; page_t = now_ms;
            }
            if ((fm1_in.buttons >> BTN_GLO & 1u) && hold_t[BTN_GLO] && now_ms - hold_t[BTN_GLO] > 2000u && !(held_fired & 1u << BTN_GLO)) {
                held_fired |= 1u << BTN_GLO; page = 2; page_t = now_ms;
            }
            if (rel & (1u << BTN_EDIT)) { if (!(held_fired & 1u << BTN_EDIT)) { post(EV_SURPRISE, SP_HEARTS, 0); burst(PK_HEART, 120, 200, 8, 40); } held_fired &= ~(1u << BTN_EDIT); }
            if (rel & (1u << BTN_GLO)) {
                if (!(held_fired & 1u << BTN_GLO)) { post(EV_SURPRISE, SP_CLAPS, 0); popup("YAY!"); confetti_rain(18); }
                held_fired &= ~(1u << BTN_GLO);
            }
            if (b & ~(1u << BTN_EDIT | 1u << BTN_GLO)) page = 0;
            if (b & (1u << BTN_SEL)) {
                if (set.lock) post(EV_TICK, S_WOOD, 72);
                else { game_set(set.game + 1u); dirty = 1; t_change = now_ms; }
            }
            if (b & (1u << BTN_OCT_DOWN)) {
                if (set.size > 0u) set.size--;
                set_apply(); popup(set.size == 0u ? "BIG!" : "MEDIUM"); again_at_size(); dirty = 1; t_change = now_ms;
            }
            if (b & (1u << BTN_OCT_UP)) {
                if (set.size < 2u) set.size++;
                set_apply(); popup(set.size == 2u ? "LITTLE!" : "MEDIUM"); again_at_size(); dirty = 1; t_change = now_ms;
            }
            if (b & (1u << BTN_PLAY)) { post(EV_BAND, !ui_band_on, set.speed); if (ui_song_on) post(EV_SONG, 255, 0); }
            if (b & (1u << BTN_SEQ)) {
                if (ui_song_on) { post(EV_SONG, 255, 0); bl.hide = 0; }
                else {
                    static const uint8_t SONG_OF[N_GAME] = {0, 1, 2};
                    if (ui_band_on) post(EV_BAND, 0, 0);
                    post(EV_SONG, SONG_OF[set.game], 0);
                    popup(set.game == G_ANIMALS ? "OLD MACDONALD" : set.game == G_RAINBOW ? "TWINKLE" : "POP!");
                    if (set.game == G_SILLY) bl.hide = 1;
                }
            }
            if (b & (1u << BTN_REC)) post(EV_SURPRISE, SP_TADA, 0);
            if (b & (1u << BTN_FX)) {
                uint32_t i;
                post(EV_SURPRISE, SP_BUBBLES, 0);
                for (i = 0; i < 14u; i++) spawn(PK_BUBBLE, 10 + (int32_t)(vr() % 220u), 246 + (int32_t)(vr() % 90u), 0, -34 - (int32_t)(vr() % 20u), 0, 120, 7u + (vr() % 9u));
            }
            if (b & (1u << BTN_LFO)) {
                uint32_t i;
                post(EV_SURPRISE, SP_STARS, 0);
                for (i = 0; i < 10u; i++) spawn(PK_STAR, 14 + (int32_t)(vr() % 212u), 14 + (int32_t)(vr() % 120u), 0, 0, 0, 60u + (vr() & 31u), 6u + (vr() % 7u));
            }
            if (b & (1u << BTN_ENV)) { post(EV_SURPRISE, SP_RAINBOW, 0); rain_t = STAMP(); }
            if (b & (1u << BTN_ARP)) { post(EV_SURPRISE, SP_PEEKABOO, 0); curt_t = STAMP(); }
            if (b & (1u << BTN_SAVE)) {
                set.night ^= 1u;
                post(EV_SURPRISE, set.night ? SP_NIGHT : SP_DAY, 0);
                popup(set.night ? "GOOD NIGHT" : "GOOD MORNING");
                dirty = 1; t_change = now_ms;
            }
            if (b & (1u << BTN_HOME)) { post(EV_CALM, 0, 0); popup("SHHH..."); rain_t = 0; curt_t = 0; bl.hide = 0; for (k = 0; k < NPRT; k++) prt[k].life = 0; }
        }

        /* the knobs: in the grown-ups' page they set things; otherwise all of them spin */
        for (k = 0; k < 7u; k++) {
            ee = fm1_enc_take(k);
            if (!ee) continue;
            input = 1;
            if (page == 2u && k >= ENC_KNOB1 && k <= ENC_KNOB4) {
                int32_t c;
                page_t = now_ms;
                if (k == ENC_KNOB1) { c = (int32_t)set.loud + (ee > 0 ? 1 : -1); set.loud = (uint8_t)(c < 0 ? 0 : c > 2 ? 2 : c); }
                if (k == ENC_KNOB2) set.lock = ee > 0;
                if (k == ENC_KNOB3) { c = (int32_t)set.speed + (ee > 0 ? 1 : -1); set.speed = (uint8_t)(c < 0 ? 0 : c > 2 ? 2 : c); }
                if (k == ENC_KNOB4) { c = (int32_t)set.nap + (ee > 0 ? 1 : -1); set.nap = (uint8_t)(c < 0 ? 0 : c > 2 ? 2 : c); }
                set_apply(); dirty = 1; t_change = now_ms;
                continue;
            }
            e += ee;
        }
        if (e && !napping) {
            if (page) page = 0;
            if (set.game == G_ANIMALS) {
                fr.friend = (uint32_t)(((int32_t)fr.friend + e % 16 + 16) % 16);
                friend_show(fr.friend, 0);
                fr.word_t = 0;
                post(EV_TICK, S_WOOD, 84);
                spin_t = now_ms; spin_wait = 1;
            } else if (set.game == G_RAINBOW) {
                int32_t st = e > 0 ? 1 : -1, n = e > 0 ? e : -e;
                while (n--) {
                    spin_pos += st;
                    if (spin_pos < 0) spin_pos = 0;
                    if (spin_pos > 26) spin_pos = 26;
                    post(EV_RAINBOW, (uint32_t)spin_pos, set.night);
                }
                shape_spawn((uint32_t)spin_pos);
            } else {
                post(EV_TICK, S_WOOD, e > 0 ? 96u : 88u);
                bl.vtilt += e > 0 ? 4 : -4;
                bl.vsx += 10;
            }
        }
        if (spin_wait && now_ms - spin_t > 350u) {   /* the knob rests: the friend says hello */
            spin_wait = 0;
            post(EV_FRIEND, fr.friend, set.size);
            fr.word_t = now_ms;
        }

        if (input) {
            if (napping) { napping = 0; last_frame = 0; }
            last_input = now_ms;
        }
        if (page && now_ms - page_t > 20000u) page = 0;
        if (title_t && (input || now_ms - title_t > 2600u)) title_t = 0;
        if (rain_t && now_ms - rain_t > 7900u) rain_t = 0;
        if (curt_t && now_ms - curt_t > 2400u) curt_t = 0;
        if (!napping && NAP_MS[set.nap] && now_ms - last_input > NAP_MS[set.nap] && !ui_song_on && !ui_band_on) {
            napping = 1;
            post(EV_PANIC, 0, 0);
        }

        /* what the music did */
        while (vis_r != visq_w) {
            uint32_t ev = visq[vis_r % VISQ], kind = ev >> 16, a = ev >> 8 & 255u;
            vis_r = visq_w - vis_r > VISQ ? visq_w - VISQ + 1u : vis_r + 1u;
            switch (kind) {
            case V_BEAT:
                if (set.game == G_ANIMALS) { fr.jv = -900; fr.tiltv += (a & 1u) ? 2 : -2; }
                else if (set.game == G_SILLY) { bl.vsy -= 14; bl.vsx += 10; }
                else { for (k = 0; k < 7u; k++) lit[k] = lit[k] > 60u ? lit[k] : 60u; }
                if (a == 0u && (vr() & 1u)) spawn(PK_NOTE, 14 + (int32_t)(vr() % 30u), 170, 4, -12, CANDY[vr() & 7u], 40, 9);
                break;
            case V_SONGNOTE:
                if (set.game == G_RAINBOW) { uint32_t kk = rainbow_key(a); if (kk < 27u) shape_spawn(kk); }
                else if (set.game == G_ANIMALS) { fr.tiltv += (fr.hop_dir ^= 1u) ? 3 : -3; spawn(PK_NOTE, 40 + (int32_t)(vr() % 160u), 100, 0, -14, CANDY[vr() & 7u], 40, 9); }
                else { bl.vsy += bl.hide ? 6 : -12; spawn(PK_NOTE, 40 + (int32_t)(vr() % 160u), 100, 0, -14, CANDY[vr() & 7u], 40, 9); }
                break;
            case V_CALL: friend_show(fr.friend, fr.baby); break;
            case V_POP: bl.hide = 0; bl.vy = -3400; bl.vsy += 90; popup("POP!"); confetti_rain(22); burst(PK_STAR, 120, 90, 4, 40); break;
            case V_SONGEND: bl.hide = 0; burst(PK_HEART, 120, 150, 6, 40); break;
            case V_TADA: popup("TA-DA!"); confetti_rain(30); burst(PK_STAR, 120, 90, 4, 40); break;
            default: break;
            }
        }

        /* the lights: keys glow, pressed ones shine; a song shows its next key on the rainbow; the fun buttons glow */
        {
            uint32_t sk = set.game == G_RAINBOW && ui_song_on ? rainbow_key(ui_song_key) : 255u;
            static uint32_t beat_seen, beat_t;
            if (ui_beat != beat_seen) { beat_seen = ui_beat; beat_t = now_ms; }
            for (k = 0; k < 27u; k++) {
                fm1_led_key(KEY_LED(k), !napping && ((keys >> k & 1u) || k == sk));
                fm1_led_key_glow(KEY_LED(k), !napping);
            }
            for (k = 0; k < 14u; k++) fm1_led_key_glow(k, !napping);
            fm1_led_key(BTN_PLAY, !napping && ui_band_on && now_ms - beat_t < 120u);
            fm1_led_key(BTN_SEQ, !napping && ui_song_on);
            fm1_led_key(BTN_SAVE, !napping && set.night);
            fm1_led_key(BTN_OCT_DOWN, !napping && set.size == 0u);
            fm1_led_key(BTN_OCT_UP, !napping && set.size == 2u);
            fm1_led_key(BTN_SEL, !napping && page == 0u && now_ms - pop_t < 1400u);
            fm1_led_key(BTN_ARP, !napping && curt_t);
            fm1_led_key(BTN_ENV, !napping && rain_t);
        }

        /* the picture: ~20 frames a second (asleep: one every 2 s) */
        if (now_ms - last_frame >= (napping ? 2000u : 50u)) {
            uint32_t idle = now_ms - last_input;
            last_frame = now_ms;
            frame_n++;
            nt_target = set.night ? 256u : 0u;
            if ((uint32_t)nt < nt_target) nt = nt + 14 > 256 ? 256 : nt + 14;
            if ((uint32_t)nt > nt_target) nt = nt - 14 < 0 ? 0 : nt - 14;
            amp = ui_face_amp;
            motion(ui_band_on, amp);
            if (set.game == G_ANIMALS && idle > 25000u && frame_n % 40u == 0u) spawn(PK_ZZZ, 160, 70, 6, -8, 0, 40, 10);
            render(amp, idle);
        }

        if (dirty && now_ms - t_change > 3000u) {   /* saved when nothing sounds */
            uint32_t v, quiet = 1;
            for (v = 0; v < NV; v++) if (vo[v].stage) quiet = 0;
            if (quiet) { set_check(); settings_save(&set, sizeof set); dirty = 0; }
        }
    }
}
