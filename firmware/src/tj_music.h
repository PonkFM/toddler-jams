/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: playing. The friends, the rainbow notes, the silly sounds, the band, the sing-alongs, the button
 * surprises; then a little room and a ceiling on how loud it can get. The audio interrupt.
 *
 *   the band       kick, shaker, a soft clap, a plucked bass and soft keys on C G Am F: anything on the rainbow fits
 *   sing-alongs    OLD MACDONALD (the friend she pressed last sings in it), TWINKLE TWINKLE, POP GOES THE WEASEL
 *                  (old songs, free for everyone), with their own bass; the band rests meanwhile
 *   the ceiling    a limiter: whatever she presses at once, the sound stays under SOFT, MEDIUM or LOUD */
#pragma once

/* ---- what the main loop tells the interrupt (post) and the interrupt tells the screen (vis_push) */
enum { EV_FRIEND = 1, EV_RAINBOW, EV_SILLY, EV_SURPRISE, EV_BAND, EV_SONG, EV_TICK, EV_CALM, EV_PANIC };
enum { SP_TADA, SP_BUBBLES, SP_STARS, SP_RAINBOW, SP_PEEKABOO, SP_NIGHT, SP_DAY, SP_HEARTS, SP_CLAPS };
enum { V_BEAT = 1, V_SONGNOTE, V_CALL, V_POP, V_SONGEND, V_TADA };

/* size: 0 BIG, 1 as she is, 2 LITTLE; baby: smaller still */
static const int16_t SIZE_C[3] = {-450, 0, 500}, SIZE_F[3] = {-5, 0, 6};
static const uint16_t SIZE_R[3] = {220, 256, 300};

static uint32_t rainbow_pitch(uint32_t key, int32_t oct)        /* key k: the k-th step of C major from C3 */
{
    static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11};
    int32_t p = 48 + 12 * oct + 12 * (int32_t)(key / 7u) + MAJ[key % 7u];
    return (uint32_t)(p < 36 ? 36 : p > 108 ? 108 : p);
}

static void friend_call(uint32_t f, uint32_t baby, uint32_t size, uint32_t src, uint32_t once, uint32_t fast)
{
    int32_t sh = SIZE_C[size % 3u] + (baby ? 700 : 0), fs = SIZE_F[size % 3u] + (baby ? 8 : 0);
    uint32_t rate = SIZE_R[size % 3u] + (baby ? 50u : 0u) + (fast ? 90u : 0u);
    crit_start(VC_FRIEND + f % 16u, sh, fs, rate, 120, src, f, 0, once);
}

/* ---- things to do a little later (the surprises are made of them) */
typedef struct { uint32_t due; uint8_t kind, idx, note, vel; } sched_t;
#define NSCHED 48u
static sched_t sq[NSCHED];
static uint32_t sq_n, isr_t;                    /* isr_t: frames since power-on */
enum { K_SND, K_CRIT, K_VIS };
static void sched(uint32_t ms, uint32_t kind, uint32_t idx, uint32_t note, uint32_t vel)
{
    if (sq_n >= NSCHED) return;
    sq[sq_n].due = isr_t + ms * 441u / 10u;
    sq[sq_n].kind = (uint8_t)kind; sq[sq_n].idx = (uint8_t)idx; sq[sq_n].note = (uint8_t)note; sq[sq_n].vel = (uint8_t)vel;
    sq_n++;
}
static void sched_run(uint32_t now)
{
    uint32_t i = 0;
    while (i < sq_n) {
        if ((int32_t)(now - sq[i].due) >= 0) {
            sched_t s = sq[i];
            sq[i] = sq[--sq_n];
            if (s.kind == K_SND) voice_start(&SND[s.idx % N_SND], s.note, s.vel, SRC_FX, 0, (int32_t)(rnd() & 31u) - 16, 0);
            else if (s.kind == K_CRIT) crit_start(s.idx, (int32_t)s.note * 10 - 1270, 0, 256, s.vel, SRC_FX, 0, 0, 0);
            else vis_push(s.idx, s.note, s.vel);
        } else i++;
    }
}

