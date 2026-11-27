/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Spring Willow: a spring hillside in ink, after the idea of Kim Hong-do's "Listening to an
 * oriole on horseback" (마상청앵도: a scholar on a donkey stops on his way to listen to an oriole in a willow; nothing
 * of it copied but the idea). A pair of orioles sing in the willow and answer each other, its strands sway in the
 * gusts, a scholar comes along the path on his donkey, its bell sounding, and stops to listen when they sing; at
 * night a scops owl calls from the hills. Each heard, a blot of ink (a song: a ring of vermilion). Included by ui.c.
 *
 *   the day     wo.day: 0 dawn, 0.25 noon, 0.5 dusk, 0.75 midnight (the host's dayat: the same); Natural goes round in
 *               30 minutes, a mood holds its own time (sc_glide)
 *   the knobs   as the Sunset Sea's; its own two Birds and Gusts (ui.c AMB_AT puts them on the Music page) */

enum { WO_K_MOOD, WO_K_ACT, WO_K_TONE, WO_K_SPACE, WO_K_NOTES, WO_K_DRONE, WO_K_WIND, WO_K_WATER, WO_K_WINDIS,
       WO_K_WATERIS, WO_K_ECHO, WO_K_WARMTH, WO_K_BIRDS, WO_K_GUSTS, WO_K_PHRASE, WO_K_TIDE };
#define WO_NTONE 4
static const uint8_t WO_TONE_SLOT[WO_NTONE] = {FM_ENG_SLOT + FM_ES_GAYAGEUM, FM_P_HARP, ZN_DROP, ZN_MALLET};
static const char *const WO_TONE_NAME[WO_NTONE] = {"Gaya", "Harp", "Drop", "Mallet"};
static const int16_t WO_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, WO_NTONE - 1, 1, 0}, {0, 0, 0, 0},     /* Mood (Natural), Activity, Tone, Space */
    {0, 100, 1, 55}, {0, 100, 1, 30}, {0, 100, 1, 30}, {0, 100, 1, 20},       /* Notes, Drone, Wind, Water */
    {0, 3, 1, FM_AIR_BREEZE}, {0, FM_WATER_RAIN + 1, 1, FM_WATER_BROOK + 1}, {0, 100, 1, 40}, {0, 100, 1, 10},
                                                                              /* the wind's kind (the recorded breeze in
                                                                               * the leaves), the water's (a brook below
                                                                               * the path), Echo, Warmth */
    {0, 100, 1, 50}, {0, 100, 1, 40}, {0, 1, 1, 0}, {0, 100, 1, 50},          /* Birds, Gusts, Phrase, Tide */
};
/* the moods: Natural (the day going round), then four that hold their time */
#define WO_NMOOD 5
static const char *const WO_MOOD_NAME[WO_NMOOD] = {"Natural", "Morning", "Haze", "Dusk", "Night"};
static const float WO_MOOD_DAY[WO_NMOOD] = {-1.0f, 0.10f, 0.36f, 0.49f, 0.74f};
static const int8_t WO_MOOD_SCALE[WO_NMOOD] = {-1, SC_BRIGHT, SC_YO, SC_YO, SC_MINYO};
static const sc_set_t WO_MOODS[WO_NMOOD][5] = {
    {{WO_K_ACT, 30}, {WO_K_NOTES, 55}, {WO_K_DRONE, 30}, {WO_K_BIRDS, 50}, {WO_K_ECHO, 40}},
    {{WO_K_ACT, 40}, {WO_K_NOTES, 60}, {WO_K_DRONE, 25}, {WO_K_BIRDS, 75}, {WO_K_ECHO, 35}},
    {{WO_K_ACT, 25}, {WO_K_NOTES, 55}, {WO_K_DRONE, 35}, {WO_K_BIRDS, 40}, {WO_K_ECHO, 50}},
    {{WO_K_ACT, 25}, {WO_K_NOTES, 50}, {WO_K_DRONE, 40}, {WO_K_BIRDS, 30}, {WO_K_ECHO, 50}},
    {{WO_K_ACT, 18}, {WO_K_NOTES, 45}, {WO_K_DRONE, 35}, {WO_K_BIRDS, 50}, {WO_K_ECHO, 55}},
};

/* the palette's places (the open sky lowest: the sun and the moon only over it) */
enum {
    WO_C_SKY = 0,      /* WO_NB bands x 2: the paper (the morning's and the evening's wash on it), a fibre */
    WO_C_STAR = 32,    /* WO_NB: a point left unpainted in the night's wash */
    WO_C_INK = 48,     /* WO_NI: the paper at the horizon .. the darkest ink */
    WO_C_SUN = 112,    /* 6: its rim, its body's tones */
    WO_C_MOON = 118,   /* 2: sc_ink_moon's lit, its night side */
    WO_C_HALO = 120,   /* 4: its light round it */
    WO_C_SONG = 124,   /* 4: a song's ring, fresh .. fading (vermilion) */
};
#define WO_NB 16
#define WO_NI 64
#define WO_W 240
#define WO_H R8_VIEW_H
#define WO_HY 76                                      /* the far hills' foot: the sun's and the moon's horizon */
#define WO_DARK 80
#define WO_NS 64                                      /* the willow's hanging strands */
#define WO_NP 6                                       /* its perches */
#define WO_NBL 6
#define WO_NRING 4
#define WO_KLO 6
#define WO_KN 9

typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red;
    uint8_t top_amt, hor_amt, sun, stars;
} wo_key_t;
static const wo_key_t WO_KEYS[] = {   /* spring: a light haze, warm at the ends of the day; indigo at night */
    {0.00f, 0xE4DCCFu, 0x5A6080u, 0xE0B49Au, 0x22222Au, 0xD0603Cu, 110, 70, 140, 120},
    {0.08f, 0xEFEADCu, 0x9AA2B4u, 0xEEDFC6u, 0x1E1E26u, 0xD4704Au, 30, 30, 90, 0},
    {0.25f, 0xF2EEE2u, 0xA2AAB8u, 0xF0EBDDu, 0x1C1C24u, 0xD25A40u, 20, 10, 70, 0},
    {0.40f, 0xF1EADBu, 0x9C9CAEu, 0xEEDCC0u, 0x1E1C24u, 0xCE5236u, 26, 40, 110, 0},
    {0.48f, 0xEEDCC2u, 0x6A6A8Cu, 0xE8BC9Au, 0x201C26u, 0xC8382Au, 70, 60, 220, 0},
    {0.56f, 0xD4CCC6u, 0x2E3A64u, 0xB67A7Eu, 0x161A2Cu, 0xB43830u, 150, 110, 180, 80},
    {0.66f, 0xD2D0CAu, 0x1A2244u, 0x3A4670u, 0x0C1020u, 0xA03430u, 205, 175, 40, 220},
    {0.75f, 0xD8D6CEu, 0x121A36u, 0x2A345Cu, 0x080C1Au, 0xA03430u, 220, 195, 0, 255},
    {0.92f, 0xD8D4CCu, 0x1C2446u, 0x5E5478u, 0x0C1020u, 0xB04030u, 200, 150, 60, 190},
};
#define WO_NKEY ((int)(sizeof WO_KEYS / sizeof WO_KEYS[0]))

typedef struct {
    float x, y, r, amt, t, life;
    uint32_t salt;
} wo_blot_t;
typedef struct {
    float x, y, t;                                    /* a song's ring: where, how old (t < 0: none) */
} wo_ring_t;
typedef struct {
    float x, y;                                       /* where it is now */
    float fx, fy, tx, ty, fly;                        /* a flight: from, to, 0..1 (< 0: perched) */
    int8_t at;                                        /* its perch */
    float sing_next;                                  /* seconds to its next song */
} wo_bird_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t;
    sc_clock_t clk;
    sc_glide_t glide;
    sc_moon_t mn;
    int16_t side;                                     /* the willow's side (1 right) */
    int16_t tx, ty, th;                               /* its trunk's foot, its height */
    float px[WO_NP], py[WO_NP];                       /* its perches */
    int16_t sx[WO_NS], sy[WO_NS], sl[WO_NS];          /* its strands: where each hangs from, its length */
    uint8_t gtop[WO_W];                               /* the slope's top row in each column */
    float path0, path1;                               /* the path's row at the left edge and the right */
    float night, sun_e, moon_up, moon_x, moon_y, moon_seen;
    float gust, sway, swell_want, gust_was;
    float rx, ride_next, stop, bell_next, step;       /* the rider: where (< -40: away), coming again, stopped to
                                                       * listen (s left), his donkey's bell, its stride */
    float rest, pace;                                 /* no stopping again till it is 0 (s); his speed 0..1 */
    int8_t rdir;                                      /* his way (1 to the right) */
    float owl_next;
    wo_bird_t b[2];
    wo_ring_t rg[WO_NRING];
    wo_blot_t bl[WO_NBL];
    uint32_t songs, answers, bells, swells, owls, keys;   /* (counted, for the tests) */
} wo;

/* ---------------------------------------------------------------- picture --- */
static float wo_path_at(float x) { return wo.path0 + (wo.path1 - wo.path0) * x * (1.0f / (float)WO_W); }

static void wo_palette(void)
{
    const wo_key_t *a = &WO_KEYS[WO_NKEY - 1], *b = &WO_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, sa, st, glow;
    uint32_t paper, top, hor, ink, red, lit, band[WO_NB], base, c;
    int i, j;
    for (i = 0; i + 1 < WO_NKEY; i++)
        if (wo.day >= WO_KEYS[i].day && wo.day < WO_KEYS[i + 1].day) {
            a = &WO_KEYS[i];
            b = &WO_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (wo.day >= WO_KEYS[WO_NKEY - 1].day) {
        a = &WO_KEYS[WO_NKEY - 1];
        b = &WO_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((wo.day < da ? wo.day + 1.0f : wo.day) - da) / (db - da));
    paper = r8_mix(a->paper, b->paper, u);
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
    red = r8_mix(a->red, b->red, u);
#define WO_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = WO_LERP(top_amt);
    ha = WO_LERP(hor_amt);
    sa = WO_LERP(sun);
    st = WO_LERP(stars);
#undef WO_LERP
    wo.night = st;
    glow = sc_smooth((sa - 0.45f) * 2.5f) * (1.0f - st);
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);
    for (i = 0; i < WO_NB; i++) {
        float v = (float)i / (float)(WO_NB - 1), tw = 0.7f + 0.2f * fm_sin_turns(wo.t * 0.23f + (float)i * 0.37f) +
                                                              0.1f * fm_sin_turns(wo.t * 0.61f + (float)i * 0.83f);   /* (two periods: the bands not as one) */
        c = r8_mix(paper, r8_mix(top, hor, v), ta + (ha - ta) * v);
        band[i] = c;
        r8_pal_set(WO_C_SKY + i * 2, c);
        r8_pal_set(WO_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.05f));
        r8_pal_set(WO_C_STAR + i, r8_mix(c, lit, st * tw * (v < 0.8f ? 0.85f : 0.35f)));
    }
    base = r8_mix(paper, band[WO_NB - 1], 0.45f + 0.55f * st);   /* (the land's paper: the haze's colour only a little by
                                                       * day, the night's wash at night) */
    (void)glow;
    r8_pal_set(WO_C_SUN, r8_mix(r8_mix(band[12], red, sa), 0x902418u, 0.2f * sa));
    for (j = 0; j < 5; j++)
        r8_pal_set(WO_C_SUN + 1 + j, r8_mix(band[12], r8_mix(red, paper, 0.07f * (float)j), sa));
    i = (int)(wo.moon_y * (float)(WO_NB - 1) / (float)WO_HY);
    i = i < 0 ? 0 : i > WO_NB - 1 ? WO_NB - 1 : i;
    r8_pal_set(WO_C_MOON, r8_mix(band[i], lit, wo.moon_up));   /* (rising, setting: out of the sky's own tone, not at once) */
    r8_pal_set(WO_C_MOON + 1, r8_mix(band[i], lit, 0.07f * wo.moon_up));
    for (j = 0; j < 4; j++)
        r8_pal_set(WO_C_HALO + j, r8_mix(band[i], r8_mix(band[7], paper, (0.3f - 0.07f * (float)j) * st), wo.moon_up));
    r8_pal_ramp(WO_C_INK, WO_NI, base, ink);
    for (j = 0; j < 4; j++)                           /* a song's ring: vermilion by day, the paper's light by night */
        r8_pal_set(WO_C_SONG + j, r8_mix(base, r8_mix(red, lit, st), 0.75f - 0.23f * (float)j));
    r8_pal_commit(0xFFFFFFu, 0, 0);
}

