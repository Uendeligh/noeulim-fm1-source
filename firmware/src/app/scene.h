/* SPDX-License-Identifier: GPL-3.0-only */
/* ZEN-1: what a scene is. A scene owns its world (physics, seeded), its picture (render8.c) and the sound
 * its world makes (fm_voice / fm_bed on parts 1..3). The ambient glue in ui.c calls these; nothing here blocks
 * and every loop is bounded (the watchdog). Included by ui.c. */
#pragma once
#include "sc_clock.h"                       /* a scene's own clock (sc_clock_t: weeks on, never stalling) */
#include "scene_art.h"                      /* 6개 수묵담채 배경 시안(180x105, 48색 정규 허프만) */
#include "scene_spr.h"                      /* 4종 RLE 히어로 스프라이트 */

/* a scene's knobs: four pages of four (KNOB 1..4; FX steps the page), kept in the project and given to the
 * scene at enter (a copy the glue writes back after each turn). kv[0..3] the scene's, kv[4..7] MIX (the levels),
 * kv[8..11] MORE, kv[12..15] DRIFT */
/* the water beds' names (FM_WATER_*: the knob "Water is"; each scene lists them in its own order) */
static const char *const SC_WATER_NAME[FM_NWATER] = {"Bubbles", "Brook", "White", "Pink", "Deep", "Rain"};

#define SC_NKNOB 20                         /* (the project keeps 20 a scene uses the first 16: four pages) */
#define SC_NPAGE 6                          /* (the scene's, Blend, Nature, Music; and Key, every scene's, Tempo: ui.c) */
#define SC_NUSED 16
static int sc_bass_level(int slot, int notes);   /* the bass's level (part 4): the Blend page's Bass, else its Notes (ui.c) */
#define SC_MOOD_NATURAL 0                   /* the Mood knob: 0 Natural (the scene's own day or night, the
                                             * default), then a scene's own, each holding its time. Every mood keeps the player's tweaks (ui.c amb_mood_*) */
#define SC_NMOOD_MAX 5
/* a function that runs seldom (a picture made, a scene starting, a knob turned): compiled for size, not speed (the
 * app's code must fit its flash) */
#if defined(__clang__)
#define SC_SMALL __attribute__((minsize))
#else
#define SC_SMALL
#endif
typedef struct {
    const char *name;
    uint8_t slot;                          /* its place in the project (knobs, the kept picture): fixed for good */
    void (*defaults)(int16_t *kv);         /* the knobs as a scene starts the first time */
    void (*enter)(uint32_t seed, int16_t *kv);   /* start: palette, sound (parts, beds); background() follows.
                                            * kv lives on (the project): the scene reads and changes it */
    void (*leave)(void);                   /* stop: every voice off, the beds to 0 */
    void (*background)(void);              /* draw r8_bg (at enter, and when the style changes) */
    void (*step)(uint32_t dt_ms);          /* the world moves on; dt is clamped to 50 ms */
    void (*draw)(void);                    /* the frame into r8_fb (start from r8_copy(&r8_fb, &r8_bg)) */
    void (*key)(int k, int on);            /* a panel key, 0..26 = F3..G5 (white and black, as plat_keys) */
    void (*knob)(int i, int32_t detents);  /* knob i of SC_NKNOB (page * 4 + KNOB 1..4) */
    void (*knob_text)(int i, char *name, char *value);   /* each up to 11 characters; an empty name: no knob */
    void (*regrow)(uint32_t seed);         /* a new picture from this seed, the world going on (0: the scene has none) */
    uint8_t sound;                         /* its sounds' version (kept for the project; nothing renewed) */
    void (*button)(int b);                 /* a button the glue leaves to the scene (B_*), or 0 */
    int nmood;                             /* its moods: Natural and its own, at most SC_NMOOD_MAX */
    void (*mood_kv)(int m, int16_t *kv);   /* mood m's knobs as it was made (the defaults, the mood's set) */
    const char *(*mood_name)(int m);
} scene_t;


/* a mood (after Avonlea's presets): the knobs it sets, and their values */
typedef struct {
    uint8_t k;
    int16_t v;
} sc_set_t;
static void sc_mood_set(int16_t *kv, const sc_set_t *s, int n)
{
    int i;
    for (i = 0; i < n; i++)
        kv[s[i].k] = s[i].v;
}
/* the mood a knob value holds (always one of the scene's n; anything else, as from an old save, Natural) */
static int sc_mood_base(int v, int n) { return v >= 0 && v < n ? v : SC_MOOD_NATURAL; }

/* a mood's time of day reached gently: over 3.5 s,
 * eased at both ends, the shorter way round (Night to Morning through the small hours; Afternoon to Morning back
 * through the day, not round through a whole night). sc_q16 still commits the art palette only about a dozen
 * times across that glide. sea.zen: dayat 0.25, then Golden, and 300 ms later seaday stays under 300. */
#define SC_GLIDE_S 3.5f
typedef struct {
    float hold_was, from, dist, t;
} sc_glide_t;
static void sc_glide_at(sc_glide_t *g, float hold)  /* (a scene starting: there already) */
{
    g->hold_was = hold;
    g->t = SC_GLIDE_S;
}
static float sc_glide(sc_glide_t *g, float day, float hold, float dt)   /* the day now, toward a mood's (hold >= 0) */
{
    float u;
    if (hold != g->hold_was) {                      /* a new mood: from here, the shorter way */
        g->hold_was = hold;
        g->from = day;
        g->dist = hold - day;
        g->dist -= fm_floorf(g->dist + 0.5f);
        g->t = 0.0f;
    }
    if (g->t >= SC_GLIDE_S)
        return hold;
    g->t += dt;
    u = fm_clampf(g->t / SC_GLIDE_S, 0.0f, 1.0f);
    u = u * u * (3.0f - 2.0f * u);
    day = g->from + g->dist * u;
    return day - fm_floorf(day);
}

/* picture crossfade. Objects ease over 1.4 s (u); the art banks ease over the same 3.5 s as the day (pu).
 * Natural calls sc_glide_at every frame, so this clock is its own and does not snap when the day is free. */
