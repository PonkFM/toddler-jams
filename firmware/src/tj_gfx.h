/* SPDX-License-Identifier: GPL-3.0-only */
/* TODDLER JAMS: drawing. Soft-edged shapes and round letters, straight into a strip of the screen.
 *
 * The picture is drawn in four strips of 240 x 60 (cv_px, the platform's canvas), each strip from the same list of
 * shapes: whatever lies outside the strip costs next to nothing. Shapes take Q8 coordinates (1/256 of a pixel), so
 * slow movements stay smooth; their edges are anti-aliased (four sub-rows a row, the cover counted in 1/256 pixel).
 * Concave things (a star, a heart, a cloud) are unions of convex pieces that overlap.
 *
 * Integers only. Included by toddlerjams.c after platform.c (gfx.c: cv_px, swap16, RGB). */
#pragma once

static int32_t g_y0 = 0, g_y1 = 60;             /* the strip: screen rows g_y0 .. g_y1 - 1 */
#define GROW(y) (cv_px + (uint32_t)((y) - g_y0) * 240u)
#define BIG (1 << 29)

static inline uint32_t blend565(uint32_t bg, uint32_t fg, uint32_t a)   /* a = 0..32 of fg */
{
    uint32_t b = (bg | bg << 16) & 0x07E0F81Fu, f = (fg | fg << 16) & 0x07E0F81Fu;
    uint32_t r = ((f * a + b * (32u - a)) >> 5) & 0x07E0F81Fu;
    return (uint16_t)(r | r >> 16);
}
static inline void px_put(uint16_t *p, uint32_t fg, uint32_t a64)       /* a64 = 0..64 */
{
    if (a64 >= 63u) *p = swap16(fg);
    else if (a64 > 1u) *p = swap16(blend565(swap16(*p), fg, (a64 + 1u) >> 1));
}
static uint32_t mix565(uint32_t a, uint32_t b, uint32_t t)               /* t = 0..32 of b */
{
    return blend565(a, b, t > 32u ? 32u : t);
}
static uint32_t rgb565(uint32_t r, uint32_t g, uint32_t b) { return RGB(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b); }

/* ---- one row of a shape: per sub-row s, the covered x range [xl[s], xr[s]) in Q8 (xl >= xr: nothing) */
static void row_aa(int32_t y, const int32_t *xl, const int32_t *xr, uint32_t col)
{
    int32_t lo = BIG, hil = -BIG, lor = BIG, hi = -BIG, s, full = 1, any = 0, p0, p1, f0, f1, x;
    uint16_t *row, sc;
    for (s = 0; s < 4; s++) {
        if (xl[s] >= xr[s]) { full = 0; continue; }
        any = 1;
        if (xl[s] < lo) lo = xl[s];
        if (xl[s] > hil) hil = xl[s];
        if (xr[s] < lor) lor = xr[s];
        if (xr[s] > hi) hi = xr[s];
    }
    if (!any || hi <= 0 || lo >= (240 << 8)) return;
    p0 = lo < 0 ? 0 : lo >> 8;
    p1 = hi >= (240 << 8) ? 240 : (hi + 255) >> 8;
    if (full && hil < lor) {
        f0 = (hil + 255) >> 8;
        f1 = lor >> 8;
        if (f0 < p0) f0 = p0;
        if (f1 > p1) f1 = p1;
        if (f0 > f1) f0 = f1 = p1;
    } else f0 = f1 = p1;
    row = GROW(y);
    for (x = p0; x < p1; x++) {
        int32_t c = 0, a, b;
        if (x == f0 && f0 < f1) {              /* the inside: solid */
            sc = swap16(col);
            for (; x < f1; x++) row[x] = sc;
            if (x >= p1) break;
        }
        for (s = 0; s < 4; s++) {
            a = xl[s] > (x << 8) ? xl[s] : (x << 8);
            b = xr[s] < ((x + 1) << 8) ? xr[s] : ((x + 1) << 8);
            if (b > a) c += b - a;
        }
        px_put(&row[x], col, (uint32_t)c >> 4);
    }
}

static int32_t clip_rows(int32_t *ya, int32_t *yb, int32_t top, int32_t bot)   /* Q8 extent -> rows in this strip */
{
    *ya = top >> 8;
    *yb = (bot + 255) >> 8;
    if (*ya < g_y0) *ya = g_y0;
    if (*yb > g_y1) *yb = g_y1;
    return *ya < *yb;
}