/* the picture's own places, from its seed: the willow's side and place, the slope, the path */
SC_SMALL static void wo_place(void)
{
    uint32_t h = wo.seed * 2654435761u;
    int32_t x;
    wo.side = (h >> 27 & 1u) ? 1 : -1;
    wo.path0 = 92.0f + (float)(h >> 3 & 7u);
    wo.path1 = wo.path0 + 22.0f + (float)((h >> 7 & 15u) * 3u / 4u);   /* (at most row 132: the rider in the picture) */
    if (wo.side < 0) {                                /* (the slope falls toward the willow's side) */
        float k = wo.path0;
        wo.path0 = wo.path1;
        wo.path1 = k;
    }
    for (x = 0; x < WO_W; x++)
        wo.gtop[x] = (uint8_t)fm_minf(wo_path_at((float)x) - 4.0f - 3.0f * sc_noise2((float)x * 0.05f, 1.0f, 160, wo.seed),
                                      (float)(WO_H - 1));
    wo.tx = (int16_t)(wo.side > 0 ? 160 + (int)(h >> 12 & 31u) : 50 + (int)(h >> 12 & 31u));
    wo.ty = (int16_t)(wo.gtop[wo.tx] + 2);
    wo.th = (int16_t)(78 + (int)(h >> 17 & 15u));
}

/* the sky: the paper and the wash's bands, stars to be left in the night's, a wisp or two of haze */
SC_SMALL static void wo_sky(void)
{
    int32_t x, y, i;
    uint8_t *px = r8_bg.px;
    for (y = 0; y < WO_H; y++) {
        int32_t f = (y > WO_HY ? WO_HY : y) * (WO_NB - 1) * 16 / WO_HY;
        for (x = 0; x < WO_W; x++) {
            int32_t b = (f >> 4) + sc_mott(x, y, f & 15, wo.seed);
            px[y * WO_W + x] = (uint8_t)(WO_C_SKY + (b > WO_NB - 1 ? WO_NB - 1 : b) * 2 + sc_fibre(x, y, wo.seed));
        }
    }
    for (i = 0; i < 80; i++) {
        float v = sc_frand();
        y = (int32_t)((float)WO_HY * 0.75f * v * v);
        x = (int32_t)(sc_frand() * (float)WO_W);
        r8_pset(&r8_bg, x, y, (uint8_t)(WO_C_STAR + y * (WO_NB - 1) / WO_HY));
    }
}

/* far hills: two pale washes fading into the spring haze; the slope: a light wash from its brow, the path along it
 * left as the paper, dots of new grass below it */
SC_SMALL static void wo_land(void)
{
    int32_t l, x, i;
    for (l = 0; l < 2; l++)
        for (x = 0; x < WO_W; x++) {
            float r = 1.0f - fm_fabsf(2.0f * sc_noise2((float)x * (1.0f / (70.0f - 25.0f * (float)l)), (float)l * 4.0f, 161, wo.seed) - 1.0f),
                  top = (float)(58 + 10 * l) - (12.0f - 3.0f * (float)l) * r;
            sc_wash(x, top, WO_HY + 6 * l + 4, l ? 0.2f : 0.11f, 16.0f, 0.4f, WO_C_INK, WO_NI, wo.seed);
        }
    for (x = 0; x < WO_W; x++) {                      /* the slope */
        float p = wo_path_at((float)x);
        sc_wash(x, (float)wo.gtop[x], WO_H + 8, 0.3f, 60.0f, 0.5f, WO_C_INK, WO_NI, wo.seed);
        sc_ink(r8_bg.px + wo.gtop[x] * WO_W + x, x, wo.gtop[x], 0.45f, WO_C_INK, WO_NI, wo.seed);
        for (i = (int32_t)p + 3; i < (int32_t)p + 11 && i < WO_H; i++)   /* the path: the paper, a dry edge below */
            r8_bg.px[i * WO_W + x] = (uint8_t)(WO_C_INK + (i == (int32_t)p + 10 ? 10 : 1 + sc_mott(x, i, 6, wo.seed)));
    }
    for (i = 0; i < 70; i++) {                        /* new grass: short strokes, dots */
        float x0 = sc_frand() * (float)WO_W, y0 = wo_path_at(x0) + 13.0f + sc_frand() * 30.0f;
        sc_stroke(&r8_bg, x0, y0, x0 + (sc_frand() - 0.5f) * 3.0f, y0 - 2.0f - 2.0f * sc_frand(), 0.5f, 0.35f,
                  0.35f + 0.2f * sc_frand(), 0.2f, WO_C_INK, WO_NI, wo.seed);
    }
    for (i = 0; i < 40; i++) {                        /* above the path, toward the brow */
        float x0 = sc_frand() * (float)WO_W, y0 = (float)wo.gtop[(int32_t)x0] + 1.0f + sc_frand() * 5.0f;
        sc_stroke(&r8_bg, x0 - 1.0f, y0, x0 + 1.0f, y0 + 0.2f, 0.5f, 0.4f, 0.35f, 0.0f, WO_C_INK, WO_NI, wo.seed);
    }
}

/* the willow: a gnarled trunk, its crown's limbs reaching up and out (its strands, hanging from them, are drawn each
 * frame: they sway); its perches on the limbs; where the strands hang from. Its own randomness (draw 0: the places
 * alone, the same) */
