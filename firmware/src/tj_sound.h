/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: the sounds. Every one made here, from sines, saws, noise and a plucked string: no samples.
 *
 *   CRIT   a voice: a source through two resonances (the friends' calls and most of the silly sounds, tj_voices.h)
 *   DRUM   a sine that falls in pitch, a second partial, filtered noise, a click (the band's drums)
 *   MODAL  three sines with their own ratios and decays (the xylophone, the music box, bells, wood)
 *   PLUCK  a plucked string (Karplus-Strong): the harp, the band's bass
 *   NOISE  noise through a filter that glides (a shaker, a snare's rattle)
 *   PAD    held tones: sine and breath, saws (the band's chords, a fanfare)
 *
 * The engines DRUM .. PAD are LUCID TAPE's (PonkFM). Included by toddlerjams.c, after the parameters and queues. */
#pragma once

enum { E_DRUM, E_MODAL, E_PLUCK, E_NOISE, E_PAD, E_CRIT };

typedef struct {
    uint8_t eng, note, lvl;
    int8_t pan;                                 /* -64 .. 63 */
    uint16_t att, dec, sus, rel;                /* attack step, decay to sus, release (Q16 a chunk of 16 frames) */
    uint16_t p[8];                              /* the engine's own */
} snd_t;

#define AT(ms) ((uint16_t)((ms) ? 23778u / ((ms) + !(ms)) : 65535u))
#define DK(ms) ((uint16_t)(65536u - 164234u / (ms)))
#define RT(x100) ((uint16_t)((x100) * 4096u / 100u))
#define LV(pct) ((uint16_t)((pct) * 327u))
#define FH(hz) ((uint16_t)((hz) * 4669u / 1000u))

#define DRUM(n0, n1, glide, r2, a2, nz, nf, nd, clk, dec, lvl, pan) \
    {E_DRUM, n0, lvl, pan, 65535u, dec, 0, DK(40), {n1, glide, r2, a2, nz, nf, nd, clk}}
#define MODAL(n, r2, a2, d2, r3, a3, d3, strike, det, att, dec, lvl, pan) \
    {E_MODAL, n, lvl, pan, att, dec, 0, DK(300), {r2, a2, d2, r3, a3, d3, strike, det}}
#define PLUCK(n, bright, damp, gain, tw, twd, buzz, pick, dec, rel, lvl, pan) \
    {E_PLUCK, n, lvl, pan, 65535u, dec, 0, rel, {bright, damp, gain, tw, twd, buzz, pick, 0}}
#define NOISE(mode, f0, f1, glide, q, crk, lfo, lfod, att, dec, lvl, pan) \
    {E_NOISE, 60, lvl, pan, att, dec, 0, DK(120), {mode, f0, f1, glide, q, crk, lfo, lfod}}
#define PAD(n, wave, det, lp, breath, vib, scoop, att, dec, sus, rel, lvl, pan) \
    {E_PAD, n, lvl, pan, att, dec, sus, rel, {wave, det, lp, breath, vib, 0, scoop, 0}}

/* ---- the instruments and the band */
enum { S_XYLO, S_MUSICBOX, S_BELL, S_HARP, S_BASS, S_KEYS, S_BRASS, S_KICK, S_SNARE, S_SHAKER, S_CLAP, S_WOOD, S_TOM,
       S_CHIME, S_COWBELL, N_SND };
static const snd_t SND[N_SND] = {
    MODAL(0, RT(400), LV(22), DK(70), RT(1000), LV(6), DK(25), LV(16), 0, AT(1), DK(1000), 150, 0),       /* xylophone */
    MODAL(0, RT(299), LV(30), DK(350), RT(540), LV(14), DK(120), LV(8), 0, AT(1), DK(1300), 130, 0),      /* music box */
    MODAL(0, RT(276), LV(40), DK(1500), RT(540), LV(18), DK(700), LV(8), 3, AT(1), DK(2600), 110, 0),    /* bell */
    PLUCK(0, 30000, 30500, 32700, 0, 0, 0, 40, DK(3000), DK(1200), 230, 0),                             /* harp */
    PLUCK(0, 16000, 20000, 32680, 0, 0, 0, 50, DK(1200), DK(250), 255, 0),                              /* bass */
    MODAL(0, RT(200), LV(35), DK(500), RT(300), LV(18), DK(250), LV(12), 0, AT(3), DK(1600), 70, 0),      /* soft keys */
    PAD(0, 1, 300, 9000, 0, 30, 120, AT(25), DK(500), 42000, DK(200), 120, 0),                          /* brass */
    DRUM(50, 33, DK(35), 0, 0, LV(10), FH(1000), DK(20), LV(20), DK(240), 220, 0),                      /* kick */
    DRUM(58, 55, DK(20), RT(180), LV(25), LV(80), FH(3500), DK(150), LV(15), DK(80), 150, 6),           /* snare */
    NOISE(1, FH(4500), FH(4500), 0, 20000, 0, 0, 0, AT(10), DK(80), 120, -18),                          /* shaker */
    NOISE(1, FH(1400), FH(1400), 0, 9000, 0, 0, 0, AT(2), DK(90), 200, 10),                             /* clap */
    MODAL(0, RT(269), LV(35), DK(30), RT(450), LV(10), DK(15), LV(30), 0, AT(0), DK(70), 160, 15),       /* woodblock */
    DRUM(50, 43, DK(80), RT(150), LV(20), LV(10), FH(800), DK(40), LV(10), DK(350), 200, -10),          /* tom */
    MODAL(0, RT(276), LV(30), DK(900), RT(540), LV(10), DK(400), LV(10), 4, AT(1), DK(1800), 90, 0),      /* chime */
    MODAL(0, RT(148), LV(60), DK(300), RT(253), LV(30), DK(150), LV(20), 0, AT(0), DK(400), 90, 20),      /* cowbell */
};

/* ---- a voice's course (the CRIT engine) */
typedef struct { uint16_t t; int16_t c; uint8_t a, f1, f2, nz; } kf_t;   /* ms, cents from the note, level, formants, noise */
typedef struct {
    const kf_t *kf;
    uint8_t nkf, wave, note, q1, q2, f2g;
    uint16_t vibc;
    uint8_t amd, reps, gap4, dry, lp, jit4, lvl, mk, ch1, ch2;   /* mk: a make-up gain, x/16 */
    uint32_t vib_inc, am_inc;
} crit_t;
enum { W_SAW, W_SQR, W_SINE, W_TRI, W_PULSE, W_NOISE };
#include "tj_voices.h"

/* =====================================================================================================================
 * Voices
 * ===================================================================================================================== */
static int32_t sine(uint32_t ph)                /* a full cycle over 2^32 -> -32767..32767 (Dinghy's parabola) */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}
static const uint32_t INC_C9[12] = {            /* MIDI 120..131; lower octaves shift right */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static uint32_t note_inc(uint32_t n) { if (n > 127u) n = 127u; return INC_C9[n % 12u] >> (10u - n / 12u); }
static uint32_t ratio(uint32_t inc, uint32_t r)  /* inc x r (Q12); 0 when it would pass the Nyquist */
{
    uint64_t v = ((uint64_t)inc * r) >> 12;
    return v >= 2147483647u ? 0u : (uint32_t)v;
}
static uint32_t cents_inc(int32_t note, int32_t cents)   /* the step for note + cents */
{
    int32_t semi, c;
    if (cents >= 0) { semi = cents / 100; c = cents - semi * 100; }
    else { semi = -((-cents + 99) / 100); c = cents - semi * 100; }
    note += semi;
    if (note < 0) note = 0;
    if (note > 127) note = 127;
    return (uint32_t)(((uint64_t)note_inc((uint32_t)note) * (32768u + CENT_Q15[c])) >> 15);
}

static uint32_t a_rng = 0x2545F491u;            /* the ISR's dice */
static uint32_t rnd(void) { a_rng ^= a_rng << 13; a_rng ^= a_rng >> 17; a_rng ^= a_rng << 5; return a_rng; }
static int16_t sat16(int32_t x) { return (int16_t)(x > 32767 ? 32767 : x < -32767 ? -32767 : x); }
static int32_t clamp_i(int32_t x, int32_t m) { return x > m ? m : x < -m ? -m : x; }

typedef struct {
    const snd_t *s;
    const crit_t *cr;
    uint8_t stage, src, key, eng, note, seg, rep, reps;
    int8_t pan;
    uint16_t delay, att, dec, sus, rel, w, rate;
    uint32_t env, age, gain;
    int32_t amp, gl, gr;
    uint32_t ph0, ph1, ph2, ph3, inc0, inc1, inc2, inc3, base;
    uint32_t e1, e2, e3, rng, t, cnt;
    int32_t z1, z2, z3, z4, z5;
    uint32_t L;                                 /* PLUCK: the string's length, Q8 samples */
    uint32_t tq, gapq, vph, aph;                /* CRIT: time (ms Q16), a gap, the vibrato's and roughness' phases */
    int32_t shift, fshift, jc, a_prev;          /* CRIT: cents, formant half semitones, this repeat's jitter, level */
} voice_t;
enum { SRC_KEY, SRC_FACE, SRC_BAND, SRC_SONG, SRC_FX };
#define NV 16u
#define NKS 6u                                  /* voices 0..5 can be strings */
#define NCRIT 5u                                /* at most this many voices at once (a toddler presses everything) */
static voice_t vo[NV];
static int16_t ks_mem[NKS][1024];
static uint32_t v_age;
static volatile uint32_t ui_face_amp;           /* the friend's voice now, 0..255 (its mouth) */

static uint32_t env_next(voice_t *v)
{
    uint32_t e = v->env;
    switch (v->stage) {
    case 1:
        e += v->att;
        if (e >= 65535u) { e = 65535u; v->stage = 2; }
        break;
    case 2: e = e > v->sus ? v->sus + (((e - v->sus) * v->dec) >> 16) : v->sus; break;
    case 3: e = (e * v->rel) >> 16; break;
    default: e = 0; break;
    }
    if (v->stage >= 2u && e < 24u && (v->stage == 3u || !v->sus)) { e = 0; v->stage = 0; }
    v->env = e;
    return e;
}

/* ---- the engines: 16 frames into t[] (raw, about +-32767) */
static void eng_drum(voice_t *v, int32_t *t)
{
    const uint16_t *p = v->s->p;
    uint32_t i, inc, inc2;
    int32_t d10, g2 = p[3], gn, f = p[5], low = v->z1, band = v->z2, clk = v->t ? 0 : p[7];
    v->e2 = (v->e2 * p[1]) >> 16;
    d10 = (int32_t)(v->inc0 >> 10) - (int32_t)(v->inc1 >> 10);
    inc = v->inc1 + (uint32_t)(d10 * (int32_t)(v->e2 >> 6));
    inc2 = p[2] ? ratio(inc, p[2]) : 0u;
    v->e3 = (v->e3 * p[6]) >> 16;
    gn = (int32_t)((v->e3 * p[4]) >> 16);
    for (i = 0; i < 16u; i++) {
        int32_t s;
        v->ph0 += inc;
        s = sine(v->ph0);
        if (inc2) { v->ph1 += inc2; s += (sine(v->ph1) * g2) >> 15; }
        if (gn) {
            int32_t n, high;
            v->rng = v->rng * 1664525u + 1013904223u;
            n = (int32_t)v->rng >> 17;
            low += (f * band) >> 15;
            high = clamp_i(n - low - ((band * 20000) >> 15), 60000);
            band = clamp_i(band + ((f * high) >> 15), 50000);
            low = clamp_i(low, 50000);
            s += (band * gn) >> 15;
        }
        if (clk) { v->rng = v->rng * 1664525u + 1013904223u; s += ((((int32_t)v->rng >> 16) * clk) >> 15) * (int32_t)(16u - i) >> 4; }
        t[i] = s;
    }
    v->z1 = low; v->z2 = band;
    v->t++;
}

static void eng_modal(voice_t *v, int32_t *t)
{
    const uint16_t *p = v->s->p;
    uint32_t i, inc0 = v->inc0, inc1 = v->inc1, inc2 = v->inc2, inc3 = v->inc3;
    int32_t g2, g3, gs;
    v->e2 = (v->e2 * p[2]) >> 16;
    v->e3 = (v->e3 * p[5]) >> 16;
    v->e1 = (v->e1 * DK(5)) >> 16;
    g2 = (int32_t)((v->e2 * p[1]) >> 16);
    g3 = (int32_t)((v->e3 * p[4]) >> 16);
    gs = (int32_t)((v->e1 * p[6]) >> 16);
    for (i = 0; i < 16u; i++) {
        int32_t s;
        v->ph0 += inc0;
        s = sine(v->ph0);
        if (inc3) { v->ph3 += inc3; s = (s + sine(v->ph3)) >> 1; }
        if (g2 && inc1) { v->ph1 += inc1; s += (sine(v->ph1) * g2) >> 15; }
        if (g3 && inc2) { v->ph2 += inc2; s += (sine(v->ph2) * g3) >> 15; }
        if (gs) { v->rng = v->rng * 1664525u + 1013904223u; s += (((int32_t)v->rng >> 16) * gs) >> 15; }
        t[i] = s;
    }
}

static void eng_pluck(voice_t *v, int32_t *t)
{
    const uint16_t *p = v->s->p;
    int16_t *b = ks_mem[v - vo];
    uint32_t i, w = v->w, Lc = v->L;
    int32_t lp = v->z1, damp = p[1], gain = p[2];
    if (Lc > (1020u << 8)) Lc = 1020u << 8;
    if (Lc < (4u << 8)) Lc = 4u << 8;
    for (i = 0; i < 16u; i++) {
        uint32_t rp = (w << 8) - Lc, i0 = (rp >> 8) & 1023u, fr = rp & 255u;
        int32_t a = b[i0], c = b[(i0 + 1u) & 1023u], y = a + (((c - a) * (int32_t)fr) >> 8);
        lp += ((y - lp) * damp) >> 15;
        y = (lp * gain) >> 15;
        b[w] = sat16(y);
        w = (w + 1u) & 1023u;
        t[i] = y;
    }
    v->w = (uint16_t)w;
    v->z1 = lp;
}

static void eng_noise(voice_t *v, int32_t *t)
{
    const uint16_t *p = v->s->p;
    uint32_t i, mode = p[0], mk = p[1] < FH(700) ? 2u : p[1] < FH(2000) ? 1u : 0u;
    int32_t f, q = p[4], low = v->z1, band = v->z2;
    v->z3 = (int32_t)p[2] + ((((int32_t)v->z3 - (int32_t)p[2]) * (int32_t)(p[3] >> 1)) >> 15);
    f = v->z3;
    for (i = 0; i < 16u; i++) {
        int32_t n, high, o;
        v->rng = v->rng * 1664525u + 1013904223u;
        n = ((int32_t)v->rng >> 18) * (1 << mk);
        low += (f * band) >> 15;
        high = clamp_i(n - low - ((band * q) >> 15), 60000);
        band = clamp_i(band + ((f * high) >> 15), 40000);
        low = clamp_i(low, 40000);
        o = mode == 0u ? low : mode == 1u ? band : high;
        t[i] = o * 2;
    }
    v->z1 = low; v->z2 = band;
}

static void eng_pad(voice_t *v, int32_t *t)
{
    const uint16_t *p = v->s->p;
    uint32_t i, wave = p[0], inc, inc2;
    int32_t lp = v->z1, k = p[2], br = p[3], m;
    v->ph2 += 8572000u;                         /* vibrato, 5.5 Hz */
    m = (sine(v->ph2) * (int32_t)p[4]) >> 15;
    inc = v->base + (uint32_t)((((int32_t)(v->base >> 8)) * m) >> 8);
    if (p[6]) {                                 /* the scoop: from below */
        v->e3 = (v->e3 * DK(160)) >> 16;
        inc -= (v->base >> 12) * ((p[6] * (v->e3 >> 8)) >> 8);
    }
    inc2 = inc + (inc >> 16) * p[1];
    for (i = 0; i < 16u; i++) {
        int32_t s;
        v->ph0 += inc;
        switch (wave) {
        case 0: s = sine(v->ph0) + ((sine(v->ph0 << 1) * 9000) >> 15); break;
        case 1: v->ph1 += inc2; s = (((int32_t)(v->ph0 >> 16) - 32768) + ((int32_t)(v->ph1 >> 16) - 32768)) >> 1; break;
        default: { uint32_t q = v->ph0 >> 16; s = (int32_t)(q < 32768u ? q : 65535u - q) * 2 - 32767; break; }
        }
        if (br) { v->rng = v->rng * 1664525u + 1013904223u; s += (((int32_t)v->rng >> 16) * br) >> 15; }
        lp += ((s - lp) * k) >> 15;
        t[i] = lp;
    }
    v->z1 = lp;
}

/* ---- CRIT: a creature's voice */
static int32_t wave_at(uint32_t w, uint32_t ph)
{
    switch (w) {
    case W_SAW: return (int32_t)(ph >> 16) - 32768;
    case W_SQR: return ph < 2147483648u ? 20000 : -20000;
    case W_SINE: return sine(ph);
    case W_TRI: { uint32_t q = ph >> 16; return (int32_t)(q < 32768u ? q : 65535u - q) * 2 - 32767; }
    case W_PULSE: return ph < 536870912u ? 28000 : -4000;
    default: return 0;
    }
}
static int32_t svf_coef(int32_t idx_q8)          /* half semitones from MIDI 36 (Q8) -> f, Q15 */
{
    int32_t i = idx_q8 >> 8, fr = idx_q8 & 255;
    if (i < 0) return SVF_F[0];
    if (i >= 165) return SVF_F[165];
    return SVF_F[i] + (((SVF_F[i + 1] - SVF_F[i]) * fr) >> 8);
}
#define CHUNK_MS_Q16 23777u                     /* 16 frames at 44.1 kHz, in ms Q16 */

static void crit_rep_start(voice_t *v)
{
    const crit_t *c = v->cr;
    v->tq = 0;
    v->seg = 0;
    v->jc = c->jit4 ? (int32_t)(rnd() % (uint32_t)(c->jit4 * 8u + 1u)) - (int32_t)c->jit4 * 4 : 0;
}

static void eng_crit(voice_t *v, int32_t *t)
{
    const crit_t *c = v->cr;
    const kf_t *k = c->kf, *k0, *k1;
    uint32_t i, ms, seg = v->seg, step = (CHUNK_MS_Q16 * v->rate) >> 8, wv = c->wave, byp, inc, inc1 = 0, inc2 = 0, nch = 0;
    int32_t fr, span, p, a, f1, f2, nz, q1 = c->q1 << 7, q2 = c->q2 << 7, c1, c2, g2 = c->f2g, cents, am = 256;
    int32_t mk = c->mk, lpc, dry = c->dry, a0, da, low1 = v->z1, band1 = v->z2, low2 = v->z3, band2 = v->z4, lpz = v->z5;
    if (v->gapq) {                              /* between two repeats */
        v->gapq = v->gapq > step ? v->gapq - step : 0u;
        for (i = 0; i < 16u; i++) t[i] = 0;
        if (!v->gapq) crit_rep_start(v);
        return;
    }
    ms = v->tq >> 16;
    while (seg + 2u < c->nkf && ms >= k[seg + 1u].t) seg++;
    v->seg = (uint8_t)seg;
    if (ms >= k[c->nkf - 1u].t) {               /* this one is over */
        for (i = 0; i < 16u; i++) t[i] = 0;
        v->a_prev = 0;
        if (++v->rep < v->reps) v->gapq = ((uint32_t)c->gap4 * 4u) << 16 | 1u;
        else v->stage = 0;
        return;
    }
    k0 = &k[seg];
    k1 = &k[seg + 1u];
    span = (int32_t)k1->t - (int32_t)k0->t;
    fr = span > 0 ? (int32_t)((v->tq - ((uint32_t)k0->t << 16)) >> 8) / span : 256;
    if (fr > 256) fr = 256;
    p = k0->c + (((k1->c - k0->c) * fr) >> 8);
    a = k0->a + ((((int32_t)k1->a - (int32_t)k0->a) * fr) >> 8);
    nz = k0->nz + ((((int32_t)k1->nz - (int32_t)k0->nz) * fr) >> 8);
    byp = !k0->f1 && !k1->f1;
    f1 = (k0->f1 ? k0->f1 : k1->f1) << 8;
    f1 += ((((int32_t)(k1->f1 ? k1->f1 : k0->f1) << 8) - f1) * fr) >> 8;
    f2 = (k0->f2 ? k0->f2 : k1->f2) << 8;
    f2 += ((((int32_t)(k1->f2 ? k1->f2 : k0->f2) << 8) - f2) * fr) >> 8;
    v->tq += step;
    cents = p + v->shift + v->jc;
    if (c->vibc) { v->vph += c->vib_inc; cents += (sine(v->vph) * (int32_t)c->vibc) >> 15; }
    if (c->amd) { v->aph += c->am_inc; am = 256 - (((sine(v->aph) + 32767) * (int32_t)c->amd) >> 16); }
    inc = cents_inc(c->note, cents);
    if (c->ch1) { inc1 = cents_inc(c->note, cents + 100 * c->ch1); nch++; }
    if (c->ch2) { inc2 = cents_inc(c->note, cents + 100 * c->ch2); nch++; }
    c1 = svf_coef(f1 + (v->fshift * 256));
    c2 = svf_coef(f2 + (v->fshift * 256));
    lpc = svf_coef(((int32_t)c->lp << 8) + (v->fshift * 256));
    a = (a * am) >> 8;
    a0 = v->a_prev << 8;
    da = ((a << 8) - a0) >> 4;
    v->a_prev = a;
    for (i = 0; i < 16u; i++) {
        int32_t s = 0, y, n;
        if (wv != W_NOISE) {
            v->ph0 += inc;
            s = wave_at(wv, v->ph0);
            if (nch) {
                v->ph1 += inc1; v->ph2 += inc2;
                s += (inc1 ? wave_at(wv, v->ph1) : 0) + (inc2 ? wave_at(wv, v->ph2) : 0);
                s = nch == 1u ? s >> 1 : (s * 10923) >> 15;
            }
        }
        if (nz) {
            v->rng = v->rng * 1664525u + 1013904223u;
            n = (int32_t)v->rng >> 16;
            s = ((s * (256 - nz)) + n * nz) >> 8;
        }
        lpz += ((s - lpz) * lpc) >> 15;
        if (byp) y = dry ? ((s * (255 - dry)) + lpz * dry) >> 8 : s;
        else {
            int32_t in1 = (s * q1) >> 15, in2 = (s * q2) >> 15, h;
            low1 = clamp_i(low1 + ((c1 * band1) >> 15), 65535);
            h = clamp_i(in1 - low1 - ((band1 * q1) >> 15), 65535);
            band1 = clamp_i(band1 + ((c1 * h) >> 15), 65535);
            low2 = clamp_i(low2 + ((c2 * band2) >> 15), 65535);
            h = clamp_i(in2 - low2 - ((band2 * q2) >> 15), 65535);
            band2 = clamp_i(band2 + ((c2 * h) >> 15), 65535);
            y = band1 + ((band2 * g2) >> 8) + ((lpz * dry) >> 8);
        }
        a0 += da;
        t[i] = (((clamp_i(y, 65535) * (a0 >> 8)) >> 8) * mk) >> 4;
    }
    v->z1 = low1; v->z2 = band1; v->z3 = low2; v->z4 = band2; v->z5 = lpz;
}

/* ---- starting a voice */
static voice_t *pick(uint32_t strings, uint32_t crit)
{
    uint32_t i, n = strings ? NKS : NV, best = 0xFFFFFFFFu, pk = 0, nc = 0, oldest = 0xFFFFFFFFu, oi = 0;
    if (crit) {                                 /* a voice: at most NCRIT of them, the oldest gives way */
        for (i = 0; i < NV; i++)
            if (vo[i].stage && vo[i].eng == E_CRIT) { nc++; if (vo[i].age < oldest) { oldest = vo[i].age; oi = i; } }
        if (nc >= NCRIT) return &vo[oi];
    }
    for (i = 0; i < n; i++) {
        const voice_t *v = &vo[i];
        uint32_t score = !v->stage ? 0u : v->stage == 3u ? 1u + (v->env >> 4) : 4096u + (v->age & 0x0FFFFFFFu);
        if (!strings && i < NKS && v->stage == 0u) score = 2u;
        if (score < best) { best = score; pk = i; }
    }
    return &vo[pk];
}

static void voice_init(voice_t *v, const snd_t *s, uint32_t pitch, uint32_t vel, uint32_t src, uint32_t key, int32_t pan,
                       uint32_t delay)
{
    v->stage = 0;
    v->s = s;
    v->eng = s->eng;
    v->note = (uint8_t)pitch;
    v->src = (uint8_t)src;
    v->key = (uint8_t)key;
    v->att = s->att; v->dec = s->dec; v->sus = s->sus; v->rel = s->rel;
    v->delay = (uint16_t)delay;
    v->env = 0; v->amp = 0; v->t = 0; v->cnt = 0;
    v->gain = vel * s->lvl;
    v->ph0 = v->ph1 = v->ph2 = v->ph3 = 0;
    v->z1 = v->z2 = v->z3 = v->z4 = v->z5 = 0;
    v->e1 = v->e2 = v->e3 = 65535u;
    v->rng = rnd() | 1u;
    pan += s->pan;
    if (pan < -64) pan = -64;
    if (pan > 63) pan = 63;
    v->gl = 23170 - pan * 150; v->gr = 23170 + pan * 150;
}

static void voice_start(const snd_t *s, uint32_t pitch, uint32_t vel, uint32_t src, uint32_t key, int32_t pan, uint32_t delay)
{
    voice_t *v = pick(s->eng == E_PLUCK, 0);
    voice_init(v, s, pitch, vel, src, key, pan, delay);
    switch (s->eng) {
    case E_DRUM:
        v->inc0 = note_inc(pitch);
        v->inc1 = note_inc(s->p[0] + (pitch > s->note ? pitch - s->note : 0u));
        break;
    case E_MODAL:
        v->inc0 = note_inc(pitch);
        v->inc1 = s->p[0] ? ratio(v->inc0, s->p[0]) : 0u;
        v->inc2 = s->p[3] ? ratio(v->inc0, s->p[3]) : 0u;
        v->inc3 = s->p[7] ? v->inc0 + (v->inc0 >> 12) * s->p[7] : 0u;
        v->ph3 = rnd();
        break;
    case E_PLUCK: {
        int16_t *b = ks_mem[v - vo];
        uint32_t n = pitch < 29u ? 29u : pitch, j, pk;
        int32_t e = 0, br = s->p[0], amp = 26000 + ((32767 - br) >> 1);
        v->L = 4294967295u / (note_inc(n) >> 8);   /* samples a cycle, Q8 (2^32 / inc x 256; no 64-bit division) */
        v->w = 0;
        for (j = 0; j < 1024u; j++) { e += ((((int32_t)rnd() >> 16) - e) * br) >> 15; b[j] = sat16((e * amp) >> 15); }
        pk = ((v->L >> 8) * s->p[6]) >> 8;
        if (pk > 1u && pk < 1000u)
            for (j = 1023u; j >= pk; j--) b[j] = sat16(b[j] - b[j - pk]);
        break;
    }
    case E_NOISE:
        v->z3 = s->p[1];
        break;
    default:                                    /* E_PAD */
        v->base = note_inc(pitch);
        v->ph1 = rnd();
        break;
    }
    v->age = ++v_age;
    v->stage = 1;
}

static const snd_t CRIT_SND = {E_CRIT, 60, 255, 0, 65535u, 65535u, 65535u, DK(25), {0, 0, 0, 0, 0, 0, 0, 0}};
/* a creature's voice: shift (cents) moves its pitch, fshift (half semitones) its size, rate (Q8) its speed */
static void crit_start(uint32_t idx, int32_t shift, int32_t fshift, uint32_t rate, uint32_t vel, uint32_t src, uint32_t key,
                       int32_t pan, uint32_t once)
{
    const crit_t *c = &VOICES[idx % N_VOICE];
    voice_t *v = pick(0, 1);
    voice_init(v, &CRIT_SND, c->note, vel, src, key, pan, 0);
    v->cr = c;
    v->gain = vel * c->lvl;
    v->shift = shift;
    v->fshift = fshift;
    v->rate = (uint16_t)rate;
    v->rep = 0;
    v->reps = once ? 1u : c->reps;
    v->gapq = 0;
    v->a_prev = 0;
    v->vph = 3221225472u;
    v->aph = 0;
    crit_rep_start(v);
    v->age = ++v_age;
    v->stage = 2;
    v->env = 65535u;
}

static int32_t tmp16[16];
static void voice_chunk(voice_t *v, int32_t *L, int32_t *R)
{
    uint32_t i, e0, e1;
    int32_t a, end, st;
    if (v->delay) { if (v->delay > 16u) { v->delay -= 16u; return; } v->delay = 0; }
    e0 = v->env;
    e1 = env_next(v);
    a = (int32_t)((e0 * v->gain) >> 16);
    end = (int32_t)((e1 * v->gain) >> 16);
    st = (end - a) >> 4;
    switch (v->eng) {
    case E_DRUM: eng_drum(v, tmp16); break;
    case E_MODAL: eng_modal(v, tmp16); break;
    case E_PLUCK: eng_pluck(v, tmp16); break;
    case E_NOISE: eng_noise(v, tmp16); break;
    case E_CRIT: eng_crit(v, tmp16); break;
    default: eng_pad(v, tmp16); break;
    }
    for (i = 0; i < 16u; i++) {
        int32_t s, x = tmp16[i];
        a += st;
        x = x > 65535 ? 65535 : x < -65535 ? -65535 : x;
        s = (x * a) >> 15;
        L[i] += (s * v->gl) >> 15;
        R[i] += (s * v->gr) >> 15;
    }
    v->amp = end;
}