/* ---- an ellipse, upright */
static void fill_ell(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t col)
{
    int32_t y, ya, yb, s, xl[4], xr[4];
    uint32_t inv;
    if (rx < 24 || ry < 24 || cx + rx <= 0 || cx - rx >= (240 << 8)) return;
    if (!clip_rows(&ya, &yb, cy - ry, cy + ry)) return;
    inv = 2147483648u / (uint32_t)ry;
    for (y = ya; y < yb; y++) {
        for (s = 0; s < 4; s++) {
            int32_t dy = (y << 8) + 32 + s * 64 - cy, t, i, c, w;
            if (dy < 0) dy = -dy;
            if (dy >= ry) { xl[s] = 1; xr[s] = 0; continue; }
            t = (int32_t)(((int64_t)dy * inv) >> 15);
            if (t > 65535) t = 65535;
            i = t >> 8;
            c = CIRC[i] + (((CIRC[i + 1] - CIRC[i]) * (t & 255)) >> 8);
            w = (int32_t)(((int64_t)rx * c) >> 15);
            xl[s] = cx - w;
            xr[s] = cx + w;
        }
        row_aa(y, xl, xr, col);
    }
}
static void fill_circ(int32_t cx, int32_t cy, int32_t r, uint32_t col) { fill_ell(cx, cy, r, r, col); }

/* ---- a convex polygon (either winding), Q8 x, y pairs */
#define PMAX 48
static void fill_poly(const int32_t *p, uint32_t n, uint32_t col)
{
    int32_t ymin = BIG, ymax = -BIG, y, ya, yb, s, sl[PMAX], xmin = BIG, xmax = -BIG;
    uint32_t i;
    if (n < 3u || n > PMAX) return;
    for (i = 0; i < n; i++) {
        int32_t py = p[2u * i + 1u], px = p[2u * i];
        if (py < ymin) ymin = py;
        if (py > ymax) ymax = py;
        if (px < xmin) xmin = px;
        if (px > xmax) xmax = px;
    }
    if (xmax <= 0 || xmin >= (240 << 8)) return;
    if (!clip_rows(&ya, &yb, ymin, ymax)) return;
    for (i = 0; i < n; i++) {
        uint32_t j = i + 1u < n ? i + 1u : 0u;
        int32_t dy = p[2u * j + 1u] - p[2u * i + 1u];
        sl[i] = dy ? ((p[2u * j] - p[2u * i]) * 4096) / dy : 0;   /* Q12; |dx| < 2^19 */
    }
    for (y = ya; y < yb; y++) {
        int32_t xl[4], xr[4];
        for (s = 0; s < 4; s++) {
            int32_t ys = (y << 8) + 32 + s * 64, l = BIG, r = -BIG;
            for (i = 0; i < n; i++) {
                uint32_t j = i + 1u < n ? i + 1u : 0u;
                int32_t y0 = p[2u * i + 1u], y1 = p[2u * j + 1u], x;
                if (y0 == y1 || (ys < y0 && ys < y1) || (ys >= y0 && ys >= y1)) continue;
                x = p[2u * i] + (int32_t)(((int64_t)(ys - y0) * sl[i]) >> 12);
                if (x < l) l = x;
                if (x > r) r = x;
            }
            xl[s] = l;
            xr[s] = r;
        }
        row_aa(y, xl, xr, col);
    }
}

static void fill_tri(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t col)
{
    int32_t p[6];
    p[0] = x0; p[1] = y0; p[2] = x1; p[3] = y1; p[4] = x2; p[5] = y2;
    fill_poly(p, 3, col);
}
static void fill_quad(const int32_t *q, uint32_t col) { fill_poly(q, 4, col); }

/* an ellipse at an angle (0..255 a full turn) */
static void fill_rell(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t ang, uint32_t col)
{
    int32_t p[2 * 40], ca, sa;
    uint32_t k, n;
    ang &= 255u;
    if (ang == 0u || ang == 128u || rx == ry) { fill_ell(cx, cy, rx, ry, col); return; }
    if (ang == 64u || ang == 192u) { fill_ell(cx, cy, ry, rx, col); return; }
    n = (rx > ry ? rx : ry) > (40 << 8) ? 40u : 32u;
    ca = SIN256[(ang + 64u) & 255u];
    sa = SIN256[ang];
    for (k = 0; k < n; k++) {
        uint32_t a = (k * 256u) / n;
        int32_t ex = (rx * SIN256[(a + 64u) & 255u]) >> 15, ey = (ry * SIN256[a & 255u]) >> 15;
        p[2u * k] = cx + ((ex * ca - ey * sa) >> 15);
        p[2u * k + 1u] = cy + ((ex * sa + ey * ca) >> 15);
    }
    fill_poly(p, n, col);
}

static uint32_t isqrt32(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

/* a thick line with round ends; w its width (Q8) */
static void fill_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint32_t col)
{
    int32_t dx = x1 - x0, dy = y1 - y0, len, nx, ny, q[8], h = w >> 1;
    len = (int32_t)isqrt32((uint32_t)((dx >> 4) * (dx >> 4) + (dy >> 4) * (dy >> 4))) << 4;
    if (len > 16) {
        nx = (-dy * h) / len;
        ny = (dx * h) / len;
        q[0] = x0 + nx; q[1] = y0 + ny; q[2] = x1 + nx; q[3] = y1 + ny;
        q[4] = x1 - nx; q[5] = y1 - ny; q[6] = x0 - nx; q[7] = y0 - ny;
        fill_quad(q, col);
    }
    fill_circ(x0, y0, h, col);
    fill_circ(x1, y1, h, col);
}