SC_SMALL static void wo_willow(int draw)
{
    uint32_t keep = sc_rnd_state;
    float x = (float)wo.tx + 0.5f, y = (float)wo.ty, h = (float)wo.th, lean = -(float)wo.side, cx[4], cy[4];
    int k, i;
    sc_seed(wo.seed * 2246822519u + 19u);
    cx[0] = x;
    cy[0] = y;
    for (k = 1; k < 4; k++) {
        float t = (float)k / 3.0f;
        cx[k] = x + lean * (4.0f * t - 6.0f * t * t) + (sc_frand() - 0.5f) * 2.0f;
        cy[k] = y - h * 0.55f * t;
    }
    for (k = 0; draw && k < 3; k++)
        sc_stroke(&r8_bg, cx[k], cy[k], cx[k + 1], cy[k + 1], 2.2f - 0.4f * (float)k, 1.9f - 0.4f * (float)k, 0.85f, 0.25f,
                  WO_C_INK, WO_NI, wo.seed);
    for (i = 0; i < 6; i++) {                         /* the limbs from the crown, up and out, a fork at each end */
        float a = -0.85f + 1.7f * (float)i / 5.0f, len = h * (0.32f + 0.14f * sc_frand()),
              ex = cx[3] + a * len * 0.9f, ey = cy[3] - len * (0.95f - 0.35f * a * a);
        if (draw) {
            sc_stroke(&r8_bg, cx[3], cy[3], ex, ey, 1.0f, 0.45f, 0.8f, 0.2f, WO_C_INK, WO_NI, wo.seed);
            sc_stroke(&r8_bg, ex, ey, ex + a * 8.0f + 3.0f, ey - 5.0f, 0.45f, 0.3f, 0.7f, 0.2f, WO_C_INK, WO_NI, wo.seed);
        }
        if (i < WO_NP) {
            wo.px[i] = cx[3] + (ex - cx[3]) * 0.92f;
            wo.py[i] = cy[3] + (ey - cy[3]) * 0.92f - 1.0f;
        }
    }
    for (i = 0; i < WO_NS; i++) {                     /* the strands: from along the limbs, longer from the top */
        float a = -0.95f + 1.9f * sc_frand(), u = 0.35f + 0.65f * sc_frand(), len = h * (0.36f + 0.1f * sc_frand());
        wo.sx[i] = (int16_t)(cx[3] + a * len * 0.9f * u);
        wo.sy[i] = (int16_t)(cy[3] - len * (0.95f - 0.35f * a * a) * u);
        wo.sl[i] = (int16_t)(12.0f + 34.0f * sc_frand() * (1.0f - 0.4f * fm_fabsf(a)));
    }
    sc_rnd_state = keep;
}

SC_SMALL static void wo_background(void)
{
    uint32_t keep = sc_rnd_state;
    sc_seed(wo.seed * 2246822519u + 7u);
    wo_sky();
    wo_land();
    wo_willow(1);
    sc_rnd_state = keep;
}

static uint8_t wo_inked(uint8_t c, float d, int32_t x, int32_t y)
{
    uint8_t p = c;
    if (c >= WO_C_INK && c < WO_C_INK + WO_NI)
        sc_ink(&p, x, y, d, WO_C_INK, WO_NI, wo.seed);
    else if (c < WO_C_INK) {                          /* (over the sky: as ink on its paper) */
        p = WO_C_INK;
        sc_ink(&p, x, y, d, WO_C_INK, WO_NI, wo.seed);
        if (p == WO_C_INK)
            p = c;
    }
    return p;
}

static void wo_put(int32_t x, int32_t y, float d)    /* ink d at (x, y) on the frame (whatever is there) */
{
    uint8_t *p;
    if (x < 0 || x >= WO_W || y < 0 || y >= WO_H)
        return;
    p = r8_fb.px + y * WO_W + x;
    *p = wo_inked(*p, d, x, y);
}

static void wo_bird_draw(const wo_bird_t *b, int sing)   /* an oriole: a small dark body, its tail, its beak (open) */
{
    int32_t x = (int32_t)b->x, y = (int32_t)b->y, k, f = b->fly >= 0.0f ? (b->tx > b->fx ? 1 : -1) : (x < wo.tx ? 1 : -1);
    if (b->fly >= 0.0f) {                             /* flying: wings up and down */
        int wing = ((int32_t)(wo.t * 14.0f) & 1) ? -2 : 1;
        for (k = -3; k <= 3; k++)
            wo_put(x + k, y + (k < 0 ? -k : k) * wing / 3, 0.7f);
        wo_put(x, y, 0.9f);
        return;
    }
    y -= sing && ((int32_t)(wo.t * 7.0f) & 1);        /* (it bobs as it sings) */
    for (k = -2; k <= 2; k++) {
        wo_put(x + k, y, 0.95f);
        wo_put(x + k, y - 1, k > -2 && k < 2 ? 0.95f : 0.0f);
        wo_put(x + k, y + 1, k > -2 && k < 1 ? 0.8f : 0.0f);
    }
    wo_put(x + 2 * f, y - 2, 0.95f);                  /* its head */
    wo_put(x + f, y - 2, 0.95f);
    wo_put(x - 3 * f, y + 1, 0.7f);                   /* its tail */
    wo_put(x - 4 * f, y + 2, 0.5f);
    wo_put(x + 3 * f, y - 1, 0.9f);                   /* its beak, open as it sings */
    if (sing)
        wo_put(x + 4 * f, y - 2, 0.7f);
}