static void surprise(uint32_t which)
{
    uint32_t i;
    static const uint8_t PENTA[5] = {0, 2, 4, 7, 9};
    switch (which) {
    case SP_TADA:                               /* a drum roll, then TA-DA */
        for (i = 0; i < 18u; i++) sched(i * 55u, K_SND, S_SNARE, 58, (uint8_t)(40u + i * 4u));
        sched(1020, K_SND, S_KICK, 50, 120);
        sched(1020, K_CRIT, VC_SILLY + 26u, 127, 120);
        sched(1000, K_VIS, V_TADA, 0, 0);
        break;
    case SP_BUBBLES:
        crit_start(VC_SILLY + 6u, 0, 0, 256, 110, SRC_FX, 0, 0, 0);
        sched(420, K_CRIT, VC_SILLY + 6u, 147, 100);
        sched(900, K_CRIT, VC_SILLY + 6u, 117, 90);
        break;
    case SP_STARS:                              /* twinkles, high and soft */
        for (i = 0; i < 10u; i++) sched(i * 130u + (rnd() & 31u), K_SND, S_BELL, 84u + 12u * (rnd() & 1u) + PENTA[rnd() % 5u], 70u);
        break;
    case SP_RAINBOW:                            /* a harp, all the way up */
        for (i = 0; i < 15u; i++) sched(i * 55u, K_SND, S_HARP, (uint8_t)rainbow_pitch(7u + i, 1), (uint8_t)(70u + i * 2u));
        break;
    case SP_PEEKABOO:                           /* peek - a - BOO! (and a giggle) */
        sched(250, K_SND, S_XYLO, 79, 90);
        sched(500, K_SND, S_XYLO, 76, 90);
        sched(900, K_SND, S_XYLO, 84, 120);
        sched(920, K_CRIT, VX_GIGGLE, 127, 120);
        break;
    case SP_NIGHT:                              /* a little lullaby */
        sched(0, K_SND, S_MUSICBOX, 79, 90); sched(400, K_SND, S_MUSICBOX, 76, 85); sched(800, K_SND, S_MUSICBOX, 72, 80);
        sched(1400, K_SND, S_MUSICBOX, 74, 70); sched(1800, K_SND, S_MUSICBOX, 72, 75);
        break;
    case SP_DAY:                                /* good morning */
        crit_start(VX_ROOSTER, 0, 0, 256, 110, SRC_FX, 0, 0, 0);
        sched(1500, K_SND, S_XYLO, 72, 90); sched(1600, K_SND, S_XYLO, 76, 90); sched(1700, K_SND, S_XYLO, 79, 90);
        sched(1800, K_SND, S_XYLO, 84, 100);
        break;
    case SP_HEARTS:
        sched(0, K_SND, S_CHIME, 72, 90); sched(70, K_SND, S_CHIME, 76, 85); sched(140, K_SND, S_CHIME, 79, 85);
        sched(210, K_SND, S_CHIME, 84, 90);
        break;
    default:                                    /* SP_CLAPS: clap clap clap, YAY */
        crit_start(VC_SILLY + 17u, 0, 0, 256, 120, SRC_FX, 0, 0, 0);
        sched(650, K_SND, S_BRASS, 72, 90); sched(650, K_SND, S_BRASS, 76, 85); sched(650, K_SND, S_BRASS, 79, 85);
        break;
    }
}

/* ---- the clock: sixteenths for the band and the songs */
static uint32_t clk_acc, clk_per = 6890u << 8, s16, bar16;      /* frames a sixteenth, Q8 */
static volatile uint32_t ui_beat, ui_band_on, ui_song_on, ui_song_key;   /* for the screen and the lights */
static uint32_t band_on, band_bar;
static const uint8_t BAND_BPM[3] = {84, 98, 112};

/* the band: on which sixteenth each plays */
static const uint16_t B_KICK = 1u << 0 | 1u << 8 | 1u << 10, B_CLAP = 1u << 4 | 1u << 12, B_SHAKE = 0x5555u, B_WOOD = 1u << 7 | 1u << 14;
static const uint8_t CHORD_ROOT[4] = {36, 43, 45, 41};          /* C G A F */
static const uint8_t CHORD_NOTES[4][3] = {{60, 64, 67}, {59, 62, 67}, {60, 64, 69}, {60, 65, 69}};