#define SC_MOOD_S 1.4f
typedef struct {
    float u, pu;
    int8_t a, b;
} sc_pic_t;
static float sc_pic_ease(float t)
{
    float u = fm_clampf(t, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}
static void sc_pic_at(sc_pic_t *p, int m)            /* a scene starting: already this mood */
{
    p->a = (int8_t)m;
    p->b = (int8_t)m;
    p->u = 1.0f;
    p->pu = 1.0f;
}
static void sc_pic_step(sc_pic_t *p, int m, float dt)
{
    if ((int)p->b != m) {
        p->a = p->b;
        p->b = (int8_t)m;
        p->u = 0.0f;
        p->pu = 0.0f;
    }
    if (p->u < 1.0f) {
        p->u += dt / SC_MOOD_S;
        if (p->u > 1.0f)
            p->u = 1.0f;
    }
    if (p->pu < 1.0f) {
        p->pu += dt / SC_GLIDE_S;
        if (p->pu > 1.0f)
            p->pu = 1.0f;
    }
}
static float sc_pic_w(const sc_pic_t *p, int m)
{
    float e;
    if ((int)p->a == (int)p->b)
        return (int)p->b == m ? 1.0f : 0.0f;
    e = sc_pic_ease(p->u);
    if ((int)p->b == m)
        return e;
    if ((int)p->a == m)
        return 1.0f - e;
    return 0.0f;
}
static float sc_pic_pu(const sc_pic_t *p) { return sc_pic_ease(p->pu); }
/* sprite wash/night amounts: mood 0 keeps the natural pair, moods 1..4 read mw/mn[0..3] */
static void sc_pic_pair(const sc_pic_t *p, float nat_w, float nat_n, const float *mw, const float *mn,
                        float *ow, float *on)
{
    int a = (int)p->a, b = (int)p->b;
    float u = sc_pic_pu(p), aw, an, bw, bn;
    aw = a >= 1 && a <= 4 ? mw[a - 1] : nat_w;
    an = a >= 1 && a <= 4 ? mn[a - 1] : nat_n;
    bw = b >= 1 && b <= 4 ? mw[b - 1] : nat_w;
    bn = b >= 1 && b <= 4 ? mn[b - 1] : nat_n;
    if (a == b || u >= 1.0f) {
        *ow = bw;
        *on = bn;
    } else {
        *ow = aw + (bw - aw) * u;
        *on = an + (bn - an) * u;
    }
}

static uint32_t sc_rnd_state = 1u;
static uint32_t sc_rnd(void)                /* xorshift32: the scenes' randomness, seeded at enter */
{
    uint32_t x = sc_rnd_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return sc_rnd_state = x;
}
static float sc_frand(void) { return (float)(sc_rnd() >> 8) * (1.0f / 16777216.0f); }   /* 0 .. 1 */
static void sc_seed(uint32_t s) { sc_rnd_state = s ? s : 1u; }

/* NOEULIM's scenes' picture helpers (Portions Copyright (C) 2026 Uendeligh): an eased 0..1, a pixel's own noise (x, y, a
 * moment, the picture's seed: 0..2^32) */
static float sc_smooth(float u) { u = fm_clampf(u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); }
static uint32_t sc_hash(int32_t a, int32_t b, int32_t c, uint32_t seed)
{
    uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (uint32_t)c * 83492791u ^ seed;
    h ^= h >> 15;
    h *= 2246822519u;
    return h ^ (h >> 13);
}

/* ------------------------------------------------------------------ ink --- */
/* the scenes are ink on paper: smooth noise; the paper's own threshold at each pixel, which
 * mixes two tones unevenly as paper takes ink (never a pattern); its fibres; ink laid over ink; a blot spreading on
 * wet paper (a sound); the sun brushed on in red (sc_ink_sun); the moon left unpainted (sc_ink_moon, below) */
static float sc_noise2(float x, float y, uint32_t salt, uint32_t seed)   /* smooth value noise 0..1, a cell a unit */
{
    int32_t i = (int32_t)fm_floorf(x), j = (int32_t)fm_floorf(y);
    float fx = x - (float)i, fy = y - (float)j, a, b, c, d;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    a = (float)(sc_hash(i, j, (int32_t)salt, seed) >> 8);
    b = (float)(sc_hash(i + 1, j, (int32_t)salt, seed) >> 8);
    c = (float)(sc_hash(i, j + 1, (int32_t)salt, seed) >> 8);
    d = (float)(sc_hash(i + 1, j + 1, (int32_t)salt, seed) >> 8);
    return (a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy) * (1.0f / 16777216.0f);
}
static int sc_mott(int32_t x, int32_t y, int t, uint32_t seed)   /* t 0..16: 1 where the upper of two tones shows */
{
    return t > (int)(sc_hash(x, y, 101, seed) >> 28);
}
/* the paper's fibres and flecks: 1 on one (thin wandering threads: where smooth noise crosses its middle, in pieces) */
static int sc_fibre(int32_t x, int32_t y, uint32_t seed)
{
    float n = sc_noise2((float)x * 0.09f, (float)y * 0.09f, 102, seed) - 0.5f;
    return (n < 0.012f && n > -0.012f && (sc_hash(x >> 3, y >> 3, 103, seed) >> 30) == 0) ||
           (sc_hash(x, y, 104, seed) >> 25) == 0;
}
/* ink of density d (0..1) at (x, y) on p, over a ramp of n tones from `base` (paper .. the darkest): on ink already
 * there it is darker (each layer adds, as ink on ink); on anything else it is laid on paper (and too little to show
 * leaves it as it was) */
static void sc_ink(uint8_t *p, int32_t x, int32_t y, float d, int base, int n, uint32_t seed)
{
    int on = *p >= base && *p < base + n;
    float o = on ? (float)(*p - base) / (float)(n - 1) : 0.0f;
    int32_t t;
    if (d <= 0.0f)
        return;
    d = 1.0f - (1.0f - o) * (1.0f - (d > 1.0f ? 1.0f : d));
    t = (int32_t)(d * (float)(n - 1) * 16.0f);
    t = (t >> 4) + sc_mott(x, y, t & 15, seed);
    if (t <= 0 && !on)
        return;
    *p = (uint8_t)(base + (t > n - 1 ? n - 1 : t));
}
/* a wash down column x of r8_bg from row top: d0 at its top (darker still along its edge, where the wet brush
 * stopped), fading over `fade` rows, mottled by the paper (m 0..1: how unevenly), gone by row bot (the mist at its
 * foot); into a ramp as sc_ink */
static void sc_wash(int32_t x, float top, int32_t bot, float d0, float fade, float m, int base, int n, uint32_t seed)
{
    int32_t y;
    if (x < 0 || x >= R8_W)
        return;
    for (y = top < 0.0f ? 0 : (int32_t)top; y < bot && y < R8_H; y++) {
        float k = ((float)y - top) / fade, d = k >= 1.0f ? 0.0f : d0 * (1.0f - k) * (1.0f - k);
        if ((float)y - top < 1.6f)
            d = d0 * 1.35f;
        d *= (1.0f - m + 2.0f * m * sc_noise2((float)x * 0.07f, (float)y * 0.13f, 109, seed)) *
             sc_smooth((float)(bot - y) * 0.22f);
        sc_ink(r8_bg.px + y * R8_W + x, x, y, d, base, n, seed);
    }
}
/* a brush stroke on s from (x0, y0) to (x1, y1), w0 .. w1 its half-width, d its ink (pressed at its start, lifting a
 * little toward its end); dry 0..1: how dry the brush (the paper shows through in streaks along it, more toward its
 * end). Into a ramp as sc_ink */
static void sc_stroke(surf_t *s, float x0, float y0, float x1, float y1, float w0, float w1, float d, float dry,
                      int base, int n, uint32_t seed)
{
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, len = fm_sqrtf(l2), il = l2 > 0.0f ? 1.0f / l2 : 0.0f,
          wm = w0 > w1 ? w0 : w1;
    int32_t x, y, xa = (int32_t)(fm_minf(x0, x1) - wm - 1.0f), xb = (int32_t)(fm_maxf(x0, x1) + wm + 1.0f),
            ya = (int32_t)(fm_minf(y0, y1) - wm - 1.0f), yb = (int32_t)(fm_maxf(y0, y1) + wm + 1.0f);
    for (y = ya < 0 ? 0 : ya; y <= yb && y < s->h; y++)
        for (x = xa < 0 ? 0 : xa; x <= xb && x < s->w; x++) {
            float px = (float)x + 0.5f - x0, py = (float)y + 0.5f - y0, t = fm_clampf((px * dx + py * dy) * il, 0.0f, 1.0f),
                  qx = px - dx * t, qy = py - dy * t, dist = fm_sqrtf(qx * qx + qy * qy), w = w0 + (w1 - w0) * t, a;
            if (dist > w + 0.5f)
                continue;
            a = d * (1.0f - 0.3f * t);
            if (dist > w - 0.5f)
                a *= w + 0.5f - dist;
            if (dry > 0.0f && len > 0.0f &&
                sc_noise2(t * len * 0.3f, (px * dy - py * dx) / len * 1.3f + 40.0f, 110, seed) < dry * (0.35f + 0.7f * t))
                continue;
            sc_ink(s->px + y * s->w + x, x, y, a, base, n, seed);
        }
}
/* 담채 5-뱅크 레이어 ID: SKY(0..11), FAR(12..21), MID(22..31), NEAR(32..43), ACC(44..47) */
enum { SC_L_SKY = 0, SC_L_FAR = 1, SC_L_MID = 2, SC_L_NEAR = 3, SC_L_ACC = 4 };
static int sc_art_layer(uint8_t c, uint8_t c0)
{
    int k = (int)c - (int)c0;
    if ((unsigned)k >= (unsigned)SC_ART_NC)
        return -1;
    if (k < 12) return SC_L_SKY;
    if (k < 22) return SC_L_FAR;
    if (k < 32) return SC_L_MID;
    if (k < 44) return SC_L_NEAR;
    return SC_L_ACC;
}
/* 담채 배경 픽셀(c0 .. c0+SC_ART_NC-1) 위에 뱅크 로컬 먹 번짐 적용 (ACC 주홍 보호) */
static uint8_t sc_ink_art(uint8_t c, float d, int32_t x, int32_t y, uint8_t c0, uint32_t seed)
{
    int lay = sc_art_layer(c, c0);
    int32_t lo, loc, t, nk;
    float cl;
    if (d <= 0.0f || lay < 0 || lay == SC_L_ACC)
        return c;
    lo = (int32_t)SC_ART_BANK0[lay];
    loc = (int32_t)c - (int32_t)c0 - lo;
    if (loc <= 0)
        return c;
    cl = d > 1.0f ? 1.0f : d;
    t = (int32_t)((float)loc * (1.0f - cl) * 16.0f);
    nk = (t >> 4) + sc_mott(x, y, t & 15, seed);
    if (nk < 0)
        nk = 0;
    if (nk > loc)
        nk = loc;
    return (uint8_t)((int32_t)c0 + lo + nk);
}
/* a blot of ink spreading on wet paper (a sound): r its reach across (its height r * sq: the ground seen aslant), amt
 * 0..1 the ink in it (less as it dries); its middle lighter, its rim darker (the water carries the ink to its edge as
 * it dries), its outline uneven (salt: its own). ink(c, d, x, y): the scene's color c with ink d over it */
typedef uint8_t (*sc_ink_fn)(uint8_t c, float d, int32_t x, int32_t y);
static void sc_blot_ex(float cx, float cy, float r, float sq, float amt, uint32_t salt, sc_ink_fn ink, uint8_t c0,
                       uint32_t seed)
{
    float ry = r * sq, k, ky, g[9][9];
    int32_t x, y, i, j, x0 = (int32_t)(cx - r * 1.15f), x1 = (int32_t)(cx + r * 1.15f), y0 = (int32_t)(cy - ry * 1.15f),
            y1 = (int32_t)(cy + ry * 1.15f);
    if (r < 0.7f || ry < 0.5f || amt <= 0.01f)
        return;
    k = 1.0f / r;
    ky = 1.0f / ry;
    for (j = 0; j < 9; j++)                           /* its outline's unevenness across it, a coarse grid (the noise
                                                       * a pixel at a time was most of a blot's cost) */
        for (i = 0; i < 9; i++)
            g[j][i] = 0.86f + 0.3f * sc_noise2((float)(i - 4) * 0.719f + 7.0f, (float)(j - 4) * 0.719f + 7.0f, 105, salt);
    for (y = y0 < 0 ? 0 : y0; y <= y1 && y < R8_H; y++)
        for (x = x0 < 0 ? 0 : x0; x <= x1 && x < R8_W; x++) {
            float dx = ((float)x + 0.5f - cx) * k, dy = ((float)y + 0.5f - cy) * ky, gx = (dx + 1.15f) * 3.478f,
                  gy = (dy + 1.15f) * 3.478f, fx, fy, n, q, d;
            uint8_t *p;
            i = (int32_t)gx;
            j = (int32_t)gy;
            i = i < 0 ? 0 : i > 7 ? 7 : i;
            j = j < 0 ? 0 : j > 7 ? 7 : j;
            fx = fm_clampf(gx - (float)i, 0.0f, 1.0f);
            fy = fm_clampf(gy - (float)j, 0.0f, 1.0f);
            n = g[j][i] + (g[j][i + 1] - g[j][i]) * fx + (g[j + 1][i] - g[j][i]) * fy +
                (g[j][i] - g[j][i + 1] - g[j + 1][i] + g[j + 1][i + 1]) * fx * fy;
            q = (dx * dx + dy * dy) * n * n;          /* (its reach squared: no root a pixel) */
            if (q >= 1.0f)
                continue;
            p = r8_fb.px + y * R8_W + x;
            d = amt * (0.28f + 0.15f * (1.0f - q) + 0.55f * sc_smooth((q - 0.5f) * 2.2f));
            *p = ink ? ink(*p, d, x, y) : sc_ink_art(*p, d, x, y, c0, seed);
        }
}
static void sc_blot(float cx, float cy, float r, float sq, float amt, uint32_t salt, sc_ink_fn ink)
{
    sc_blot_ex(cx, cy, r, sq, amt, salt, ink, 0, 0);
}
static void sc_blot_art(float cx, float cy, float r, float sq, float amt, uint32_t salt, uint8_t c0, uint32_t seed)
{
    sc_blot_ex(cx, cy, r, sq, amt, salt, 0, c0, seed);
}
/* the sun brushed on in red: a disc, its edge a little uneven, its color not quite even (nc tones from c: c its rim,
 * the rest its body), flattened to fl of its height; only over the open sky (below `top`), above row ymax */
static void sc_ink_sun(float cx, float cy, float r, float fl, uint8_t c, int nc, uint8_t top, int32_t ymax, uint32_t seed)
{
    float ry = r * fl;
    int32_t x, y, ix = (int32_t)cx, iy = (int32_t)cy;
    for (y = (int32_t)(cy - ry) - 1; y <= (int32_t)(cy + ry) + 1 && y < ymax && y < R8_H; y++)
        for (x = ix - (int32_t)r - 1; x <= ix + (int32_t)r + 1; x++) {
            float dx = ((float)x + 0.5f - cx) / r, dy = ((float)y + 0.5f - cy) / ry, e = dx * dx + dy * dy;
            int32_t t;
            if (y < 0 || x < 0 || x >= R8_W || e >= 1.08f || r8_bg.px[y * R8_W + x] >= top)
                continue;                             /* (behind something, or well outside it: no noise needed) */
            e += 0.14f * (sc_noise2((float)(x - ix) * 0.45f, (float)(y - iy) * 0.45f, 106, seed) - 0.5f);
            if (e >= 1.0f)
                continue;
            t = (int32_t)(sc_noise2((float)(x - ix) * 0.3f, (float)(y - iy) * 0.3f, 107, seed) * (float)(nc - 2) * 16.0f);
            t = (t >> 4) + sc_mott(x - ix, y - iy, t & 15, seed);
            r8_fb.px[y * R8_W + x] = (uint8_t)(e > 0.82f ? c : c + 1 + (t > nc - 2 ? nc - 2 : t));
        }
}

/* a spruce: its trunk's column, where it stands, its height */
typedef struct {
    int16_t x, yb, h;
} sc_tree_t;
static int sc_tiers(const sc_tree_t *t) { int n = 4 + t->h / 15; return n > 10 ? 10 : n; }
/* tier k of a spruce's nt (0 the top): its top row, its foot's row, its half-width at the foot. The tiers are
 * shorter toward the top and each hangs a little over the one below */
static void sc_tier(const sc_tree_t *t, int k, int nt, float *yt, float *yb, float *w)
{
    float top = (float)(t->yb - t->h), body = (float)t->h * 0.86f, a = (float)k / (float)nt,
          b = (float)(k + 1) / (float)nt;
    *yt = top + body * (0.6f * a + 0.4f * a * a);
    *yb = top + body * (0.6f * b + 0.4f * b * b) + 1.5f + (float)t->h * 0.035f;
    *w = (float)t->h * 0.25f * (0.12f + 0.88f * b) + 1.0f;
}

/* a spruce in ink (the Snowfield's, the Aurora's shore): tiers of drooping boughs, the needles dark under a shelf of
 * snow left as the paper (deeper on the light's side, sl 1 the right), the tips hanging ragged; a short trunk in a
 * mound of snow (below row `ground`). Into r8_bg, a ramp of n tones from base (the snow .. the darkest ink) */
static void sc_put(int32_t x, int32_t y, float d, int base, int n, uint32_t seed)   /* (the ink set, not laid over:
                                                       * a bough over the one below) */
{
    int32_t t = (int32_t)(fm_clampf(d, 0.0f, 1.0f) * (float)(n - 1) * 16.0f);
    if (x < 0 || x >= R8_W || y < 0 || y >= R8_H)
        return;
    t = (t >> 4) + sc_mott(x, y, t & 15, seed);
    r8_bg.px[y * R8_W + x] = (uint8_t)(base + (t > n - 1 ? n - 1 : t));
}
SC_SMALL static void sc_spruce(const sc_tree_t *t, int id, float sl, int32_t ground, int base, int n, uint32_t seed)
{
    int32_t nt = sc_tiers(t), k, x, y, tw = 1 + t->h / 60, y0 = t->yb - (int32_t)((float)t->h * 0.1f) - 2;
    float cx = (float)t->x + 0.5f;
    for (y = y0; y <= t->yb && y < R8_H; y++)         /* the trunk */
        for (x = t->x - tw; x <= t->x + tw; x++)
            sc_put(x, y, (float)(x - t->x) * sl > 0.0f ? 0.6f : 0.85f, base, n, seed);
    for (k = nt - 1; k >= 0; k--) {                   /* the lowest first: each tier above hangs over the one below */
        float yt, yb, w;
        uint32_t ht = sc_hash(k, id, 29, seed);
        float wl = 0.82f + 0.36f * (float)(ht >> 24) * (1.0f / 256.0f),   /* (this tier's reach on each side) */
              wr = 0.82f + 0.36f * (float)(ht >> 16 & 255u) * (1.0f / 256.0f);
        sc_tier(t, k, nt, &yt, &yb, &w);
        for (y = (int32_t)yt; y <= (int32_t)yb && y < R8_H; y++) {
            float p = ((float)y - yt) / (yb - yt), hw = w * (0.14f + 0.86f * fm_sqrtf(fm_maxf(p, 0.0f))) +
                                                         (float)(sc_hash(y, k, id, seed) >> 30) * 0.6f - 0.8f;
            int32_t xa = (int32_t)(cx - hw * wl), xb = (int32_t)(cx + hw * wr);
            if (y < 0 || hw < 0.5f)
                continue;
            for (x = xa < 0 ? 0 : xa; x <= xb && x < R8_W; x++) {
                float e = ((float)x + 0.5f - cx) / (hw * ((float)x < cx ? wl : wr) + 0.5f), ae = fm_fabsf(e), lit = e * sl, sd;
                uint32_t hx = sc_hash(x, k, id + 17, seed);
                if ((float)y > yb - 1.6f * (1.0f - ae) - (float)(hx >> 30) * 0.8f)
                    continue;                         /* (the foot: the tips hang lower than the middle, ragged) */
                sd = (yb - yt) * (0.36f - 0.18f * ae * ae + 0.1f * lit) + (float)(hx >> 28 & 3u) * 0.45f - 0.6f;
                if ((float)y - yt < sd)               /* the snow on it: the paper, a touch of shade under its lip
                                                       * and away from the sun */
                    sc_put(x, y, (float)y - yt > sd - 1.2f ? 0.22f : lit < -0.4f ? 0.08f : 0.0f, base, n, seed);
                else                                  /* the needles: darkest just under the snow, lighter toward the
                                                       * sun and at the tips */
                    sc_put(x, y, 0.8f - 0.2f * lit - 0.12f * ae + (((float)y - yt - sd) < 1.6f ? 0.12f : 0.0f) -
                                     0.22f * sc_smooth((sc_noise2((float)x * 0.45f, (float)y * 0.7f - ae * 2.5f, 32, seed) - 0.55f) * 4.0f), base, n, seed);
            }
        }
    }
    for (y = t->yb - t->h - 3; y < t->yb - t->h + 1; y++)   /* the leader, snow on its tip */
        sc_put(t->x, y, y == t->yb - t->h - 3 ? 0.0f : 0.8f, base, n, seed);
    for (y = t->yb - 1; y <= t->yb + 1 && y < R8_H; y++)   /* the mound round its foot, wider below, shaded */
        for (x = t->x - tw - 1 - (y - t->yb + 1) * 2; x <= t->x + tw + 1 + (y - t->yb + 1) * 2; x++)
            if (y >= ground && (y > t->yb - 1 || sc_mott(x, y, 10, seed)))
                sc_put(x, y, (float)(x - t->x) * sl > 0.0f ? 0.0f : 0.1f, base, n, seed);
}

/* a pine (소나무, the Sunset Sea's cape, the Rain's rock): a crooked trunk leaning (lean px at its top), its crowns flat
 * layers of needles on short branches. Into r8_bg, a ramp of n tones from base */
SC_SMALL static void sc_pine(float bx, float by, float hgt, float lean, int base, int n, uint32_t seed)
{
    float px[4], py[4];
    int k, nl = 3 + (hgt > 16.0f);
    px[0] = bx;
    py[0] = by;
    for (k = 1; k < 4; k++) {
        float t = (float)k / 3.0f;
        px[k] = bx + lean * t * t + (sc_frand() - 0.5f) * 1.6f;
        py[k] = by - hgt * t;
    }
    for (k = 0; k < 3; k++)
        sc_stroke(&r8_bg, px[k], py[k], px[k + 1], py[k + 1], 1.1f - 0.25f * (float)k, 0.85f - 0.25f * (float)k, 0.85f,
                  0.15f, base, n, seed);
    for (k = 0; k < nl; k++) {
        float t = 0.45f + 0.55f * (float)k / (float)(nl - 1), s = t * 3.0f, tx, ty, rx, ry, cx, cy;
        int32_t i = (int32_t)s, x, y;
        i = i > 2 ? 2 : i;
        tx = px[i] + (px[i + 1] - px[i]) * (s - (float)i);
        ty = py[i] + (py[i + 1] - py[i]) * (s - (float)i);
        rx = hgt * (0.34f - 0.16f * t) + 1.0f;
        ry = rx * 0.3f + 0.7f;
        cx = tx + ((k & 1) ? 1.0f : -1.0f) * rx * 0.5f + lean * 0.15f;
        cy = ty;
        sc_stroke(&r8_bg, tx, ty + 0.5f, cx, cy + ry * 0.4f, 0.55f, 0.4f, 0.75f, 0.0f, base, n, seed);
        for (y = (int32_t)(cy - ry - 1.0f); y <= (int32_t)(cy + ry + 1.0f); y++)
            for (x = (int32_t)(cx - rx - 1.0f); x <= (int32_t)(cx + rx + 1.0f); x++) {
                float ex = ((float)x + 0.5f - cx) / rx, ey = ((float)y + 0.5f - cy) / ry,
                      e = ex * ex + ey * ey + 0.5f * (sc_noise2((float)x * 0.7f, (float)y * 1.1f, 115, seed) - 0.5f);
                if (e >= 1.0f || x < 0 || x >= R8_W || y < 0 || y >= R8_H ||
                    sc_noise2((float)x * 1.1f, (float)y * 1.7f, 116, seed) < 0.22f)
                    continue;
                sc_ink(r8_bg.px + y * R8_W + x, x, y, ey < 0.0f ? 0.85f : 0.6f, base, n, seed);
            }
    }
}

/* a part's tone moved by the scene's world (fm_part_tone): v about -1 (darker) .. 1 (brighter),
 * in steps of 4 % (a command only when the step changes); the scenes' tones back to as the sounds are (a scene
 * leaving) */
static void sc_tone(int part, float v) { fm_part_tone(part, (int)(fm_clampf(v, -1.0f, 1.0f) * 25.0f) * 4); }
static void sc_tone_reset(void)
{
    int p;
    for (p = 1; p <= 5; p++)
        fm_part_tone(p, 0);
}

/* a list knob: one choice a detent, past the last back to the first and past the first to the last */
static void sc_knob_wrap(int16_t *v, int32_t e, int lo, int hi)
{
    int32_t n = hi - lo + 1, x = ((int32_t)*v - lo + e) % n;
    if (x < 0)
        x += n;
    *v = (int16_t)(lo + x);
}

/* Air is: Soft, Breeze, Insects (FM_AIR_*; Leaves went for the room: a saved Leaves is the breeze) */
static void sc_air_wrap(int16_t *v, int32_t e)
{
    static const int16_t AIRS[3] = {FM_AIR_BREEZE_SYNTH, FM_AIR_BREEZE, FM_AIR_INSECTS};
    int i = *v == FM_AIR_INSECTS ? 2 : *v == FM_AIR_BREEZE_SYNTH ? 0 : 1;
    i = (int)(((i + e) % 3 + 3) % 3);
    *v = AIRS[i];
}

/* a knob's value moves by detents x step, inside lo..hi; sc_knob_mul: the glue's acceleration for this turn (a slow
 * turn 1 a detent, a quick one up to 6, as the instrument's knobs: every number steps by 1) */
static int32_t sc_knob_mul = 1;
/* the keys' picture (a glint, a flake, a star where the key is): 0, the note alone (the Play track's Picture, ui.c) */
static uint8_t sc_key_pic = 1;
static void sc_knob_turn(int16_t *v, int32_t e, int lo, int hi, int step)
{
    int32_t x = (int32_t)*v + e * step * sc_knob_mul;
    *v = (int16_t)(x < lo ? lo : x > hi ? hi : x);
}

/* ---------------------------------------------------------------- the moon --- */
/* the scenes' moon (its size and phase as ZEN-1's Hotaru and Sakura had them): picked each picture, drawn left unpainted
 * (sc_ink_moon) */
typedef struct {
    float r, light, off, side;                  /* its radius (px at 240); how much is lit (0.3..1); its terminator
                                                 * (c: -1 full .. 0.6 a crescent); which side is lit (1 right) */
} sc_moon_t;
/* its size and phase: full and gibbous most nights, a crescent now and then; rs: its size in this scene */
SC_SMALL static void sc_moon_pick(sc_moon_t *m, float rs)
{
    float u = sc_frand();
    m->r = 8.5f * (1.0f + 1.4f * sc_frand()) * rs;   /* (larger, up to ~20 px) */
    /* the terminator, a half ellipse: lit where x >= c * sqrt(r^2 - y^2) (x mirrored when waning): c -1 full,
     * -0.5 gibbous, 0 half, 0.6 a crescent (a disc of shadow had cut the half and gibbous moons concave) */
    m->light = u < 0.4f ? 1.0f : u < 0.7f ? 0.8f : u < 0.9f ? 0.55f : 0.3f;
    m->off = u < 0.4f ? -1.0f : u < 0.7f ? -0.5f : u < 0.9f ? 0.0f : 0.6f;
    m->side = sc_frand() < 0.5f ? 1.0f : -1.0f;  /* waxing (lit on the right) or waning */
}
/* another moon (a new night or picture) from its own seed: the scene's randomness left as it was */
SC_SMALL static void sc_moon_repick(sc_moon_t *m, float rs, uint32_t salt)
{
    uint32_t keep = sc_rnd_state;
    sc_seed(salt);
    sc_moon_pick(m, rs);
    sc_rnd_state = keep;
}
/* the moon left unpainted (홍운탁월: the night washed round it), worked out once a moon (sc_mst, a stamp: a pixel at a
 * time had cost the FM-1 most of a frame in ZEN-1): its lit part the paper (moon), its night side the sky at its
 * height a breath lighter (moon + 1: the scene sets it; the stars behind it hidden), its rim a little uneven where the
 * wash stopped; its light round it in SC_MNH tones (halo the brightest; nh 0: none; nh < 0: its lit part alone, as
 * over something drawn in front of the rest). It moves by whole pixels; only over the open sky (below `top`). How much
 * of its disc is seen: 0..1 */
#define SC_MST 64
#define SC_MNH 4
static uint8_t sc_mst[SC_MST * SC_MST] OM_POOL;      /* 0 nothing, 1 lit, 2 its night side, 3.. its light (3 brightest) */
static float sc_mst_r = -1.0f, sc_mst_off, sc_mst_side;
static uint32_t sc_mst_seed;
SC_SMALL static void sc_moon_stamp(const sc_moon_t *m, uint32_t seed)
{
    float r = m->r, hr = r * 1.45f + 1.5f, r2 = r * r, hr2 = hr * hr;
    int32_t x, y, c = SC_MST / 2;
    for (y = 0; y < SC_MST; y++)
        for (x = 0; x < SC_MST; x++) {
            float dx = (float)(x - c), dy = (float)(y - c), d2 = dx * dx + dy * dy, e = d2 / r2;
            uint8_t *p = sc_mst + y * SC_MST + x;
            *p = 0;
            if (d2 >= hr2)
                continue;
            if (e > 0.94f && e < 1.06f)
                e += 0.1f * (sc_noise2(dx * 0.5f, dy * 0.5f, 108, seed) - 0.5f);
            if (e < 1.0f) {
                float sh = m->off < -0.99f ? -1.0f : m->off * fm_sqrtf(fm_maxf(0.0f, r2 - dy * dy)) - dx * m->side;
                *p = (uint8_t)(sh > 0.5f || (sh > -0.5f && sc_mott(x, y, 8, seed)) ? 2 : 1);
            } else {
                float u = (fm_sqrtf(d2) - r) / (hr - r);
                int32_t lv = (int32_t)((1.0f - u) * (1.0f - u) * (float)SC_MNH * 16.0f);
                lv = (lv >> 4) + sc_mott(x, y, lv & 15, seed);
                if (lv > 0)
                    *p = (uint8_t)(3 + SC_MNH - (lv > SC_MNH ? SC_MNH : lv));
            }
        }
    sc_mst_r = m->r;
    sc_mst_off = m->off;
    sc_mst_side = m->side;
    sc_mst_seed = seed;
}
static float sc_ink_moon(const sc_moon_t *m, float cx, float cy, uint8_t top, uint8_t moon, uint8_t halo, int nh,
                         uint32_t seed)
{
    int32_t ox = (int32_t)cx - SC_MST / 2, oy = (int32_t)cy - SC_MST / 2, x, y;
    uint32_t on = 0, seen = 0;
    if (sc_mst_r != m->r || sc_mst_off != m->off || sc_mst_side != m->side || sc_mst_seed != seed)
        sc_moon_stamp(m, seed);
    for (y = oy < 0 ? 0 : oy; y < oy + SC_MST && y < R8_H; y++) {
        const uint8_t *st = sc_mst + (y - oy) * SC_MST;
        for (x = ox < 0 ? 0 : ox; x < ox + SC_MST && x < R8_W; x++) {
            uint8_t v = st[x - ox];
            if (!v)
                continue;
            on += v < 3;
            if (r8_bg.px[y * R8_W + x] >= top)
                continue;
            if (v < 3) {
                if (v == 2 && nh < 0)
                    continue;
                r8_fb.px[y * R8_W + x] = (uint8_t)(moon + v - 1);
                seen++;
            } else if (nh > 0) {
                r8_fb.px[y * R8_W + x] = (uint8_t)(halo + v - 3);
            }
        }
    }
    return on ? (float)seen / (float)on : 0.0f;
}

/* ----------------------------------------------------- damchae art --- */
/* 수묵담채 배경 시안(idx: 0..5)을 정규 허프만 디코딩하며 180x105 -> 240x140(R8_W x R8_H)로 스케일링해 dst에 c0+px 기록.
 * 정적 RAM을 추가하지 않고 스택 임시 버퍼만 사용한다. */
SC_SMALL static void sc_art_decode(int idx, uint8_t *dst, uint8_t c0)
{
    uint8_t count[16], offs[16], syms[SC_ART_NC], row[SC_ART_W];
    const uint8_t *data, *lens;
    uint32_t sz, pos = 0, acc = 0;
    int32_t nbits = 0, cur_sy = -1, dy, dx, l, s, sum = 0;
    int eof = 0;

    if (idx < 0 || idx >= SC_ART_N || !dst)
        return;
    data = SC_ART_DATA[idx];
    sz = (uint32_t)SC_ART_SIZE[idx];
    lens = SC_ART_LEN[idx];

    for (l = 0; l < 16; l++)
        count[l] = 0;
    for (s = 0; s < SC_ART_NC; s++) {
        l = (int32_t)lens[s];
        if (l > 0 && l <= 15)
            count[l]++;
    }
    for (l = 1; l <= 15; l++) {
        offs[l] = (uint8_t)sum;
        sum += (int32_t)count[l];
    }
    for (s = 0; s < SC_ART_NC; s++) {
        l = (int32_t)lens[s];
        if (l > 0 && l <= 15)
            syms[offs[l]++] = (uint8_t)s;
    }

    for (dy = 0; dy < R8_H; dy++) {
        int32_t sy = (dy * SC_ART_H) / R8_H;
        uint8_t *out = dst + dy * R8_W;
        while (cur_sy < sy && cur_sy + 1 < SC_ART_H) {
            int32_t x, prev = 0;
            for (x = 0; x < SC_ART_W; x++) {
                int32_t code = 0, first = 0, idx_sym = 0, sym = 0;
                if (!eof) {
                    for (l = 1; l <= 15; l++) {
                        if (nbits == 0) {
                            if (pos >= sz) {
                                eof = 1;
                                break;
                            }
                            acc = (uint32_t)data[pos++];
                            nbits = 8;
                        }
                        nbits--;
                        code = (code << 1) | (int32_t)((acc >> (uint32_t)nbits) & 1u);
                        if (code - first < (int32_t)count[l]) {
                            sym = (int32_t)syms[idx_sym + (code - first)];
                            break;
                        }
                        idx_sym += (int32_t)count[l];
                        first = (first + (int32_t)count[l]) << 1;
                    }
                }
                prev += sym;
                if (prev >= SC_ART_NC)
                    prev -= SC_ART_NC;
                row[x] = (uint8_t)prev;
            }
            cur_sy++;
        }
        for (dx = 0; dx < R8_W; dx++)
            out[dx] = (uint8_t)(c0 + row[(dx * SC_ART_W) / R8_W]);
    }
}

/* 1/16 양자화(불필요한 팔레트 해시 변경 억제), 별 반짝임 4단계 양자화 */
static float sc_q16(float amt)
{
    int q = (int)(fm_clampf(amt, 0.0f, 1.0f) * 16.0f + 0.5f);
    return (float)q * (1.0f / 16.0f);
}
static float sc_tw4(float tw)
{
    int q = (int)(fm_clampf((tw - 0.4f) * (1.0f / 0.6f), 0.0f, 1.0f) * 3.0f + 0.5f);
    return 0.4f + (float)q * 0.2f;
}

/* 담채 배경 팔레트 구간(k0 .. k0+n-1)에 1/16 양자화된 워시/밤 색조 적용 */
SC_SMALL static void sc_art_pal_range(int idx, uint8_t c0, int k0, int n, uint32_t wash_rgb, float wash_amt,
                                      uint32_t night_rgb, float night_amt)
{
    int k;
    float wa, na;
    if (idx < 0 || idx >= SC_ART_N)
        return;
    wa = sc_q16(wash_amt);
    na = sc_q16(night_amt);
    for (k = k0; k < k0 + n && k < SC_ART_NC; k++) {
        const uint8_t *rgb = SC_ART_PAL[idx][k];
        uint32_t c = ((uint32_t)rgb[0] << 16) | ((uint32_t)rgb[1] << 8) | (uint32_t)rgb[2];
        c = r8_mix(c, wash_rgb, wa);
        c = r8_mix(c, night_rgb, na);
        r8_pal_set((int)c0 + k, c);
    }
}
SC_SMALL static void sc_art_pal_bank(int idx, uint8_t c0, int layer, uint32_t wash_rgb, float wash_amt,
                                     uint32_t night_rgb, float night_amt)
{
    if (layer < 0 || layer >= SC_ART_NLAYER)
        return;
    sc_art_pal_range(idx, c0, SC_ART_BANK0[layer], SC_ART_BANKN[layer], wash_rgb, wash_amt, night_rgb, night_amt);
}

/* one mood's five art banks. Layers 0..3 share wash except FAR, which may be its own colour; ACC is separate
 * so the vermilion seal is not painted with the sky. Amounts are w/n[SKY,FAR,MID,NEAR,ACC]. */
typedef struct {
    uint32_t wash, far, night, acc_w, acc_n;
    float w[5], n[5];
} sc_bank_t;
static void sc_bank_lerp(sc_bank_t *o, const sc_bank_t *a, const sc_bank_t *b, float u)
{
    int i;
    float v = 1.0f - u;
    o->wash = r8_mix(a->wash, b->wash, u);
    o->far = r8_mix(a->far, b->far, u);
    o->night = r8_mix(a->night, b->night, u);
    o->acc_w = r8_mix(a->acc_w, b->acc_w, u);
    o->acc_n = r8_mix(a->acc_n, b->acc_n, u);
    for (i = 0; i < 5; i++) {
        o->w[i] = a->w[i] * v + b->w[i] * u;
        o->n[i] = a->n[i] * v + b->n[i] * u;
    }
}
static void sc_bank_sel(sc_bank_t *o, int m, const sc_bank_t *nat, const sc_bank_t *tab)
{
    if (m >= 1 && m <= 4)
        *o = tab[m - 1];
    else
        *o = *nat;
}
static void sc_bank_blend(sc_bank_t *o, const sc_pic_t *p, const sc_bank_t *a, const sc_bank_t *b)
{
    float u = sc_pic_pu(p);
    if ((int)p->a == (int)p->b || u >= 1.0f)
        *o = *b;
    else
        sc_bank_lerp(o, a, b, u);
}
static void sc_bank_apply(int idx, uint8_t c0, const sc_bank_t *b)
{
    sc_art_pal_bank(idx, c0, SC_L_SKY, b->wash, b->w[0], b->night, b->n[0]);
    sc_art_pal_bank(idx, c0, SC_L_FAR, b->far, b->w[1], b->night, b->n[1]);
    sc_art_pal_bank(idx, c0, SC_L_MID, b->wash, b->w[2], b->night, b->n[2]);
    sc_art_pal_bank(idx, c0, SC_L_NEAR, b->wash, b->w[3], b->night, b->n[3]);
    sc_art_pal_bank(idx, c0, SC_L_ACC, b->acc_w, b->w[4], b->acc_n, b->n[4]);
}

/* 수면 스캔라인 시프트: 플래시 32 B 사인 LUT, amp 0..2, 홀짝 인터레이스, SC_L_MID만 이동 */
static const int8_t SC_WAVE_LUT[32] = {
     0,  25,  49,  71,  90, 106, 117, 125,
   127, 125, 117, 106,  90,  71,  49,  25,
     0, -25, -49, -71, -90,-106,-117,-125,
  -127,-125,-117,-106, -90, -71, -49, -25,
};
static void sc_art_shear_mid(uint8_t *fb, const uint8_t *bg, int y0, int y1, int phase, int amp, uint8_t c0, int odd)
{
    int y, x;
    if (amp <= 0)
        return;
    if (amp > 2)
        amp = 2;
    if (y0 < 0)
        y0 = 0;
    if (y1 > R8_H)
        y1 = R8_H;
    odd &= 1;
    for (y = y0; y < y1; y++) {
        int v, s;
        uint8_t *row;
        const uint8_t *brow;
        if ((y & 1) != odd)
            continue;
        v = (int)SC_WAVE_LUT[(y * 3 + phase) & 31];
        s = (v * amp + (v > 0 ? 63 : v < 0 ? -63 : 0)) / 127;
        if (!s)
            continue;
        row = fb + y * R8_W;
        brow = bg + y * R8_W;
        for (x = 0; x < R8_W; x++) {
            int sx = x - s;
            uint8_t c;
            if ((unsigned)sx >= (unsigned)R8_W)
                continue;
            c = brow[sx];
            if (sc_art_layer(c, c0) == SC_L_MID && sc_art_layer(row[x], c0) == SC_L_MID)
                row[x] = c;
        }
    }
}

/* 투명 RLE 스프라이트 블리터: 바이트 (run << 3) | (idx & 7).
 * idx == 0 투명 건너뜀, idx 1..7 -> pal_base + idx - 1.
 * max_layer >= 0 이면 목적지 픽셀의 sc_art_layer(r8_fb.px[k], art_c0) > max_layer 인 곳은 가림(건너뜀).
 * 정적 RAM 0 B, 0..R8_W-1 / 0..R8_H-1 안전 클리핑. */
static void sc_spr_blit_rle(const uint8_t *rle, int rle_len, int w, int h, int x0, int y0,
                            uint8_t pal_base, int flip_x, int max_layer, uint8_t art_c0)
{
    int i = 0, sx = 0, sy = 0;
    if (!rle || rle_len <= 0 || w <= 0 || h <= 0)
        return;
    while (i < rle_len && sy < h) {
        uint8_t b = rle[i++];
        int run = (int)(b >> 3);
        int idx = (int)(b & 7u);
        if (run <= 0)
            continue;
        if (idx == 0) {
            sx += run;
            while (sx >= w) {
                sx -= w;
                sy++;
            }
            continue;
        }
        {
            uint8_t col = (uint8_t)(pal_base + (uint8_t)(idx - 1));
            while (run-- > 0 && sy < h) {
                int dx = x0 + (flip_x ? (w - 1 - sx) : sx);
                int dy = y0 + sy;
                if ((unsigned)dx < (unsigned)R8_W && (unsigned)dy < (unsigned)R8_H) {
                    int k = dy * R8_W + dx;
                    if (max_layer < 0 || sc_art_layer(r8_fb.px[k], art_c0) <= max_layer)
                        r8_fb.px[k] = col;
                }
                if (++sx >= w) {
                    sx = 0;
                    sy++;
                }
            }
        }
    }
}

static const uint16_t SC_SPR_RLE_SZ[SC_SPR_N] = {
    (uint16_t)(sizeof SC_SPR_RLE_SEA_BOAT),
    (uint16_t)(sizeof SC_SPR_RLE_SNOW_BERRY),
    (uint16_t)(sizeof SC_SPR_RLE_AU_BOAT),
    (uint16_t)(sizeof SC_SPR_RLE_WO_RIDER),
};

/* 스프라이트 팔레트(nc색)에 워시/밤 색조 적용. protect_last != 0이면 마지막 색(주홍 열매/등불)의 밤 틴트를 0.15배로 억제 */
SC_SMALL static void sc_spr_pal(int id, uint8_t pal_base, uint32_t wash_rgb, float wash_amt,
                                uint32_t night_rgb, float night_amt, int protect_last)
{
    const sc_spr_t *sp;
    float wa, na, pna;
    int k;
    if (id < 0 || id >= SC_SPR_N)
        return;
    sp = &SC_SPR[id];
    wa = sc_q16(wash_amt);
    na = sc_q16(night_amt);
    pna = sc_q16(night_amt * 0.15f);
    for (k = 0; k < (int)sp->nc; k++) {
        const uint8_t *rgb = sp->pal + k * 3;
        uint32_t c = ((uint32_t)rgb[0] << 16) | ((uint32_t)rgb[1] << 8) | (uint32_t)rgb[2];
        float kna = (protect_last && k == (int)sp->nc - 1) ? pna : na;
        c = r8_mix(c, wash_rgb, wa);
        c = r8_mix(c, night_rgb, kna);
        r8_pal_set((int)pal_base + k, c);
    }
}

/* RLE 히어로 스프라이트의 지정 프레임을 (x0, y0)에 그림 */
SC_SMALL static void sc_spr_draw(int id, int frame, int x0, int y0, uint8_t pal_base,
                                 int flip_x, int max_layer, uint8_t art_c0)
{
    const sc_spr_t *sp;
    int off, end;
    if (id < 0 || id >= SC_SPR_N)
        return;
    sp = &SC_SPR[id];
    if (frame < 0)
        frame = 0;
    if (frame >= (int)sp->nframe)
        frame = (int)sp->nframe - 1;
    off = (int)sp->frame_off[frame];
    end = (frame + 1 < (int)sp->nframe) ? (int)sp->frame_off[frame + 1] : (int)SC_SPR_RLE_SZ[id];
    sc_spr_blit_rle(sp->rle + off, end - off, (int)sp->w, (int)sp->h, x0, y0, pal_base, flip_x, max_layer, art_c0);
}