/* the rider: a scholar in his hat on a donkey, a boy leading it; the legs step as they go */
static void wo_rider_draw(void)
{
    int32_t x = (int32_t)wo.rx, y = (int32_t)wo_path_at(wo.rx) + 8, k, f = wo.rdir,
            st = wo.pace <= 0.0f ? 0 : ((int32_t)(wo.step * 2.0f) & 1), st2 = wo.pace <= 0.0f ? 0 : ((int32_t)(wo.step * 0.9f) & 1);
    float d = 0.75f + 0.1f * wo.night;
    for (k = -6; k <= 5; k++) {                       /* the donkey: its body, its legs, its neck and head */
        wo_put(x + k * f, y - 4, d);
        wo_put(x + k * f, y - 3, d);
        if (k > -6 && k < 5)
            wo_put(x + k * f, y - 5, d * 0.9f);
    }
    for (k = 0; k < 4; k++) {
        wo_put(x - 5 * f + (st ? 1 : 0), y - 2 + k, d);
        wo_put(x - 3 * f - (st ? 1 : 0), y - 2 + k, d);
        wo_put(x + 2 * f + (st ? 1 : 0), y - 2 + k, d);
        wo_put(x + 4 * f - (st ? 1 : 0), y - 2 + k, d);
    }
    for (k = 0; k < 4; k++)
        wo_put(x + (6 + k / 2) * f, y - 5 - k, d);
    k = st2;                                          /* (its head nods as it walks) */
    wo_put(x + 8 * f, y - 9 + k, d);
    wo_put(x + 9 * f, y - 9 + k, d);
    wo_put(x + 6 * f, y - 10 + k, d * 0.8f);          /* an ear */
    for (k = 0; k < 7; k++) {                         /* the scholar: his robe, his hat's brim and crown */
        wo_put(x, y - 6 - k, d);
        wo_put(x - f, y - 6 - k, k < 5 ? d * 0.8f : 0.0f);
    }
    for (k = -3; k <= 3; k++)
        wo_put(x + k, y - 14, d);
    wo_put(x, y - 15, d);
    wo_put(x, y - 16, d);
    wo.stop > 0.0f ? wo_put(x + f, y - 13, d) : wo_put(x + f, y - 12, d);   /* (his head turned up to listen) */
    for (k = 0; k < 6; k++)                           /* the boy ahead, leading (his legs apart on a stride) */
        wo_put(x + 14 * f + (k < 2 && st ? 1 : 0), y - k, d * 0.9f);
    if (st)
        wo_put(x + 14 * f - 1, y, d * 0.9f);
    wo_put(x + 13 * f, y - 6, d);
    wo_put(x + 15 * f, y - 6, d);
    wo_put(x + 14 * f, y - 7, d);
    for (k = 1; k < 4; k++)                           /* the rope */
        wo_put(x + (9 + k) * f, y - 8 + k, d * 0.5f);
}

static void wo_draw(void)
{
    int32_t i, k;
    r8_copy(&r8_fb, &r8_bg);
    if (wo.sun_e > -0.25f)
        sc_ink_sun((float)(wo.side > 0 ? 64 : 176), (float)WO_HY - 6.0f - wo.sun_e * 50.0f, 10.0f,
                   0.82f + 0.18f * sc_smooth(wo.sun_e * 6.0f), WO_C_SUN, 6, WO_C_INK, 64, wo.seed);   /* (it sets behind the far hills) */
    if (wo.moon_up > 0.0f)
        wo.moon_seen = sc_ink_moon(&wo.mn, wo.moon_x, wo.moon_y, WO_C_INK, WO_C_MOON, WO_C_HALO, 4, wo.seed);
    for (i = 0; i < WO_NS; i++) {                     /* the strands: hanging, swaying with the wind, leaves along them */
        float ph = (float)(i & 3) * 0.05f - (float)wo.sx[i] * 0.011f, sw =   /* (by its place: the wind passing across) */ wo.sway * (0.6f + 0.4f * fm_sin_turns(wo.t * 0.13f + ph)) +
                                               0.8f * fm_sin_turns(wo.t * 0.21f + ph * 1.7f);
        int32_t n = wo.sl[i];
        float out = wo.sx[i] < wo.tx ? -1.0f : 1.0f;  /* (the outer strands arc out before they fall) */
        for (k = 0; k < n; k++) {
            float u = (float)k / (float)n;
            int32_t x = wo.sx[i] + (int32_t)(sw * u * u * 6.0f + out * 4.0f * fm_sqrtf(u)), y = wo.sy[i] + k;
            if (((sc_hash(i, k, 162, wo.seed) >> 29) == 0) && k > 2)
                continue;                             /* (the brush lifting: gaps) */
            wo_put(x, y, 0.22f + 0.16f * (1.0f - u));
            if ((k % 3) == 1)                         /* a leaf: a short dash aside */
                wo_put(x + ((i & 1) ? 1 : -1), y + 1, 0.2f);
        }
    }
    if (wo.sway > 1.5f)                               /* a gust: a few leaves torn off downwind (from the clock: no state) */
        for (i = 0; i < 10; i++) {
            float c = wo.t * (0.3f + 0.02f * (float)i) + (float)i * 0.37f, u = c - fm_floorf(c),
                  d = 0.7f * sc_smooth((wo.sway - 1.5f) * 3.0f) * (1.0f - u);
            uint32_t h = sc_hash(i, (int32_t)c, 164, wo.seed);
            int32_t s = (int32_t)(h % (uint32_t)WO_NS), x = wo.sx[s] + (int32_t)(u * (50.0f + (float)(h >> 8 & 31u))),
                    y = wo.sy[s] + wo.sl[s] / 2 + (int32_t)(u * u * (float)(8 + (h >> 13 & 15u)) + 3.0f * fm_sin_turns(u * 2.0f + (float)i * 0.3f));
            wo_put(x, y, d);
            wo_put(x + 1, y + ((h >> 17 & 1u) ? 1 : 0), d * 0.8f);
        }
    for (i = 0; i < WO_NRING; i++)                    /* a song's ring, spreading from the bird */
        if (wo.rg[i].t >= 0.0f) {
            float u = 1.0f - wo.rg[i].t * (1.0f / 1.5f), r = 4.0f + 24.0f * (1.0f - u * u), n = 10.0f + r * 6.0f;   /* (slowing as it spreads) */
            int32_t tone = (int32_t)(wo.rg[i].t * 2.66f);
            for (k = 0; k < (int32_t)n; k++) {
                float a = (float)k / n;
                int32_t x = (int32_t)(wo.rg[i].x + r * fm_sin_turns(a + 0.25f)), y = (int32_t)(wo.rg[i].y + r * 0.8f * fm_sin_turns(a));
                if (x >= 0 && x < WO_W && y >= 0 && y < WO_H && (k & 1))
                    r8_fb.px[y * WO_W + x] = (uint8_t)(WO_C_SONG + (tone > 3 ? 3 : tone));
            }
        }
    for (i = 0; i < 2; i++)
        wo_bird_draw(&wo.b[i], wo.rg[i].t >= 0.0f && wo.rg[i].t < 0.5f);
    if (wo.rx > -30.0f && wo.rx < (float)WO_W + 30.0f)
        wo_rider_draw();
    for (i = 0; i < WO_NBL; i++) {
        const wo_blot_t *b = &wo.bl[i];
        float k2;
        if (b->t < 0.0f)
            continue;
        k2 = b->t / b->life;
        sc_blot(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k2) * 1.4f)), 0.5f, b->amt * (1.0f - k2) * (1.0f - k2),
                b->salt, wo_inked);
    }
}