static void band_step(uint32_t s)
{
    uint32_t ch = band_bar & 3u;
    if (B_KICK >> s & 1u) voice_start(&SND[S_KICK], 50, s == 10u ? 70u : 110u, SRC_BAND, 0, 0, 0);
    if (B_CLAP >> s & 1u) voice_start(&SND[S_CLAP], 60, 70, SRC_BAND, 0, 0, 0);
    if (B_SHAKE >> s & 1u) voice_start(&SND[S_SHAKER], 60, (s & 3u) ? 55u : 85u, SRC_BAND, 0, 0, 0);
    if ((B_WOOD >> s & 1u) && (rnd() & 1u)) voice_start(&SND[S_WOOD], 84, 50, SRC_BAND, 0, 30, 0);
    if (s == 0u || s == 6u || s == 10u) voice_start(&SND[S_BASS], CHORD_ROOT[ch] + (s == 6u ? 12u : 0u), s ? 80u : 110u, SRC_BAND, 0, 0, 0);
    if (s == 0u || s == 10u) {
        uint32_t k;
        for (k = 0; k < 3u; k++) voice_start(&SND[S_KEYS], CHORD_NOTES[ch][k], s ? 50u : 70u, SRC_BAND, 0, (int32_t)k * 20 - 20, k * 64u);
    }
}

/* ---- the sing-alongs: (note, sixteenths) pairs; note 0 a rest, 1 the friend sings, 2 POP; then the bass */
#define CALL 1u
#define POPN 2u
static const uint8_t SONG_OLDMAC[] = {
    72, 4, 72, 4, 72, 4, 67, 4, 69, 4, 69, 4, 67, 8, 76, 4, 76, 4, 74, 4, 74, 4, 72, 12, 67, 4,
    72, 4, 72, 4, 72, 4, 67, 4, 69, 4, 69, 4, 67, 8, 76, 4, 76, 4, 74, 4, 74, 4, 72, 12, 67, 2, 67, 2,
    CALL, 4, CALL, 4, 72, 4, 67, 2, 67, 2, CALL, 4, CALL, 4, 72, 4,
    72, 2, 72, 2, CALL, 4, 72, 2, 72, 2, CALL, 4, 72, 2, 72, 2, 72, 2, 72, 2, CALL, 4, CALL, 4,
    72, 4, 72, 4, 72, 4, 67, 4, 69, 4, 69, 4, 67, 8, 76, 4, 76, 4, 74, 4, 74, 4, 72, 16, 0, 0};
static const uint8_t BASS_OLDMAC[] = {
    48, 8, 48, 8, 53, 8, 48, 8, 48, 8, 55, 8, 48, 8, 48, 8,
    48, 8, 48, 8, 53, 8, 48, 8, 48, 8, 55, 8, 48, 8, 48, 8,
    48, 8, 48, 8, 48, 8, 48, 8, 48, 8, 48, 8, 48, 8, 48, 8,
    48, 8, 48, 8, 53, 8, 48, 8, 48, 8, 55, 8, 48, 16, 0, 0};
static const uint8_t SONG_TWINKLE[] = {
    72, 4, 72, 4, 79, 4, 79, 4, 81, 4, 81, 4, 79, 8, 77, 4, 77, 4, 76, 4, 76, 4, 74, 4, 74, 4, 72, 8,
    79, 4, 79, 4, 77, 4, 77, 4, 76, 4, 76, 4, 74, 8, 79, 4, 79, 4, 77, 4, 77, 4, 76, 4, 76, 4, 74, 8,
    72, 4, 72, 4, 79, 4, 79, 4, 81, 4, 81, 4, 79, 8, 77, 4, 77, 4, 76, 4, 76, 4, 74, 4, 74, 4, 72, 16, 0, 0};
static const uint8_t BASS_TWINKLE[] = {
    48, 8, 48, 8, 53, 8, 48, 8, 53, 8, 48, 8, 55, 8, 48, 8,
    48, 8, 53, 8, 48, 8, 55, 8, 48, 8, 53, 8, 48, 8, 55, 8,
    48, 8, 48, 8, 53, 8, 48, 8, 53, 8, 48, 8, 55, 8, 48, 16, 0, 0};