/* a box with round corners (radius r), upright */
static void fill_rbox(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t col)
{
    int32_t p[2 * 24];
    uint32_t c, k, n = 0;
    static const int8_t CX[4] = {1, 1, -1, -1}, CY[4] = {-1, 1, 1, -1};
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    for (c = 0; c < 4u; c++) {                  /* corners: top right, bottom right, bottom left, top left */
        int32_t ccx = CX[c] > 0 ? x + w - r : x + r, ccy = CY[c] > 0 ? y + h - r : y + r;
        for (k = 0; k < 6u; k++) {
            uint32_t a = 192u + c * 64u + k * 64u / 5u;   /* from the corner's start, a quarter turn */
            p[2u * n] = ccx + ((r * SIN256[(a + 64u) & 255u]) >> 15);
            p[2u * n + 1u] = ccy + ((r * SIN256[a & 255u]) >> 15);
            n++;
        }
    }
    fill_poly(p, n, col);
}

/* a solid box, whole pixels (backgrounds) */
static void fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t col)
{
    int32_t yy, xx, x1 = x + w, y1 = y + h;
    uint16_t sc = swap16(col);
    if (x < 0) x = 0;
    if (x1 > 240) x1 = 240;
    if (y < g_y0) y = g_y0;
    if (y1 > g_y1) y1 = g_y1;
    for (yy = y; yy < y1; yy++) {
        uint16_t *r = GROW(yy);
        for (xx = x; xx < x1; xx++) r[xx] = sc;
    }
}

/* the sky: top to bottom from one colour to another (RGB888 packed 0xRRGGBB), with a 2 x 2 dither (no bands) */
static void fill_vgrad(int32_t y0, int32_t y1, uint32_t c0, uint32_t c1)
{
    static const uint8_t D5[4] = {0, 4, 6, 2}, D6[4] = {0, 2, 3, 1};
    int32_t y, n = y1 - y0;
    for (y = y0 < g_y0 ? g_y0 : y0; y < y1 && y < g_y1; y++) {
        int32_t t = n > 1 ? ((y - y0) * 256) / (n - 1) : 0, x;
        uint32_t r = ((c0 >> 16 & 255u) * (uint32_t)(256 - t) + (c1 >> 16 & 255u) * (uint32_t)t) >> 8;
        uint32_t g = ((c0 >> 8 & 255u) * (uint32_t)(256 - t) + (c1 >> 8 & 255u) * (uint32_t)t) >> 8;
        uint32_t b = ((c0 & 255u) * (uint32_t)(256 - t) + (c1 & 255u) * (uint32_t)t) >> 8;
        uint32_t k0 = (uint32_t)(y & 1) * 2u, k1 = k0 + 1u;
        uint16_t e = swap16(rgb565(r + D5[k0], g + D6[k0], b + D5[k0])), o = swap16(rgb565(r + D5[k1], g + D6[k1], b + D5[k1]));
        uint16_t *row = GROW(y);
        for (x = 0; x < 240; x += 2) { row[x] = e; row[x + 1] = o; }
    }
}

/* ---- the round letters (tj_font.h): a dark rim, then the letter */
static int32_t font_idx(const tjfont_t *f, uint32_t ch)
{
    uint32_t i;
    if (ch >= 'a' && ch <= 'z') ch -= 32u;
    for (i = 0; i < f->n; i++) if ((uint8_t)f->chars[i] == ch) return (int32_t)i;
    return -1;
}
static int32_t tj_text_w(const tjfont_t *f, const char *s)
{
    int32_t w = 0, i;
    for (; *s; s++) if ((i = font_idx(f, (uint8_t)*s)) >= 0) w += f->adv[i];
    return w;
}
static const uint8_t A15[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
static int32_t tj_text(int32_t x, int32_t y, const tjfont_t *f, const char *s, uint32_t fill, uint32_t rim)
{
    int32_t ya, yb;
    if (!clip_rows(&ya, &yb, y * 256, (y + f->h) * 256)) return x + tj_text_w(f, s);
    for (; *s; s++) {
        int32_t gi = font_idx(f, (uint8_t)*s), gy, gx, w, x0;
        const uint8_t *d;
        if (gi < 0) continue;
        w = f->w[gi];
        x0 = x + f->xo[gi];
        d = f->data + f->off[gi];
        for (gy = ya; gy < yb; gy++) {
            const uint8_t *src = d + (gy - y) * w;
            uint16_t *row = GROW(gy);
            for (gx = 0; gx < w; gx++) {
                int32_t px = x0 + gx;
                uint32_t b = src[gx];
                if (!b || px < 0 || px >= 240) continue;
                if (b >> 4) px_put(&row[px], rim, A15[b >> 4]);
                if (b & 15u) px_put(&row[px], fill, A15[b & 15u]);
            }
        }
        x += f->adv[gi];
    }
    return x;
}
static void tj_text_c(int32_t cx, int32_t y, const tjfont_t *f, const char *s, uint32_t fill, uint32_t rim)
{
    tj_text(cx - tj_text_w(f, s) / 2, y, f, s, fill, rim);
}