/* ------------------------------------------------------------------ world --- */
static void wo_blot(float x, float y, float r, float amt, float life)
{
    int i, k = 0;
    wo_blot_t *b;
    for (i = 0; i < WO_NBL; i++) {
        if (wo.bl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (wo.bl[i].t > wo.bl[k].t)
            k = i;
    }
    b = &wo.bl[k];
    b->x = x;
    b->y = y;
    b->r = r;
    b->amt = amt;
    b->t = 0.0f;
    b->life = life;
    b->salt = sc_hash((int32_t)wo.songs, (int32_t)wo.bells, (int32_t)wo.keys, wo.seed);
}

static void wo_light(void)
{
    float n = (wo.day - 0.53f) * (1.0f / 0.44f);
    wo.sun_e = fm_sin_turns(wo.day);
    wo.moon_up = n > 0.0f && n < 1.0f ? sc_smooth(n * 8.0f) * sc_smooth((1.0f - n) * 8.0f) : 0.0f;
    wo.moon_x = (wo.side > 0 ? 30.0f : 60.0f) + 150.0f * n;
    wo.moon_y = (float)WO_HY + 20.0f - fm_sin_turns(n * 0.5f) * 70.0f;
}

/* a song: the bird's call phrase on the High track, a ring of vermilion, a blot; the other may answer; the rider stops
 * to listen. strength 0..1 */
static void wo_sing(int i, float strength)
{
    wo_bird_t *b = &wo.b[i];
    cd_bird(b->x * (1.0f / 240.0f), strength);
    wo.rg[i].x = b->x;
    wo.rg[i].y = b->y;
    wo.rg[i].t = 0.0f;
    wo_blot(b->x, b->y + 2.0f, 6.0f, 0.4f, 2.5f);
    wo.songs++;
    if (wo.rx > 0.0f && wo.rx < (float)WO_W) {
        float s = 4.0f + 2.0f * sc_frand();           /* (drawn each song as before: the songs' randomness as it was) */
        if (wo.rest <= 0.0f) {                        /* (then on his way 15..20 s whatever they sing: he never got far) */
            wo.stop = s;
            wo.rest = s * 3.5f + 5.0f;
        }
    }
    if (sc_frand() < 0.6f) {                          /* (an answer, soon: the other one) */
        wo.b[1 - i].sing_next = fm_minf(wo.b[1 - i].sing_next, 1.2f + 0.8f * sc_frand());
        wo.answers++;
    }
}

static void wo_birds(float dt)
{
    int i;
    float rate = (0.3f + 0.014f * (float)wo.kv[WO_K_BIRDS]) * (0.4f + 0.012f * (float)wo.kv[WO_K_ACT]);
    for (i = 0; i < WO_NRING; i++)
        if (wo.rg[i].t >= 0.0f && (wo.rg[i].t += dt * 0.6f) > 1.5f)
            wo.rg[i].t = -1.0f;
    for (i = 0; i < 2; i++) {
        wo_bird_t *b = &wo.b[i];
        if (b->fly >= 0.0f) {                         /* in flight: an arc to its next perch */
            float u;
            b->fly += dt * 0.7f;
            u = sc_smooth(fm_minf(b->fly, 1.0f));
            b->x = b->fx + (b->tx - b->fx) * u;
            b->y = b->fy + (b->ty - b->fy) * u - 10.0f * fm_sin_turns(u * 0.5f);
            if (b->fly >= 1.0f)
                b->fly = -1.0f;
            continue;
        }
        b->x = wo.px[b->at];
        b->y = wo.py[b->at] - 2.0f;
        if (wo.night > 0.5f || wo.kv[WO_K_BIRDS] == 0)
            continue;                                 /* (asleep at night) */
        if ((b->sing_next -= dt * rate) > 0.0f)
            continue;
        b->sing_next = 6.0f + 8.0f * sc_frand();
        if (sc_frand() < 0.2f) {                      /* now and then it flies to another perch instead */
            int to = (int)(sc_rnd() % (uint32_t)WO_NP);
            while (to == wo.b[1 - i].at || to == b->at)   /* (neither perch taken: two of the six) */
                to = (to + 1) % WO_NP;
            b->fx = b->x;
            b->fy = b->y;
            b->tx = wo.px[to];
            b->ty = wo.py[to] - 2.0f;
            b->at = (int8_t)to;
            b->fly = 0.0f;
            continue;
        }
        wo_sing(i, 0.5f + 0.4f * sc_frand());
    }
}

/* the rider: comes along the path now and then by day, a little over a minute to cross; his donkey's bell sounds as it
 * walks (a note on the accent track), and he stops to listen when they sing */
static void wo_ride(float dt)
{
    if (wo.rx < -40.0f) {
        if ((wo.ride_next -= dt) > 0.0f || wo.night > 0.4f)
            return;
        wo.rdir = (int8_t)((sc_rnd() & 1u) ? 1 : -1);
        wo.rx = wo.rdir > 0 ? -25.0f : (float)WO_W + 25.0f;
        wo.bell_next = 1.0f;
        wo.pace = 1.0f;
        wo.rest = 0.0f;
        return;
    }
    wo.rest -= dt;
    if (wo.stop > 0.0f)
        wo.stop -= dt;
    wo.pace = fm_clampf(wo.pace + (wo.stop > 0.0f ? -2.0f : 2.0f) * dt, 0.0f, 1.0f);   /* (half a second to slow, to start) */
    if (wo.pace <= 0.0f)
        return;
    dt *= wo.pace;
    wo.rx += (float)wo.rdir * dt * 4.0f;
    wo.step += dt;
    if ((wo.bell_next -= dt) <= 0.0f) {
        wo.bell_next = 2.2f + 1.6f * sc_frand();
        if (cd_note(wo.rx * (1.0f / 240.0f), 0.3f, 1600, 3))
            wo.bells++;
    }
    if (wo.rx < -30.0f || wo.rx > (float)WO_W + 30.0f) {   /* gone on his way */
        wo.rx = -100.0f;
        wo.ride_next = 40.0f + 50.0f * sc_frand();
    }
}

/* the gusts: the strands sway more; one coming on, a swell (asked again a while if the conductor is busy); at night a
 * scops owl's two notes from the hills */
static void wo_weather(float dt)
{
    float g = sc_noise2(wo.t * (1.0f / 25.0f), 5.0f, 163, wo.seed), k = (float)wo.kv[WO_K_GUSTS] * 0.01f;
    wo.gust = k * sc_smooth(g * 1.6f - 0.4f);
    wo.sway += (1.0f + (0.5f + 0.015f * (float)wo.kv[WO_K_WIND]) * 2.5f * wo.gust - wo.sway) * fm_minf(dt * 1.5f, 1.0f);   /* (a knob turned: no jump) */
    if (g > 0.66f && wo.gust_was <= 0.66f && k > 0.1f)
        wo.swell_want = 8.0f;
    wo.gust_was = g;
    if (wo.swell_want > 0.0f) {
        wo.swell_want -= dt;
        if (cd_swell((float)wo.tx * (1.0f / 240.0f), 0.3f + 0.5f * k, 5000)) {
            wo.swell_want = 0.0f;
            wo.swells++;
        }
    }
    if (wo.night > 0.6f && (wo.owl_next -= dt) <= 0.0f) {
        float x = 20.0f + 200.0f * sc_frand();
        wo.owl_next = 14.0f + 16.0f * sc_frand();
        cd_run(x * (1.0f / 240.0f), -1, 2, 520, 0.35f);
        wo_blot(x, 64.0f + 8.0f * sc_frand(), 7.0f, 0.35f, 3.0f);
        wo.owls++;
    }
}

static void wo_mix(void)
{
    fm_part_level(1, wo.kv[WO_K_NOTES]);
    fm_part_level(3, wo.kv[WO_K_NOTES]);
    fm_part_level(4, sc_bass_level(4, wo.kv[WO_K_NOTES]));
    fm_part_level(5, wo.kv[WO_K_NOTES]);
    cd_drone_level(wo.kv[WO_K_DRONE]);
    fm_bed(FM_BED_WIND, wo.kv[WO_K_WIND]);
    fm_bed(FM_BED_STREAM, wo.kv[WO_K_WATERIS] > 0 ? wo.kv[WO_K_WATER] : 0);
    if (wo.kv[WO_K_WATERIS] > 0)
        fm_bed_style(FM_BED_STREAM, wo.kv[WO_K_WATERIS] - 1);
}

static void wo_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    int i;
    wo.t = sc_clock(&wo.clk, dt);
    for (i = 0; i < WO_NBL; i++)
        if (wo.bl[i].t >= 0.0f && (wo.bl[i].t += dt) > wo.bl[i].life)
            wo.bl[i].t = -1.0f;
    if (wo.hold < 0.0f) {
        float was = wo.day;
        wo.day += dt * (1.0f / 1800.0f);
        wo.day -= fm_floorf(wo.day);
        sc_glide_at(&wo.glide, wo.hold);
        if (wo.day < was) {
            sc_moon_repick(&wo.mn, 1.0f, wo.seed * 2654435761u + (uint32_t)(wo.t * 10.0f));
            cd_dawn();
        }
    } else {
        wo.day = sc_glide(&wo.glide, wo.day, wo.hold, dt);
    }
    wo_light();
    cd_step(dt_ms);
    cd_light(wo.day > 0.05f && wo.day < 0.2f ? SC_BRIGHT : wo.day >= 0.2f && wo.day < 0.56f ? SC_YO : SC_MINYO);
    wo_weather(dt);
    wo_birds(dt);
    wo_ride(dt);
    sc_tone(2, -0.3f + 1.4f * wo.gust);              /* (a gust: the flute's breath opens, the hum's vowel) */
    sc_tone(4, -0.2f + 0.9f * wo.gust);
    wo_palette();
}