static const uint8_t SONG_WEASEL[] = {
    72, 4, 72, 2, 74, 4, 74, 2, 76, 2, 79, 2, 76, 2, 72, 6, 72, 4, 72, 2, 74, 4, 74, 2, 76, 6, 72, 6,
    72, 4, 72, 2, 74, 4, 74, 2, 76, 2, 79, 2, 76, 2, 72, 6, POPN, 6, 74, 4, 77, 2, 76, 6, 72, 12, 0, 0};
static const uint8_t BASS_WEASEL[] = {
    48, 6, 55, 6, 48, 6, 48, 6, 48, 6, 55, 6, 48, 6, 48, 6,
    48, 6, 55, 6, 48, 6, 48, 6, 53, 6, 55, 6, 48, 12, 0, 0};
typedef struct { const uint8_t *mel, *bass; uint8_t bpm, inst; } song_t;
static const song_t SONGS[3] = {{SONG_OLDMAC, BASS_OLDMAC, 112, S_XYLO}, {SONG_TWINKLE, BASS_TWINKLE, 96, S_XYLO},
                                {SONG_WEASEL, BASS_WEASEL, 150, S_MUSICBOX}};
static int32_t song = -1;
static uint32_t mel_i, mel_left, bass_i, bass_left, song_friend, song_baby, song_size;

static void song_start(uint32_t which)
{
    song = (int32_t)(which % 3u);
    mel_i = bass_i = 0;
    mel_left = bass_left = 0;
    clk_acc = clk_per;                          /* (starts at once) */
    s16 = 0;
}
static void song_stop(void)
{
    if (song >= 0) vis_push(V_SONGEND, 0, 0);
    song = -1;
    ui_song_on = 0;
    ui_song_key = 255;
}
static void song_step(void)
{
    const song_t *sg = &SONGS[song];
    if (!mel_left) {
        uint32_t n = sg->mel[mel_i], len = sg->mel[mel_i + 1u];
        if (!len) { song_stop(); return; }
        mel_left = len;
        mel_i += 2u;
        if (n == CALL) {
            friend_call(song_friend, song_baby, song_size, SRC_FACE, 1, 1);
            vis_push(V_CALL, song_friend, 0);
            ui_song_key = 255;
        } else if (n == POPN) {
            voice_start(&SND[sg->inst], 81, 120, SRC_SONG, 0, 0, 0);
            crit_start(VC_SILLY + 1u, 0, 0, 256, 127, SRC_FX, 0, 0, 0);
            vis_push(V_POP, 81, 0);
            ui_song_key = 255;
        } else if (n) {
            voice_start(&SND[sg->inst], n, 100, SRC_SONG, 0, 0, 0);
            vis_push(V_SONGNOTE, n, 0);
            ui_song_key = n;
        }
    }
    mel_left--;
    if (!bass_left) {
        uint32_t n = sg->bass[bass_i], len = sg->bass[bass_i + 1u];
        if (len) {
            bass_left = len;
            bass_i += 2u;
            if (n) voice_start(&SND[S_BASS], n - 12u, 80, SRC_SONG, 0, 0, 0);
            if (n && (bar16 & 1u) == 0u) voice_start(&SND[S_WOOD], 84, 35, SRC_SONG, 0, 20, 0);
        }
    }
    if (bass_left) bass_left--;
}

static void clock_frames(uint32_t c0, uint32_t n)   /* runs the sixteenths that fall in this chunk */
{
    uint32_t bpm = song >= 0 ? SONGS[song].bpm : BAND_BPM[g_speed % 3u];
    (void)c0;
    clk_per = ((FS * 60u) << 6) / (bpm * 4u) << 2;  /* Q8 */
    if (!band_on && song < 0) { clk_acc = clk_per; return; }
    clk_acc += n << 8;
    while (clk_acc >= clk_per) {
        clk_acc -= clk_per;
        if (song >= 0) { song_step(); bar16++; if ((bar16 & 3u) == 0u) ui_beat++; }
        else {
            band_step(s16);
            if ((s16 & 3u) == 0u) { ui_beat++; vis_push(V_BEAT, s16 >> 2, 0); }
            s16 = (s16 + 1u) & 15u;
            if (!s16) band_bar++;
        }
    }
}

/* ---- events from the main loop */
static void on_event(uint32_t e)
{
    uint32_t ty = e >> 16, a = e >> 8 & 255u, b = e & 255u, i;
    switch (ty) {
    case EV_FRIEND:                             /* a: friend | baby << 7, b: size */
        friend_call(a & 127u, a >> 7, b, SRC_FACE, 0, 0);
        song_friend = a & 127u; song_baby = a >> 7; song_size = b;
        break;
    case EV_RAINBOW:                            /* a: the scale step, b: night */
        voice_start(&SND[b ? S_MUSICBOX : S_XYLO], rainbow_pitch(a, g_oct), 110, SRC_KEY, a, 0, 0);
        break;
    case EV_SILLY: {
        int32_t sh = SIZE_C[b % 3u];
        if (a == 10u) { voice_start(&SND[S_BELL], b == 0u ? 64u : b == 2u ? 88u : 76u, 120, SRC_KEY, a, 0, 0); sched(500, K_SND, S_BELL, b == 0u ? 60u : b == 2u ? 84u : 72u, 120); }
        else crit_start(VC_SILLY + a % 27u, sh, SIZE_F[b % 3u], SIZE_R[b % 3u], 120, SRC_KEY, a, (int32_t)(rnd() & 31u) - 16, 0);
        break;
    }
    case EV_SURPRISE: surprise(a); break;
    case EV_BAND:
        band_on = a;
        ui_band_on = a;
        if (a) { s16 = 0; band_bar = 0; clk_acc = clk_per; }
        else for (i = 0; i < NV; i++) if (vo[i].stage && vo[i].src == SRC_BAND) vo[i].stage = 3;
        break;
    case EV_SONG:
        if (a == 255u) song_stop();
        else { song_start(a); ui_song_on = 1; }
        for (i = 0; i < NV; i++) if (vo[i].stage && vo[i].src == SRC_BAND) vo[i].stage = 3;
        break;
    case EV_TICK: voice_start(&SND[a % N_SND], b, 70, SRC_FX, 0, (int32_t)(rnd() & 31u) - 16, 0); break;
    case EV_CALM:
        song_stop();
        band_on = 0; ui_band_on = 0;
        sq_n = 0;
        for (i = 0; i < NV; i++) if (vo[i].stage) vo[i].stage = 3;
        crit_start(VX_SHH, 0, 0, 256, 90, SRC_FX, 0, 0, 0);
        break;
    default:                                    /* EV_PANIC */
        song_stop();
        band_on = 0; ui_band_on = 0;
        sq_n = 0;
        for (i = 0; i < NV; i++) if (vo[i].stage) vo[i].stage = 3;
        break;
    }
}

/* ---- a little room (LUCID TAPE's reverb, kept small), then the ceiling */
static const uint16_t CLEN[8] = {557, 593, 641, 677, 569, 605, 653, 689};
static const uint16_t ALEN[4] = {277, 219, 283, 227};
static int16_t comb_mem[557 + 593 + 641 + 677 + 569 + 605 + 653 + 689] POOL;
static int16_t ap_mem[277 + 219 + 283 + 227] POOL;
static int16_t *const comb_b[8] = {comb_mem, comb_mem + 557, comb_mem + 1150, comb_mem + 1791,
                                   comb_mem + 2468, comb_mem + 3037, comb_mem + 3642, comb_mem + 4295};
static int16_t *const ap_b[4] = {ap_mem, ap_mem + 277, ap_mem + 496, ap_mem + 779};
static uint16_t comb_i[8], ap_i[4];
static int32_t comb_f[8], wet_l, wet_r, wet_pl, wet_pr, half_x;