/* the keys: a white one, an oriole sings (its note, played); a black one, the donkey's bell (its note) */
SC_SMALL static void wo_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};
    int b;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            if (sc_key_pic)
                wo_blot(12.0f + 216.0f * pos, wo_path_at(12.0f + 216.0f * pos) + 6.0f, 6.0f, 0.5f, 2.5f);
            cd_note_key(WO_KLO + BK_W[b], pos, 0.45f, 1400, 1, 0u);
            wo.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            int i = b & 1;
            if (sc_key_pic) {
                wo.rg[i].x = wo.b[i].x;
                wo.rg[i].y = wo.b[i].y;
                wo.rg[i].t = 0.0f;
                wo_blot(wo.b[i].x, wo.b[i].y + 2.0f, 8.0f, 0.55f, 2.5f);
            }
            cd_note_key(WO_KLO + b, wo.b[i].x * (1.0f / 240.0f), 0.6f, 1400, 1, 0u);
            wo.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void wo_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = WO_KNOB[i][3];
}

SC_SMALL static void wo_clear(void)                   /* (the rings, the blots: none; the birds on their perches) */
{
    int i;
    for (i = 0; i < WO_NRING; i++)
        wo.rg[i].t = -1.0f;
    for (i = 0; i < WO_NBL; i++)
        wo.bl[i].t = -1.0f;
    for (i = 0; i < 2; i++) {
        wo.b[i].at = (int8_t)(1 + 2 * i);
        wo.b[i].fly = -1.0f;
        wo.b[i].x = wo.px[wo.b[i].at];
        wo.b[i].y = wo.py[wo.b[i].at] - 2.0f;
        wo.b[i].sing_next = 2.0f + 5.0f * (float)i;
    }
}