static void reverb_half(int32_t in, int32_t *ol, int32_t *or_)
{
    uint32_t c;
    int32_t sum[2] = {0, 0};
    for (c = 0; c < 8u; c++) {
        int16_t *b = comb_b[c];
        uint32_t i = comb_i[c];
        int32_t y = b[i];
        comb_f[c] = (y * 19000 + comb_f[c] * 13767) >> 15;
        b[i] = sat16(in + ((comb_f[c] * 26500) >> 15));
        if (++i >= CLEN[c]) i = 0;
        comb_i[c] = (uint16_t)i;
        sum[c >> 2] += y;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *b = ap_b[c];
        uint32_t i = ap_i[c];
        int32_t x = sum[c >> 1], y = b[i];
        b[i] = sat16(x + (y >> 1));
        sum[c >> 1] = y - x;
        if (++i >= ALEN[c]) i = 0;
        ap_i[c] = (uint16_t)i;
    }
    *ol = sum[0];
    *or_ = sum[1];
}

static const int32_t CEILING[3] = {8000, 14000, 22000};    /* SOFT, MEDIUM, LOUD (of 32767) */
static int32_t mix_l[256], mix_r[256], lim_g = 32767;
static volatile uint32_t ui_level;

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i, c, fa = 0, newest = 0;
    int32_t ceil_ = CEILING[g_loud % 3u], lvl = 0;
    while (evq_r != evq_w) { on_event(evq[evq_r % EVQ]); evq_r = evq_r + 1u; }
    for (i = 0; i < n; i++) mix_l[i] = mix_r[i] = 0;
    for (c = 0; c < n; c += 16u) {
        uint32_t v;
        sched_run(isr_t + c);
        clock_frames(c, 16);
        for (v = 0; v < NV; v++)
            if (vo[v].stage) {
                voice_chunk(&vo[v], mix_l + c, mix_r + c);
                if (vo[v].eng == E_CRIT && vo[v].src == SRC_FACE && vo[v].age > newest) { newest = vo[v].age; fa = (uint32_t)vo[v].a_prev; }
            }
    }
    isr_t += n;
    ui_face_amp = fa;
    /* the room, then the ceiling, a chunk at a time (the chunk's own peak sets its gain: nothing gets through) */
    for (c = 0; c < n; c += 16u) {
        int32_t pk = 0, g0 = lim_g, g1, dg;
        for (i = c; i < c + 16u; i++) {
            int32_t L = (mix_l[i] * 15) >> 5, R = (mix_r[i] * 15) >> 5, wl, wr;   /* the mix, a little under half */
            if (i & 1u) {
                int32_t rin = ((half_x + ((L + R) >> 1)) >> 1) >> 3;
                wet_pl = wet_l; wet_pr = wet_r;
                reverb_half(rin, &wet_l, &wet_r);
            } else half_x = (L + R) >> 1;
            wl = (i & 1u) ? wet_l : (wet_l + wet_pl) >> 1;
            wr = (i & 1u) ? wet_r : (wet_r + wet_pr) >> 1;
            L += wl >> 1; R += wr >> 1;
            mix_l[i] = L; mix_r[i] = R;
            if (L < 0) L = -L;
            if (R < 0) R = -R;
            if (L > pk) pk = L;
            if (R > pk) pk = R;
        }
        lvl += pk;
        if (((int64_t)pk * g0 >> 15) > ceil_) g1 = (ceil_ << 15) / (pk ? pk : 1);   /* (32-bit: ceil_ << 15 < 2^31) */
        else g1 = g0 + ((32767 - g0) >> 9) + 1;  /* lets go over ~0.2 s */
        if (g1 > 32767) g1 = 32767;
        if (g1 < g0) g0 = g1;                   /* (down at once, for this very chunk) */
        dg = (g1 - g0) / 16;
        for (i = c; i < c + 16u; i++) {
            int32_t L = (int32_t)(((int64_t)mix_l[i] * g0) >> 15), R = (int32_t)(((int64_t)mix_r[i] * g0) >> 15);
            g0 += dg;
            out[2u * i] += clamp_i(L, 32767);
            out[2u * i + 1u] += clamp_i(R, 32767);
        }
        lim_g = g1;
    }
    ui_level = (ui_level * 3u + (uint32_t)(lvl / (int32_t)(n / 16u))) >> 2;
}