SC_SMALL static void wo_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&wo, 0, sizeof wo);
    wo.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)
        if (WO_KNOB[i][1] > WO_KNOB[i][0] && (kv[i] < WO_KNOB[i][0] || kv[i] > WO_KNOB[i][1]))
            kv[i] = WO_KNOB[i][3];
    wo.seed = seed | 1u;
    wo_place();
    sc_moon_repick(&wo.mn, 1.0f, wo.seed * 2654435761u + 13u);
    wo_willow(0);                                     /* (the perches, before its first picture) */
    wo_clear();
    m = sc_mood_base(kv[WO_K_MOOD], WO_NMOOD);
    wo.hold = WO_MOOD_DAY[m];
    wo.day = wo.hold >= 0.0f ? wo.hold : 0.12f + 0.1f * (float)(seed % 100u) * 0.01f;   /* (Natural: a spring morning) */
    sc_glide_at(&wo.glide, wo.hold);
    sc_seed(wo.seed * 2654435761u + 11u);
    r8_dark(WO_DARK);
    wo.rx = -100.0f;
    wo.ride_next = 4.0f + 6.0f * sc_frand();
    wo.owl_next = 6.0f;
    wo.gust_was = 1.0f;
    wo_light();
    wo_palette();
    cd_init(seed);
    cd_activity((float)kv[WO_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[WO_K_ECHO] * 0.01f);
    cd_change_mode(1);
    if (m > 0)
        cd_tune(WO_MOOD_SCALE[m], 0.0f);
    cd_range(WO_KLO, WO_KN);
    fm_part_patch(1, WO_TONE_SLOT[kv[WO_K_TONE] % WO_NTONE]);   /* the orioles */
    fm_part_patch(2, FM_ENG_SLOT + FM_ES_FLUTE);      /* the drone: a flute's breath */
    fm_part_patch(3, ZN_BELL);                        /* the donkey's bell, the owl's two notes (the accent track) */
    fm_part_patch(4, FM_ENG_SLOT + FM_ES_HUM);        /* the bass, a gust's swell: a low hum */
    fm_part_patch(5, ZN_DEEP_PAD);
    fm_part_release(1, 2200);
    fm_part_release(2, 4000);
    fm_part_release(3, 3000);
    fm_part_release(4, 5000);
    fm_part_release(5, 4000);
    wo_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed(FM_BED_RAIN, 0);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 14);
    fm_bed_style(FM_BED_WIND, kv[WO_K_WINDIS]);
    cd_melody(kv[WO_K_PHRASE] == 1);
    cd_arc_amount((float)kv[WO_K_TIDE] * 0.01f);
    cd_depth_send(kv[WO_K_WARMTH]);
}

SC_SMALL static void wo_leave(void)
{
    cd_stop();
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void wo_knob(int i, int32_t e)
{
    if (i == WO_K_MOOD) {
        int m = sc_mood_base(wo.kv[WO_K_MOOD], WO_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != WO_K_SPACE)
                wo_knob(j, 0);
        cd_tune(WO_MOOD_SCALE[m], 0.0f);
        wo.hold = WO_MOOD_DAY[m];
        return;
    }
    if (i == WO_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || WO_KNOB[i][1] <= WO_KNOB[i][0])
        return;
    if (i == WO_K_WINDIS)
        sc_air_wrap(&wo.kv[i], e);
    else if (i == WO_K_TONE || i == WO_K_WATERIS || i == WO_K_PHRASE)
        sc_knob_wrap(&wo.kv[i], e, WO_KNOB[i][0], WO_KNOB[i][1]);
    else
        sc_knob_turn(&wo.kv[i], e, WO_KNOB[i][0], WO_KNOB[i][1], WO_KNOB[i][2]);
    switch (i) {
    case WO_K_ACT: cd_activity((float)wo.kv[WO_K_ACT] * 0.01f); break;
    case WO_K_TONE: fm_part_patch(1, WO_TONE_SLOT[wo.kv[WO_K_TONE] % WO_NTONE]); break;
    case WO_K_NOTES: case WO_K_DRONE: case WO_K_WIND: case WO_K_WATER: case WO_K_WATERIS: wo_mix(); break;
    case WO_K_WINDIS: fm_bed_style(FM_BED_WIND, wo.kv[WO_K_WINDIS]); break;
    case WO_K_ECHO: cd_echo_amount((float)wo.kv[WO_K_ECHO] * 0.01f); break;
    case WO_K_WARMTH: cd_depth_send(wo.kv[WO_K_WARMTH]); break;
    case WO_K_PHRASE: cd_melody(wo.kv[WO_K_PHRASE] == 1); break;
    case WO_K_TIDE: cd_arc_amount((float)wo.kv[WO_K_TIDE] * 0.01f); break;
    default: break;                                   /* (Birds, Gusts: read as the world goes) */
    }
}

SC_SMALL static void wo_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Birds", "Gusts", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != WO_K_SPACE && WO_KNOB[i][1] <= WO_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case WO_K_MOOD: copy_str(val, WO_MOOD_NAME[sc_mood_base(wo.kv[WO_K_MOOD], WO_NMOOD)], 11); break;
    case WO_K_TONE: copy_str(val, WO_TONE_NAME[wo.kv[WO_K_TONE] % WO_NTONE], 11); break;
    case WO_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case WO_K_WATERIS: copy_str(val, wo.kv[WO_K_WATERIS] ? SC_WATER_NAME[(wo.kv[WO_K_WATERIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case WO_K_WINDIS: copy_str(val, AIR[wo.kv[WO_K_WINDIS] & 3], 11); break;
    case WO_K_PHRASE: copy_str(val, PHRASE[wo.kv[WO_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)wo.kv[i], val); break;
    }
}

SC_SMALL static void wo_regrow(uint32_t seed)         /* a new picture (PLAY): the birds and the day go on */
{
    wo.seed = seed | 1u;
    wo_place();
    sc_moon_repick(&wo.mn, 1.0f, wo.seed * 2654435761u + 13u);
    wo_background();                                  /* (the willow's places with it) */
    wo_clear();
    wo.rx = -100.0f;
    wo.stop = 0.0f;
}

SC_SMALL static void wo_mood_kv(int m, int16_t *kv)
{
    wo_defaults(kv);
    m = sc_mood_base(m, WO_NMOOD);
    kv[WO_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, WO_MOODS[m], 5);
}
static const char *wo_mood_name(int m) { return WO_MOOD_NAME[sc_mood_base(m, WO_NMOOD)]; }

static const scene_t SCENE_WILLOW = {"Willow", 4, wo_defaults, wo_enter, wo_leave, wo_background, wo_step, wo_draw,
                                     wo_key, wo_knob, wo_knob_text, wo_regrow, 1, 0, WO_NMOOD, wo_mood_kv, wo_mood_name};
