/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Sunset Sea: a sea at sundown and on into the night, painted in ink with one
 * color. Its waves breaking and the glitter on the water become notes (the conductor picks
 * them); each heard, a blot of ink. Its frame followed ZEN-1's Hotaru's (the knob and mood tables, enter and leave;
 * in ZEN-1's repository); its picture and its world are its own. Included by ui.c.
 *
 *   the day     sea.day: 0 dawn, 0.25 noon, 0.5 sundown, 0.75 midnight (the host's dayat: the same); Natural goes
 *               round in 30 minutes, a mood holds its own time (sc_glide)
 *   the knobs   Scene: Mood, Activity, Tone, Space / Volume: Notes, Drone, Wind, Sea / Nature: Waves, Clouds, the
 *               wind's kind, the sea's / Music: Echo, Warmth, Phrase, Tide (ui.c AMB_AT puts them on the pages) */

enum { SEA_K_MOOD, SEA_K_ACT, SEA_K_TONE, SEA_K_SPACE, SEA_K_NOTES, SEA_K_DRONE, SEA_K_WIND, SEA_K_SEA, SEA_K_WINDIS,
       SEA_K_SEAIS, SEA_K_ECHO, SEA_K_WARMTH, SEA_K_WAVES, SEA_K_CLOUDS, SEA_K_PHRASE, SEA_K_TIDE };
#define SEA_NTONE 4
static const uint8_t SEA_TONE_SLOT[SEA_NTONE] = {FM_ENG_SLOT + FM_ES_TRI, ZN_BELL, ZN_DROP, FM_P_HARP};
static const char *const SEA_TONE_NAME[SEA_NTONE] = {"Tri", "Bell", "Drop", "Harp"};
static const int16_t SEA_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, SEA_NTONE - 1, 1, 0}, {0, 0, 0, 0},   /* Mood (Natural), Activity, Tone, Space */
    {0, 100, 1, 55}, {0, 100, 1, 30}, {0, 100, 1, 25}, {0, 100, 1, 40},       /* Volume: set by ear */
    {0, 3, 1, FM_AIR_BREEZE_SYNTH}, {0, FM_WATER_RAIN + 1, 1, FM_WATER_DEEP + 1}, {0, 100, 1, 40}, {0, 100, 1, 0},
                                                                              /* the wind's kind, the sea's (off or a
                                                                               * bed), Echo, Warmth */
    {0, 100, 1, 50}, {0, 100, 1, 55}, {0, 1, 1, 0}, {0, 100, 1, 50},          /* Waves, Clouds, Phrase (Free, Loops),
                                                                              * Tide */
};
/* the moods: Natural (the day going round), then four that hold their time, in the order the evening meets them */
#define SEA_NMOOD 5
static const char *const SEA_MOOD_NAME[SEA_NMOOD] = {"Natural", "Golden", "Glow", "Twilight", "Moonlit"};
static const float SEA_MOOD_DAY[SEA_NMOOD] = {-1.0f, 0.44f, 0.50f, 0.56f, 0.72f};
static const int8_t SEA_MOOD_SCALE[SEA_NMOOD] = {-1, SC_YO, SC_YO, SC_MINYO, SC_MINYO};   /* (pyeongjo's steps at
                                                       * sundown, gyemyeon's into the night; Natural: the light's) */
static const sc_set_t SEA_MOODS[SEA_NMOOD][5] = {
    {{SEA_K_ACT, 30}, {SEA_K_NOTES, 55}, {SEA_K_DRONE, 30}, {SEA_K_WAVES, 50}, {SEA_K_ECHO, 40}},
    {{SEA_K_ACT, 35}, {SEA_K_NOTES, 55}, {SEA_K_DRONE, 25}, {SEA_K_WAVES, 40}, {SEA_K_ECHO, 35}},
    {{SEA_K_ACT, 45}, {SEA_K_NOTES, 60}, {SEA_K_DRONE, 25}, {SEA_K_WAVES, 50}, {SEA_K_ECHO, 55}},
    {{SEA_K_ACT, 22}, {SEA_K_NOTES, 50}, {SEA_K_DRONE, 40}, {SEA_K_WAVES, 45}, {SEA_K_ECHO, 45}},
    {{SEA_K_ACT, 18}, {SEA_K_NOTES, 45}, {SEA_K_DRONE, 35}, {SEA_K_WAVES, 30}, {SEA_K_ECHO, 50}},
};

/* the palette's places (the open sky lowest: the sun and the moon are drawn only over what is below SEA_C_CLOUD) */
enum {
    SEA_C_SKY = 0,     /* SEA_NB bands (overhead .. the horizon) x 2: the paper (the evening's wash on it), a fibre */
    SEA_C_STAR = 32,   /* SEA_NB: a point left unpainted in the night's wash, by band (the band's own by day) */
    SEA_C_CLOUD = 48,  /* SEA_NB x 2: a wisp of wash, light and darker */
    SEA_C_SUN = 80,    /* 6: its rim, its body's tones */
    SEA_C_MOON = 86,   /* 2: sc_ink_moon's lit, its night side */
    SEA_C_HALO = 88,   /* 4: its light round it, brightest first */
    SEA_C_INK = 92,    /* SEA_NI: the paper at the horizon .. the darkest ink: the land, the rocks, the shore */
    SEA_C_WATER = 156, /* SEA_NW: the same paper .. the water's darkest line (a little short of the darkest ink) */
    SEA_C_PATH = 188,  /* 8: the sun's red (the moon's light) on the water, far .. near */
    SEA_C_GLINT = 196, /* 4: a glint, its heart .. its edge */
    SEA_C_FOAM = 200,  /* 4: foam (the paper left), brightest .. thin */
};
#define SEA_NB 16
#define SEA_NI 64
#define SEA_NW 32
#define SEA_WMAX 0.72f                                /* the water's darkest, of the darkest ink */
#define SEA_W 240
#define SEA_H R8_VIEW_H                               /* the picture's rows (all on the screen) */
#define SEA_SUN_A 48.0f                               /* the sun's path: its height over the horizon at noon (its
                                                       * disc inside the picture, the horizon at 61 the highest) */
#define SEA_MOON_A 64.0f                              /* the moon's: from 24 under the horizon to 40 over it */
#define SEA_DARK 80                                   /* the panel's dark curve (render8.c r8_dark), as every scene */
#define SEA_NCLOUD 6
#define SEA_NSWELL 6                                  /* swells on their way in */
#define SEA_NG 16                                     /* glints at once */
#define SEA_NBL 6                                     /* blots of ink at once (a wave broken, a glint heard, a key) */
#define SEA_KLO 6                                     /* the glints' notes: white keys 6..14 (~260 Hz up: the
                                                       * speaker carries them) */
#define SEA_KN 9
#define SEA_IN_S 6.0f                                 /* a breaker's run from the middle of the sea to the shore */
#define SEA_FLY_S 7.0f                                /* a sea bird's way across the sky */

/* the light through the day: keyframes, mixed (0 dawn, 0.25 noon, 0.5 sundown, 0.75 midnight). Ink on paper: the
 * paper warms toward sundown and a wash of vermilion lies low in the sky; indigo comes down from the top in the
 * evening and covers the night, the moon and the stars left unpainted */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red;               /* the paper; the wash overhead, its color at the horizon; the
                                                       * ink; the sun's red */
    uint8_t top_amt, hor_amt, sun, stars;             /* how much wash overhead, at the horizon; how strong the sun's
                                                       * red; the stars (the night) */
} sea_key_t;
static const sea_key_t SEA_KEYS[] = {
    {0.00f, 0xE6DED2u, 0x4A5478u, 0xE2A890u, 0x20222Cu, 0xD0603Cu, 120, 90, 150, 60},
    {0.08f, 0xEFE9DCu, 0x7E8AA4u, 0xEED6B8u, 0x1E1E26u, 0xD4704Au, 30, 25, 90, 0},
    {0.25f, 0xF2EDE1u, 0x8A96AEu, 0xF2EDE1u, 0x1C1C24u, 0xD25A40u, 22, 0, 80, 0},
    {0.40f, 0xF1E8D6u, 0x8C92AAu, 0xECCB9Cu, 0x1E1C24u, 0xCE5236u, 26, 30, 140, 0},
    {0.44f, 0xF0E3C8u, 0x80829Eu, 0xE8AE6Cu, 0x201C24u, 0xCC4630u, 40, 60, 200, 0},
    {0.50f, 0xEDD6BAu, 0x5E5E86u, 0xE2865Au, 0x221C26u, 0xC8382Au, 70, 95, 255, 0},
    {0.56f, 0xD6CCC4u, 0x2C3864u, 0xBA727Au, 0x161A2Cu, 0xB43830u, 140, 100, 200, 60},
    {0.64f, 0xD2D0CAu, 0x182040u, 0x34406Cu, 0x0C1020u, 0xA03430u, 205, 175, 60, 200},
    {0.75f, 0xD8D6CEu, 0x101834u, 0x26305Au, 0x080C1Au, 0xA03430u, 220, 195, 0, 255},
    {0.92f, 0xD8D4CCu, 0x1A2244u, 0x5E5478u, 0x0C1020u, 0xB04030u, 200, 150, 60, 190},
};
#define SEA_NKEY ((int)(sizeof SEA_KEYS / sizeof SEA_KEYS[0]))

typedef struct {
    float x, y, age, life;                            /* life 0: none */
} sea_glint_t;
static sea_glint_t sea_g[SEA_NG] OM_POOL;
typedef struct {
    float x, y, r, amt, t, life;                      /* where, how far it spreads and its ink; t s old (< 0: none) */
    uint32_t salt;                                    /* (its own outline) */
} sea_blot_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t;                               /* the time of day; a mood's (< 0: none, Natural); the water's
                                                       * own clock, seconds (folded: clk) */
    sc_clock_t clk;
    sc_glide_t glide;
    sc_moon_t mn;
    int16_t hy, by, sx;                               /* the picture's horizon row, the shore's top row, the sun's
                                                       * column */
    int16_t cape0, cape1, cape_h, cf;                 /* the cape's columns, its height, the row of its foot */
    uint8_t rtop[SEA_W];                              /* the near rock's top row in each column (SEA_H: none) */
    float sun_e, light, lx, night;                    /* the sun's height (-1..1), the light on the water (0..1) and
                                                       * where, the night (0..1) */
    float moon_x, moon_y, moon_up, moon_seen;
    float glint_next;
    float bird_next;                                  /* seconds to the next sea bird */
    float fly, fly_y;                                 /* one crossing the sky: seconds left (0: none), its height */
    int8_t fly_d;                                     /* (its way: 1 to the right) */
    float wave_next, brk_u, brk_x, brk_st;            /* the next breaker; one on its way in (u 0..1, < 0: none) */
    float foam_t, foam_x, foam_st, surge;             /* a broken wave's foam on the shore (t < 0: none); the sea's
                                                       * sound rising with it, 0..1 */
    sea_blot_t bl[SEA_NBL];
    int8_t set_left;                                  /* breakers left in this set */
    int16_t bed_sent;                                 /* the sea's level last sent */
    uint32_t waves, glints, keys;                     /* (counted, for the tests) */
} sea;

/* ---------------------------------------------------------------- picture --- */
static uint32_t sea_hash(int32_t a, int32_t b, int32_t c) { return sc_hash(a, b, c, sea.seed); }   /* (x, y, a moment) */

/* the colors now: the keyframes either side of the day, mixed */
static void sea_palette(void)
{
    const sea_key_t *a = &SEA_KEYS[SEA_NKEY - 1], *b = &SEA_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, sa, st, glow;
    uint32_t paper, top, hor, ink, red, lit, band[SEA_NB], base, c, d;
    int i, j;
    for (i = 0; i + 1 < SEA_NKEY; i++)
        if (sea.day >= SEA_KEYS[i].day && sea.day < SEA_KEYS[i + 1].day) {
            a = &SEA_KEYS[i];
            b = &SEA_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (sea.day >= SEA_KEYS[SEA_NKEY - 1].day) {      /* (round past midnight to dawn) */
        a = &SEA_KEYS[SEA_NKEY - 1];
        b = &SEA_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((sea.day < da ? sea.day + 1.0f : sea.day) - da) / (db - da));
    paper = r8_mix(a->paper, b->paper, u);
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
    red = r8_mix(a->red, b->red, u);
#define SEA_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = SEA_LERP(top_amt);
    ha = SEA_LERP(hor_amt);
    sa = SEA_LERP(sun);
    st = SEA_LERP(stars);
#undef SEA_LERP
    sea.night = st;
    glow = sc_smooth((sa - 0.45f) * 2.5f) * (1.0f - st);   /* (the vermilion low in the sky at sundown) */
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);             /* the paper left unpainted, in the night */
    for (i = 0; i < SEA_NB; i++) {                    /* the sky's bands: the wash on the paper, deeper overhead */
        float v = (float)i / (float)(SEA_NB - 1), tw = 0.7f + 0.18f * fm_sin_turns(sea.t * 0.23f + (float)i * 0.37f) +
                                                0.12f * fm_sin_turns(sea.t * 0.61f + (float)i * 0.83f);   /* (two
                                                       * periods: the bands never twinkle the same way twice) */
        c = r8_mix(paper, r8_mix(top, hor, v), ta + (ha - ta) * v);
        band[i] = c;
        r8_pal_set(SEA_C_SKY + i * 2, c);
        r8_pal_set(SEA_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.05f));
        r8_pal_set(SEA_C_STAR + i, r8_mix(c, lit, st * tw * (v < 0.8f ? 0.85f : 0.35f)));
        d = r8_mix(c, ink, 0.09f + 0.08f * st);       /* a wisp: a light wash (round the moon at night: 홍운) */
        r8_pal_set(SEA_C_CLOUD + i * 2, r8_mix(d, red, glow * v * 0.4f));
        d = r8_mix(c, ink, 0.2f + 0.12f * st);
        r8_pal_set(SEA_C_CLOUD + i * 2 + 1, r8_mix(d, red, glow * v * 0.3f));
    }
    base = band[SEA_NB - 1];                          /* the paper below the sky: the horizon's */
    r8_pal_set(SEA_C_SUN, r8_mix(r8_mix(band[12], red, sa), 0x902418u, 0.2f * sa));
    for (j = 0; j < 5; j++)
        r8_pal_set(SEA_C_SUN + 1 + j, r8_mix(band[12], r8_mix(red, paper, 0.07f * (float)j), sa));
    r8_pal_set(SEA_C_MOON, lit);
    i = (int)(sea.moon_y * (float)(SEA_NB - 1) / (float)sea.hy);   /* its night side: the sky at its height */
    r8_pal_set(SEA_C_MOON + 1, r8_mix(band[i < 0 ? 0 : i > SEA_NB - 1 ? SEA_NB - 1 : i], lit, 0.07f));
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_HALO + j, r8_mix(band[7], paper, (0.3f - 0.07f * (float)j) * st));
    r8_pal_ramp(SEA_C_INK, SEA_NI, base, ink);
    r8_pal_ramp(SEA_C_WATER, SEA_NW, base, r8_mix(base, ink, SEA_WMAX));
    for (j = 0; j < 8; j++) {                         /* the light on the water: red by day, the paper by night */
        float v = (float)j / 7.0f;
        r8_pal_set(SEA_C_PATH + j, r8_mix(r8_mix(base, red, (0.45f + 0.4f * v) * sa), r8_mix(base, lit, 0.5f + 0.35f * v), st));
    }
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_GLINT + j, r8_mix(r8_mix(r8_mix(red, 0xFFF4E0u, 0.35f - 0.1f * (float)j), base, 1.0f - sa * 0.9f - 0.1f),
                                           r8_mix(lit, base, 0.15f * (float)j), st));
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_FOAM + j, r8_mix(lit, base, 0.2f * (float)j));
    r8_pal_commit(0xFFFFFFu, 0, 0);
}

/* the cape's height at column x (0 off it): high toward the edge it stands on, sloping to its tip, crags on its brow */
static float sea_cape_at(int32_t x)
{
    float w = (float)(sea.cape1 - sea.cape0), u, r;
    if (x < sea.cape0 || x >= sea.cape1)
        return 0.0f;
    u = sea.cape0 == 0 ? (float)(sea.cape1 - x) / w : (float)(x - sea.cape0) / w;   /* 0 the tip .. 1 the edge */
    r = 1.0f - fm_fabsf(2.0f * sc_noise2((float)x * (1.0f / 15.0f), 0.0f, 111, sea.seed) - 1.0f);
    return (float)sea.cape_h * sc_smooth(u * 1.3f) * (0.68f + 0.32f * r) +
           2.0f * (sc_noise2((float)x * 0.35f, 3.0f, 112, sea.seed) - 0.5f) * sc_smooth(u * 4.0f);
}

/* the picture's own places, from its seed: the horizon, the sun's column, the cape and which side, the near rock on
 * the other */
SC_SMALL static void sea_place(void)
{
    uint32_t h = sea.seed * 2654435761u;
    int32_t x, w, wr = 46 + (int32_t)(h >> 23 & 31u), hr = 20 + (int32_t)(h >> 1 & 15u);
    sea.hy = (int16_t)(61 + (int)(h >> 8 & 15u) * 9 / 15);
    sea.by = 125;
    sea.sx = (int16_t)(64 + (int)(h >> 12 & 127u) * 112 / 127);
    w = 70 + (int)(h >> 20 & 63u);
    if (h >> 27 & 1u) {
        sea.cape0 = 0;
        sea.cape1 = (int16_t)w;
    } else {
        sea.cape0 = (int16_t)(SEA_W - w);
        sea.cape1 = SEA_W;
    }
    sea.cape_h = (int16_t)(18 + (int)(h >> 4 & 15u) * 7 / 6);
    sea.cf = (int16_t)(sea.hy + 5 + (int)(h >> 28 & 7u) / 2);
    for (x = 0; x < SEA_W; x++) {                     /* the near rock: in the corner across from the cape */
        float u = sea.cape0 == 0 ? (float)(x - (SEA_W - wr)) / (float)wr : (float)(wr - x) / (float)wr, r, e;
        sea.rtop[x] = SEA_H;
        if (u <= 0.0f)
            continue;
        r = 1.0f - fm_fabsf(2.0f * sc_noise2((float)x * (1.0f / 9.0f), 5.0f, 113, sea.seed) - 1.0f);
        e = (float)hr * sc_smooth(u * 1.6f) * (0.72f + 0.28f * r);
        if (e > 1.0f)
            sea.rtop[x] = (uint8_t)(SEA_H - (int32_t)e);
    }
}

/* the sky: the paper and the wash's bands (their steps mixed by the paper's own grain), the stars to be left in the
 * night's wash, wisps of cloud: long light strokes, the brush dry along them */
SC_SMALL static void sea_sky(void)
{
    int32_t x, y, i, hy = sea.hy;
    uint8_t *px = r8_bg.px;
    int n = sea.kv ? (sea.kv[SEA_K_CLOUDS] * SEA_NCLOUD + 50) / 100 : 3;
    for (y = 0; y < hy; y++) {
        int32_t f = y * (SEA_NB - 1) * 16 / hy;
        for (x = 0; x < SEA_W; x++) {
            int32_t b = (f >> 4) + sc_mott(x, y, f & 15, sea.seed);
            px[y * SEA_W + x] = (uint8_t)(SEA_C_SKY + (b > SEA_NB - 1 ? SEA_NB - 1 : b) * 2 + sc_fibre(x, y, sea.seed));
        }
    }
    for (i = 0; i < 90; i++) {                        /* stars: more overhead */
        float v = sc_frand();
        y = (int32_t)((float)hy * 0.8f * v * v);
        x = (int32_t)(sc_frand() * (float)SEA_W);
        r8_pset(&r8_bg, x, y, (uint8_t)(SEA_C_STAR + y * (SEA_NB - 1) / hy));
    }
    for (i = 0; i < n; i++) {
        float cy = (float)hy * (0.18f + 0.62f * sc_frand()), len = 50.0f + 130.0f * sc_frand(),
              x0 = -40.0f + 280.0f * sc_frand() - len * 0.5f, th = (1.5f + 3.5f * sc_frand()) * (0.5f + cy / (float)hy),
              ph = sc_frand();
        for (x = (int32_t)x0; x < (int32_t)(x0 + len); x++) {
            float u = ((float)x - x0) / len, tp = fm_powf(fm_maxf(0.0f, fm_sin_turns(u * 0.5f)), 0.7f), t = th * tp,
                  yc = cy + 2.5f * fm_sin_turns(u * 0.7f + ph);
            if (x < 0 || x >= SEA_W)
                continue;
            for (y = (int32_t)(yc - t - 1.0f); y <= (int32_t)(yc + t + 1.0f); y++) {
                float e = fm_fabsf((float)y + 0.5f - yc) / (t + 0.01f),
                      dn = (1.0f - e * e) * (0.3f + 1.0f * sc_noise2((float)x * 0.03f, (float)y * 0.45f, 120 + (uint32_t)i, sea.seed)) * tp;
                int32_t lv = (int32_t)(dn * 2.0f * 16.0f), c;
                if (e >= 1.0f || y < 0 || y >= hy)
                    continue;
                lv = (lv >> 4) + sc_mott(x, y, lv & 15, sea.seed);
                c = px[y * SEA_W + x];
                if (lv > 0 && c < SEA_C_STAR)
                    px[y * SEA_W + x] = (uint8_t)(SEA_C_CLOUD + (c - SEA_C_SKY) / 2 * 2 + (lv > 1));
            }
        }
    }
}

/* far isles low on the horizon, across from the cape: two pale washes, the nearer a little darker, dotted on its
 * ridge; mist (the paper) along the water */
SC_SMALL static void sea_isles(void)
{
    int32_t x, l, i, hy = sea.hy;
    float dir = sea.cape0 == 0 ? 1.0f : -1.0f;
    for (l = 0; l < 2; l++)
        for (x = 0; x < SEA_W; x++) {
            float r = dir > 0.0f ? (float)(x - 104 - 40 * l) : (float)(136 - 40 * l - x), k, h;
            if (r <= 0.0f)
                continue;
            k = sc_smooth(sc_noise2((float)x * (1.0f / 30.0f) + (float)l * 7.0f, 1.0f, 114, sea.seed) * 1.3f - 0.15f);
            h = sc_smooth(r * 0.05f) * (l == 0 ? 10.5f : 6.5f) * (0.25f + 0.75f * k) +
                1.5f * sc_noise2((float)x * 0.25f, (float)l, 119, sea.seed);
            if (h > 1.5f)
                sc_wash(x, (float)hy - h - 1.0f, hy - 1, l == 0 ? 0.13f : 0.26f, h * 0.9f + 2.0f, 0.4f, SEA_C_INK, SEA_NI, sea.seed);
        }
    for (i = 0; i < 50; i++) {                        /* (the nearer isle's trees, dots along its ridge) */
        float x = dir > 0.0f ? 150.0f + 90.0f * sc_frand() : 90.0f - 90.0f * sc_frand(), y;
        int32_t xi = (int32_t)x, yy;
        for (yy = hy - 10; yy < hy && r8_bg.px[yy * SEA_W + xi] < SEA_C_INK + 12; yy++)
            ;
        if (yy >= hy - 2)
            continue;
        y = (float)yy + sc_frand() * 2.0f;
        sc_stroke(&r8_bg, x - 1.0f, y, x + 1.0f, y + 0.2f, 0.55f, 0.45f, 0.3f, 0.0f, SEA_C_INK, SEA_NI, sea.seed);
    }
}

static void sea_pine(float bx, float by, float hgt, float lean) { sc_pine(bx, by, hgt, lean, SEA_C_INK, SEA_NI, sea.seed); }

/* the cape: a wash dark at its brow fading into the mist at its foot, strokes down its rock faces (준), dots along
 * its brow (미점), pines on its height */
SC_SMALL static void sea_cape(void)
{
    int32_t x, i, n, w = sea.cape1 - sea.cape0;
    float cf = (float)sea.cf, out = sea.cape0 == 0 ? 1.0f : -1.0f;   /* (toward its tip, the open sea) */
    for (x = sea.cape0; x < sea.cape1; x++) {
        float h = sea_cape_at(x);
        if (h > 0.5f)
            sc_wash(x, cf - h, sea.cf + 1, 0.6f, h * 0.8f + 4.0f, 0.45f, SEA_C_INK, SEA_NI, sea.seed);
    }
    for (i = 0; i < w / 2; i++) {                     /* its rock's grain: strokes down from the brow, darker high */
        float x0 = (float)sea.cape0 + sc_frand() * (float)w, h = sea_cape_at((int32_t)x0), y0, len, sl;
        if (h < 5.0f)
            continue;
        y0 = cf - h + 1.0f + sc_frand() * h * 0.3f;
        len = (0.12f + 0.28f * sc_frand()) * h;
        sl = (sc_frand() - 0.5f) * 0.5f - 0.15f * out;
        sc_stroke(&r8_bg, x0, y0, x0 + sl * len, y0 + len, 0.75f, 0.35f, 0.3f + 0.3f * sc_frand(), 0.45f, SEA_C_INK,
                  SEA_NI, sea.seed);
    }
    for (i = 0; i < w; i++) {                         /* dots along its brow */
        float x0 = (float)sea.cape0 + sc_frand() * (float)w, h = sea_cape_at((int32_t)x0), y0;
        if (h < 3.0f)
            continue;
        y0 = cf - h + sc_frand() * 4.0f;
        sc_stroke(&r8_bg, x0 - 1.3f, y0, x0 + 1.3f, y0 + 0.3f, 0.75f, 0.55f, 0.6f, 0.0f, SEA_C_INK, SEA_NI, sea.seed);
    }
    n = 2 + (int32_t)(sc_rnd() % 3u);
    for (i = 0; i < n; i++) {                         /* pines on its height, leaning out over the water */
        float u = 0.4f + 0.5f * sc_frand(), x0 = out > 0.0f ? (float)sea.cape1 - u * (float)w : (float)sea.cape0 + u * (float)w;
        sea_pine(x0, cf - sea_cape_at((int32_t)x0) + 1.5f,   /* (0.8 of their height at 240: the cape is lower, and they
                                                       * reached into the clouds) */
                 0.8f * (10.0f + 8.0f * sc_frand() + (float)sea.cape_h * 0.12f), out * (2.0f + 6.0f * sc_frand()));
    }
}

/* the near rock: a dry brush dragged down it, its brow outlined and dotted, a tuft of grass */
SC_SMALL static void sea_rock(void)
{
    int32_t x, i;
    uint8_t *px = r8_bg.px;
    float in = sea.cape0 == 0 ? -1.0f : 1.0f;         /* (toward the middle of the picture) */
    for (x = 0; x < SEA_W; x++)
        if (sea.rtop[x] < SEA_H)
            sc_wash(x, (float)sea.rtop[x], SEA_H + 8, 0.42f, (float)(SEA_H - sea.rtop[x]) * 1.3f + 8.0f, 0.55f, SEA_C_INK,
                    SEA_NI, sea.seed);
    for (i = 0; i < 26; i++) {                        /* the dry brush, down and out */
        int32_t x0 = (int32_t)(sc_frand() * (float)SEA_W);
        float y0, len;
        if (sea.rtop[x0] >= SEA_H - 3)
            continue;
        y0 = (float)sea.rtop[x0] + 1.0f + sc_frand() * 5.0f;
        len = 8.0f + 18.0f * sc_frand();
        sc_stroke(&r8_bg, (float)x0, y0, (float)x0 - in * len * 0.6f, y0 + len, 1.6f, 1.0f, 0.55f, 0.55f, SEA_C_INK,
                  SEA_NI, sea.seed);
    }
    for (x = 0; x < SEA_W; x++)                       /* its brow: a pressed line */
        if (sea.rtop[x] < SEA_H - 1) {
            float d = 0.7f + 0.25f * sc_noise2((float)x * 0.2f, 9.0f, 117, sea.seed);
            sc_ink(px + sea.rtop[x] * SEA_W + x, x, sea.rtop[x], d, SEA_C_INK, SEA_NI, sea.seed);
            sc_ink(px + (sea.rtop[x] + 1) * SEA_W + x, x, sea.rtop[x] + 1, d * 0.7f, SEA_C_INK, SEA_NI, sea.seed);
        }
    for (i = 0; i < 24; i++) {                        /* dots on it, a tuft of grass */
        int32_t x0 = (int32_t)(sc_frand() * (float)SEA_W);
        float y0;
        if (sea.rtop[x0] >= SEA_H - 4)
            continue;
        y0 = (float)sea.rtop[x0] - 0.5f + sc_frand() * 3.0f;
        if (i < 4) {
            int k;
            for (k = 0; k < 4; k++)
                sc_stroke(&r8_bg, (float)x0, y0 + 1.0f, (float)x0 + (sc_frand() - 0.5f) * 6.0f, y0 - 3.0f - 4.0f * sc_frand(),
                          0.5f, 0.3f, 0.7f, 0.2f, SEA_C_INK, SEA_NI, sea.seed);
        } else {
            sc_stroke(&r8_bg, (float)x0 - 1.4f, y0, (float)x0 + 1.4f, y0 + 0.3f, 0.8f, 0.6f, 0.75f, 0.0f, SEA_C_INK,
                      SEA_NI, sea.seed);
        }
    }
}

/* the water: its own light wash, deeper near; fine lines of its swell, long and wide apart near, short and close far,
 * the brush dry along them; the shore: a light wash, a dry brush dragged along it, pebbles */
SC_SMALL static void sea_water(void)
{
    int32_t x, y, i, hy = sea.hy, by = sea.by;
    uint8_t *px = r8_bg.px;
    for (y = hy; y < by; y++) {
        float d = (float)(y - hy) / (float)(by - hy);
        int32_t f = (int32_t)((0.3f + 2.6f * d) * 16.0f);
        for (x = 0; x < SEA_W; x++)
            px[y * SEA_W + x] = (uint8_t)(SEA_C_WATER + (f >> 4) + sc_mott(x, y, f & 15, sea.seed) + sc_fibre(x, y, sea.seed));
    }
    for (y = by; y < SEA_H; y++) {
        float d = (float)(y - by) / (float)(SEA_H - by);
        int32_t f = (int32_t)((1.0f + 3.0f * d) * 16.0f);
        for (x = 0; x < SEA_W; x++)
            px[y * SEA_W + x] = (uint8_t)(SEA_C_INK + (f >> 4) + sc_mott(x, y, f & 15, sea.seed) + sc_fibre(x, y, sea.seed));
    }
    for (i = 0; i < 16; i++) {                        /* the shore: a dry brush along it, pebbles */
        float y0 = (float)by + 3.0f + sc_frand() * (float)(SEA_H - by - 4), x0 = sc_frand() * 240.0f,
              len = 15.0f + 50.0f * sc_frand();
        sc_stroke(&r8_bg, x0, y0, x0 + len, y0 + (sc_frand() - 0.5f) * 2.0f, 0.9f, 0.5f, 0.12f + 0.08f * sc_frand(), 0.6f,
                  SEA_C_INK, SEA_NI, sea.seed);
    }
    for (i = 0; i < 30; i++) {
        float y0 = (float)by + 2.0f + sc_frand() * (float)(SEA_H - by - 3), x0 = sc_frand() * 240.0f;
        sc_stroke(&r8_bg, x0 - 0.8f, y0, x0 + 0.8f, y0, 0.6f, 0.5f, 0.2f + 0.25f * sc_frand(), 0.0f, SEA_C_INK, SEA_NI,
                  sea.seed);
    }
}
SC_SMALL static void sea_lines(void)
{
    int32_t x, y, i, hy = sea.hy, by = sea.by;
    uint8_t *px = r8_bg.px;
    for (i = 0; i < 33; i++) {                        /* (as far apart as at 240: 56 lines on its 102 rows) */
        float s = sc_frand(), d = fm_powf(s, 1.4f), yl = (float)hy + 2.0f + (float)(by - hy - 6) * d,
              len = 10.0f + 8.0f * sc_frand() + 80.0f * d * (0.4f + 0.6f * sc_frand()), x0 = -10.0f + 260.0f * sc_frand() - len * 0.5f,
              tone = (0.1f + 0.26f * d * (0.6f + 0.4f * sc_frand())) * (1.0f / SEA_WMAX), th = 0.4f + 0.7f * d,
              amp = 0.3f + 1.2f * d, ph = sc_frand();
        for (x = (int32_t)x0; x < (int32_t)(x0 + len); x++) {
            float u = ((float)x - x0) / len, w = th * fm_sqrtf(fm_maxf(0.0f, fm_sin_turns(u * 0.5f))),
                  yc = yl + amp * fm_sin_turns(u * 0.8f + ph);
            if (x < 0 || x >= SEA_W || sc_noise2((float)x * 0.3f, (float)i * 3.0f, 118, sea.seed) < 0.22f)
                continue;
            for (y = (int32_t)(yc - w - 0.5f); y <= (int32_t)(yc + w + 0.5f); y++) {
                float cov = fm_clampf(w + 0.5f - fm_fabsf((float)y + 0.5f - yc), 0.0f, 1.0f);
                uint8_t *p = px + y * SEA_W + x;
                if (y > hy && y < by && *p >= SEA_C_WATER && *p < SEA_C_WATER + SEA_NW)
                    sc_ink(p, x, y, tone * cov, SEA_C_WATER, SEA_NW, sea.seed);
            }
        }
    }
}

SC_SMALL static void sea_background(void)
{
    uint32_t keep = sc_rnd_state;
    sc_seed(sea.seed * 2246822519u + 3u);
    sea_sky();
    sea_isles();
    sea_water();
    sea_cape();
    sea_lines();
    sea_rock();
    sc_rnd_state = keep;
}

/* ink over what is on the frame (sc_blot): the water's own, the land's own; on the light on the water, foam or a
 * glint, the water under it */
static uint8_t sea_inked(uint8_t c, float d, int32_t x, int32_t y)
{
    uint8_t p = c;
    if (c >= SEA_C_INK && c < SEA_C_INK + SEA_NI) {
        sc_ink(&p, x, y, d, SEA_C_INK, SEA_NI, sea.seed);
    } else if (c >= SEA_C_WATER && c < SEA_C_WATER + SEA_NW) {
        sc_ink(&p, x, y, d * (1.0f / SEA_WMAX), SEA_C_WATER, SEA_NW, sea.seed);
    } else if (c >= SEA_C_PATH) {
        p = SEA_C_WATER;
        sc_ink(&p, x, y, d * (1.0f / SEA_WMAX), SEA_C_WATER, SEA_NW, sea.seed);
        if (p < SEA_C_WATER + 3)
            p = c;
    }
    return p;
}
static int sea_wet(uint8_t c) { return c >= SEA_C_WATER && c < SEA_C_WATER + SEA_NW; }   /* (the water on the background) */

static void sea_draw(void)
{
    int32_t x, y, i, hy = sea.hy, by = sea.by, tick = (int32_t)(sea.t * 6.0f);
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px;
    r8_copy(&r8_fb, &r8_bg);
    if (sea.sun_e > -0.25f)                           /* the sun: flattened a little as it meets the sea (lower, all
                                                       * of it under the horizon) */
        sc_ink_sun((float)sea.sx, (float)hy - sea.sun_e * SEA_SUN_A, 12.0f, 0.82f + 0.18f * sc_smooth(sea.sun_e * 6.0f),
                   SEA_C_SUN, 6, SEA_C_CLOUD, hy, sea.seed);
    if (sea.moon_up > 0.0f)
        sea.moon_seen = sc_ink_moon(&sea.mn, sea.moon_x, sea.moon_y, SEA_C_CLOUD, SEA_C_MOON, SEA_C_HALO, 4, sea.seed);
    if (sea.fly > 0.0f) {                             /* a sea bird crossing: two strokes, its wings beating */
        float u = 1.0f - sea.fly * (1.0f / SEA_FLY_S), bx = sea.fly_d > 0 ? -8.0f + 256.0f * u : 248.0f - 256.0f * u,
              yb = sea.fly_y + 2.0f * fm_sin_turns(u * 1.3f), wy = yb - 1.0f - 2.5f * fm_sin_turns(sea.fly * 1.7f);
        sc_stroke(&r8_fb, bx, yb, bx - 5.0f, wy, 0.8f, 0.3f, 0.8f, 0.0f, SEA_C_INK, SEA_NI, sea.seed);
        sc_stroke(&r8_fb, bx, yb, bx + 5.0f, wy, 0.8f, 0.3f, 0.8f, 0.0f, SEA_C_INK, SEA_NI, sea.seed);
    }
    if (sea.light > 0.02f) {                          /* the light on the water: short strokes, drifting, wider near */
        for (y = hy + 1; y < by; y++) {
            float d = (float)(y - hy) / (float)(by - hy), on = sc_noise2((float)y * 0.7f, sea.t * 0.3f, 130, sea.seed),
                  w = (1.5f + 24.0f * d) * (0.3f + 0.7f * on) * (1.0f - 0.4f * sc_smooth(sea.night * 2.0f - 0.5f));   /* (the
                                                       * moon's narrower: eased, it stepped at dusk) */
            uint8_t c = (uint8_t)(SEA_C_PATH + (int32_t)(d * 7.99f));
            if (on < 0.7f - 0.2f * sea.light || ((y - hy) % 3 == 2 && d > 0.3f))
                continue;
            for (x = (int32_t)(sea.lx - w); x <= (int32_t)(sea.lx + w); x++) {
                float e = 1.0f - fm_fabsf((float)x - sea.lx) / (w + 0.5f);
                if (x < 0 || x >= SEA_W || !sea_wet(bg[y * SEA_W + x]) ||
                    sc_noise2((float)x * 0.3f, (float)y * 0.9f + sea.t * 0.5f, 131, sea.seed) > e * sea.light * 1.1f)
                    continue;
                fb[y * SEA_W + x] = c;
            }
        }
    }
    for (i = 0; i < SEA_NSWELL; i++) {                /* swells coming in: strokes, short and fine far out */
        float ph = sea.t * (1.0f / 11.0f) + (float)i / (float)SEA_NSWELL, u = ph - fm_floorf(ph), yy, tone, th;
        int32_t gen = (int32_t)fm_floorf(ph), k;
        uint32_t hg = sea_hash(i, gen, 7);            /* each its own start and pace, one in six never comes: they
                                                       * came 1.83 s apart, as on a belt */
        if (hg % 6u == 0u)
            continue;
        u = (u - (float)(hg >> 24) * (0.25f / 256.0f)) / (1.0f - (float)(hg >> 24) * (0.25f / 256.0f));
        if (u <= 0.0f)
            continue;
        yy = (float)hy + (float)(by - hy) * u * u;
        tone = (0.1f + 0.3f * u) * sc_smooth(u * 6.0f) * sc_smooth((1.0f - u) * 8.0f) * (1.0f / SEA_WMAX);
        th = 0.35f + 1.0f * u;
        for (k = 0; k < 3; k++) {
            uint32_t h = sea_hash(i, gen, k);
            float len = (10.0f + 60.0f * u) * (0.4f + 0.6f * (float)(h >> 24) * (1.0f / 256.0f)),
                  x0 = (float)(h % 300u) - 30.0f - len * 0.5f;
            for (x = (int32_t)x0; x < (int32_t)(x0 + len); x++) {
                float uu = ((float)x - x0) / len, w = th * fm_sqrtf(fm_maxf(0.0f, fm_sin_turns(uu * 0.5f))),
                      yc = yy + (0.4f + 2.2f * u) * fm_sin_turns((float)x * 0.012f + (float)i * 0.37f + (float)gen * 0.21f);
                if (x < 0 || x >= SEA_W)
                    continue;
                for (y = (int32_t)(yc - w - 0.5f); y <= (int32_t)(yc + w + 0.5f); y++)
                    if (y > hy && y < by && sea_wet(bg[y * SEA_W + x]))
                        sc_ink(fb + y * SEA_W + x, x, y, tone * fm_clampf(w + 0.5f - fm_fabsf((float)y + 0.5f - yc), 0.0f, 1.0f),
                               SEA_C_WATER, SEA_NW, sea.seed);
            }
        }
    }
    if (sea.brk_u >= 0.0f) {                          /* a breaker coming in: a light wash on its face, its crest a
                                                       * pressed stroke, foam (the paper) along it close in */
        float u = sea.brk_u, d = 0.35f + 0.65f * u, yb = (float)hy + (float)(by - hy) * d * d,
              in = sc_smooth(u * 4.0f),               /* (it gathers over 1.5 s: it was there at once, 30 wide) */
              w = (30.0f + 70.0f * u) * (0.5f + sea.brk_st) * in + 0.5f, hgt = (1.0f + 5.0f * sea.brk_st * u) * in;
        for (x = (int32_t)(sea.brk_x - w); x <= (int32_t)(sea.brk_x + w); x++) {
            float e = ((float)x - sea.brk_x) / w, yt, ct;
            if (x < 0 || x >= SEA_W)
                continue;
            e = 1.0f - e * e;
            yt = yb - hgt * e - (0.5f + 1.5f * u) * fm_sin_turns((float)x * 0.021f + sea.brk_st * 3.0f);
            ct = (0.5f + 1.1f * u * e) * (sc_noise2((float)x * 0.12f, sea.brk_st * 9.0f, 134, sea.seed) < 0.3f ? 0.3f : 1.0f);
            for (y = (int32_t)(yt - ct); y <= (int32_t)yb + 1 && y < by; y++) {
                uint8_t *p = fb + y * SEA_W + x;
                float dc = fm_fabsf((float)y + 0.5f - yt);
                if (!sea_wet(bg[y * SEA_W + x]))
                    continue;
                if (dc < ct)
                    sc_ink(p, x, y, (0.3f + 0.45f * u * e) * in * (1.0f / SEA_WMAX), SEA_C_WATER, SEA_NW, sea.seed);
                else if ((float)y > yt)
                    sc_ink(p, x, y, (0.1f + 0.1f * u) * e * in * (1.0f / SEA_WMAX), SEA_C_WATER, SEA_NW, sea.seed);
                else if (u > 0.6f && e > 0.3f && sc_noise2((float)x * 0.5f, sea.t * 2.0f, 132, sea.seed) > 0.45f)
                    *p = (uint8_t)(SEA_C_FOAM + (u < 0.8f));
            }
        }
    }
    for (i = 0; i < SEA_NG; i++) {                    /* glints: a touch of the light, a short dash at its brightest */
        sea_glint_t *g = &sea_g[i];
        float a;
        int32_t n, k;
        if (g->life <= 0.0f)
            continue;
        a = fm_sin_turns(g->age / g->life * 0.5f);
        x = (int32_t)g->x;
        y = (int32_t)g->y;
        n = (int32_t)(a * (1.0f + 2.5f * (float)(y - hy) / (float)(by - hy)) + 0.5f);
        for (k = -n; k <= n; k++)
            if (x + k >= 0 && x + k < SEA_W && y < by && sea_wet(bg[y * SEA_W + x + k]))
                fb[y * SEA_W + x + k] = (uint8_t)(SEA_C_GLINT + (k * k > n) + (k * k > 2 * n));
    }
    {                                                 /* the water's edge: running up the sand and back, a fine line
                                                       * along it, foam; a broken wave's foam spreading, thinning */
        float run = 2.4f * fm_maxf(0.0f, fm_sin_turns(sea.t * (1.0f / 9.0f))) + 3.5f * sea.surge,
              fw = sea.foam_t >= 0.0f ? (20.0f + 25.0f * sea.foam_t) * (0.5f + sea.foam_st) : 0.0f,
              fd = sea.foam_t >= 0.0f ? (1.0f - sea.foam_t * 0.25f) * 16.0f : 0.0f;
        for (x = 0; x < SEA_W; x++) {
            int32_t ye = by + (int32_t)(run + 0.9f + 0.9f * fm_sin_turns((float)x * 0.011f + sea.t * 0.03f)), yr = sea.rtop[x];
            for (y = by; y < ye && y < yr && y < SEA_H; y++)
                fb[y * SEA_W + x] = (uint8_t)(SEA_C_WATER + 3 + sc_mott(x, y, 8, sea.seed));
            if (ye < yr && ye < SEA_H && sc_noise2((float)x * 0.15f, sea.t * 0.2f, 133, sea.seed) > 0.3f)
                sc_ink(fb + ye * SEA_W + x, x, ye, 0.28f * (1.0f / SEA_WMAX), SEA_C_WATER, SEA_NW, sea.seed);
            if (ye - 1 < yr && ye - 1 < SEA_H && (sea_hash(x, ye, tick >> 2) >> 29) == 0)
                fb[(ye - 1) * SEA_W + x] = (uint8_t)(SEA_C_FOAM + 1);
            if (fw > 0.0f && fm_fabsf((float)x - sea.foam_x) < fw)
                for (y = by - 2; y < ye && y < yr && y < SEA_H; y++)
                    if ((int32_t)(sea_hash(x, y, tick >> 1) >> 28) < (int32_t)(fd * (1.0f - fm_fabsf((float)x - sea.foam_x) / fw)) &&
                        (sea_wet(bg[y * SEA_W + x]) || y >= by))
                        fb[y * SEA_W + x] = (uint8_t)(SEA_C_FOAM + (int32_t)(sea_hash(y, x, 5) >> 30));
        }
    }
    for (i = 0; i < SEA_NBL; i++) {                   /* blots of ink: spreading, drying */
        const sea_blot_t *b = &sea.bl[i];
        float k;
        if (b->t < 0.0f)
            continue;
        k = b->t / b->life;
        sc_blot(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.36f, b->amt * (1.0f - k) * (1.0f - k),
                b->salt, sea_inked);
    }
}

/* ------------------------------------------------------------------ world --- */
/* the light now: the sun's height, the moon's place, which lights the water and where */
static void sea_light(void)
{
    float n = (sea.day - 0.53f) * (1.0f / 0.44f);
    sea.sun_e = fm_sin_turns(sea.day);
    sea.moon_up = n > 0.0f && n < 1.0f ? sc_smooth(n * 8.0f) * sc_smooth((1.0f - n) * 8.0f) : 0.0f;
    sea.moon_x = 40.0f + 160.0f * n;
    sea.moon_y = (float)sea.hy + 24.0f - fm_sin_turns(n * 0.5f) * SEA_MOON_A;   /* (from below the horizon and
                                                       * back: the sea hides it there, the largest whole) */
    if (sea.sun_e > -0.05f) {
        sea.light = sc_smooth((sea.sun_e + 0.05f) * 8.0f) * (1.0f - 0.45f * sc_smooth(sea.sun_e * 2.0f));
        sea.lx = (float)sea.sx;
    } else {
        sea.light = 0.75f * sea.moon_up;
        sea.lx = sea.moon_x;
    }
}

/* a sea bird sets out across the sky from the side its call is on (one at a time); its height from what has sounded
 * so far (the world's own randomness left alone) */
static void sea_fly(float pos)
{
    if (sea.fly > 0.0f)
        return;
    sea.fly = SEA_FLY_S;
    sea.fly_d = pos < 0.5f ? 1 : -1;
    sea.fly_y = (float)sea.hy * (0.2f + 0.45f * (float)(sea_hash((int32_t)sea.waves, (int32_t)sea.glints, (int32_t)sea.keys + 9) >> 24) *
                                              (1.0f / 256.0f));
}

/* a blot of ink (a sound) at (x, y): spreading to r, amt its ink, drying over life s; the oldest gives way. Its
 * outline from what has sounded so far (the world's own randomness left alone) */
static void sea_blot(float x, float y, float r, float amt, float life)
{
    int i, k = 0;
    sea_blot_t *b;
    for (i = 0; i < SEA_NBL; i++) {
        if (sea.bl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (sea.bl[i].t > sea.bl[k].t)
            k = i;
    }
    b = &sea.bl[k];
    b->x = x;
    b->y = y;
    b->r = r;
    b->amt = amt;
    b->t = 0.0f;
    b->life = life;
    b->salt = sea_hash((int32_t)sea.waves, (int32_t)sea.glints, (int32_t)sea.keys);
}

static void sea_glints(float dt)
{
    int i;
    for (i = 0; i < SEA_NG; i++)
        if (sea_g[i].life > 0.0f && (sea_g[i].age += dt) >= sea_g[i].life)
            sea_g[i].life = 0.0f;
    sea.glint_next -= dt * (0.3f + 2.2f * sea.light) * (0.4f + 0.012f * (float)sea.kv[SEA_K_ACT]) *
                      (1.0f - 0.005f * (float)sea.kv[SEA_K_CLOUDS]);
    if (sea.glint_next > 0.0f || sea.light < 0.05f)
        return;
    sea.glint_next = 0.2f + 0.8f * sc_frand();
    for (i = 0; i < SEA_NG; i++)
        if (sea_g[i].life <= 0.0f) {
            float d = 0.15f + 0.85f * sc_frand();
            sea_g[i].y = (float)sea.hy + (float)(sea.by - sea.hy) * d;
            sea_g[i].x = sea.lx + (sc_frand() - 0.5f) * 2.0f * (2.0f + 28.0f * d);
            sea_g[i].age = 0.0f;
            sea_g[i].life = 0.5f + 0.7f * sc_frand();
            if (sc_frand() < 0.25f) {                 /* (one in four heard: the light glitters more than it sings) */
                if (cd_pluck(sea_g[i].x * (1.0f / 240.0f), 0.3f + 0.5f * d, 1400))   /* (a blot: a note taken) */
                    sea_blot(sea_g[i].x, sea_g[i].y, 3.0f + 6.0f * d, 0.5f, 2.5f);
            }
            sea.glints++;
            return;
        }
}

/* the breakers: in sets of 3..5, 8..14 s apart, 20..40 s between sets (Waves: higher and nearer together); one
 * runs in from the middle of the sea and breaks where it reaches the shore: a low swell there, foam spreading, the
 * sea's own sound rising with it */
static void sea_waves(float dt)
{
    float wv = (float)sea.kv[SEA_K_WAVES] * 0.01f;
    sea.surge = fm_maxf(0.0f, sea.surge - dt * 0.25f);
    if (sea.foam_t >= 0.0f && (sea.foam_t += dt) > 4.0f)
        sea.foam_t = -1.0f;
    if (sea.brk_u >= 0.0f && (sea.brk_u += dt * (1.0f / SEA_IN_S)) >= 1.0f) {
        sea.brk_u = -1.0f;
        if (cd_heavy(sea.brk_x * (1.0f / 240.0f), sea.brk_st))   /* (its blot with its note: the foam comes anyway) */
            sea_blot(sea.brk_x, (float)sea.by - 1.0f, 26.0f * (0.5f + sea.brk_st), 0.55f + 0.3f * sea.brk_st, 4.5f);
        sea.waves++;
        sea.surge = fm_minf(1.0f, sea.surge + sea.brk_st);
        sea.foam_t = 0.0f;
        sea.foam_x = sea.brk_x;
        sea.foam_st = sea.brk_st;
    }
    if ((sea.wave_next -= dt) > 0.0f || sea.brk_u >= 0.0f)
        return;
    sea.brk_u = 0.0f;
    sea.brk_x = 30.0f + 180.0f * sc_frand();
    sea.brk_st = (0.35f + 0.65f * sc_frand()) * (0.4f + 0.6f * wv);
    if (--sea.set_left > 0) {
        sea.wave_next = 8.0f + 6.0f * sc_frand();
    } else {
        sea.set_left = (int8_t)(3 + (int)(sc_rnd() % 3u));
        sea.wave_next = (20.0f + 20.0f * sc_frand()) * (1.3f - 0.6f * wv);
    }
}

/* the sea's own sound (its kind: Sea is; its level: Sea), rising with each broken wave */
static void sea_bed(void)
{
    int lv = sea.kv[SEA_K_SEAIS] > 0 ? (int)((float)sea.kv[SEA_K_SEA] * (0.5f + 0.5f * sea.surge)) : 0;
    if (lv - sea.bed_sent > 1 || sea.bed_sent - lv > 1 || (lv == 0 && sea.bed_sent)) {
        fm_bed(FM_BED_STREAM, lv);
        sea.bed_sent = (int16_t)lv;
    }
}

static void sea_mix(void)
{
    fm_part_level(1, sea.kv[SEA_K_NOTES]);
    fm_part_level(3, sea.kv[SEA_K_NOTES]);            /* (a breaker's bowl and swell: notes too; and MIDI in's */
    fm_part_level(4, sc_bass_level(1, sea.kv[SEA_K_NOTES]));          /* part 5: nothing of the scene before left on them) */
    fm_part_level(5, sea.kv[SEA_K_NOTES]);
    cd_drone_level(sea.kv[SEA_K_DRONE]);
    fm_bed(FM_BED_WIND, sea.kv[SEA_K_WIND]);
    if (sea.kv[SEA_K_SEAIS] > 0)
        fm_bed_style(FM_BED_STREAM, sea.kv[SEA_K_SEAIS] - 1);
    sea.bed_sent = -9;                                /* (sent again at the next step) */
}

static void sea_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    int i;
    sea.t = sc_clock(&sea.clk, dt);
    for (i = 0; i < SEA_NBL; i++)                     /* (the blots drying) */
        if (sea.bl[i].t >= 0.0f && (sea.bl[i].t += dt) > sea.bl[i].life)
            sea.bl[i].t = -1.0f;
    if (sea.hold < 0.0f) {
        float was = sea.day;
        sea.day += dt * (1.0f / 1800.0f);             /* (a day in 30 minutes) */
        sea.day -= fm_floorf(sea.day);
        sc_glide_at(&sea.glide, sea.hold);            /* (a mood chosen next glides from here) */
        if (sea.day < was) {                          /* dawn: a new moon for the night to come; the key may move */
            sc_moon_repick(&sea.mn, 1.0f, sea.seed * 2654435761u + (uint32_t)(sea.t * 10.0f));
            cd_dawn();
        }
    } else {
        sea.day = sc_glide(&sea.glide, sea.day, sea.hold, dt);
    }
    sea_light();
    cd_step(dt_ms);
    cd_light(sea.day > 0.42f && sea.day < 0.60f ? SC_YO : sea.day >= 0.60f && sea.day < 0.92f ? SC_MINYO : SC_BRIGHT);
    sea_glints(dt);                                   /* (Natural: the scale the light's; a mood holds its own) */
    sea_waves(dt);
    if ((sea.bird_next -= dt) <= 0.0f) {              /* a sea bird by day, now and then, not in the notes' rests */
        sea.bird_next = 45.0f + 75.0f * sc_frand();
        if (sea.night < 0.5f && !cd_quiet()) {
            float pos = 0.15f + 0.7f * sc_frand();
            cd_bird(pos, 0.5f);
            sea_fly(pos);
        }
    }
    sea.fly = fm_maxf(0.0f, sea.fly - dt);
    sea_bed();
    sc_tone(2, -0.3f + 1.1f * sea.surge);            /* (a wave come in: the drone and the bass bloom with it) */
    sc_tone(4, -0.2f + 0.7f * sea.surge);
    sea_palette();
}

/* the keys: a white one lights a glint across the water at its place, a blot of ink round it, and plays its note; a
 * black one, a note of its own and a sea bird */
SC_SMALL static void sea_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};   /* (over the white keys' notes) */
    int b, i;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            cd_note_key(SEA_KLO + BK_W[b], pos, 0.45f, 1400, 1, 0u);
            if (!proj.kbd[0])
                cd_bird(pos, 0.8f);                   /* (on the Piano they are its notes) */
            if (sc_key_pic)
                sea_fly(pos);
            sea.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            float x = 12.0f + 216.0f * (float)b / (float)(FM_NWHITE - 1);
            for (i = 0; sc_key_pic && i < SEA_NG; i++)
                if (sea_g[i].life <= 0.0f) {
                    sea_g[i].x = x;
                    sea_g[i].y = (float)sea.hy + (float)(sea.by - sea.hy) * (0.35f + 0.4f * sc_frand());
                    sea_g[i].age = 0.0f;
                    sea_g[i].life = 1.2f;
                    sea_blot(x, sea_g[i].y, 9.0f, 0.65f, 3.0f);
                    break;
                }
            cd_note_key(SEA_KLO + b, x * (1.0f / 240.0f), 0.6f, 1400, 1, 0u);
            sea.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void sea_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = SEA_KNOB[i][3];
}

SC_SMALL static void sea_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&sea, 0, sizeof sea);
    sea.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)                    /* (an older or damaged save: that knob as made) */
        if (SEA_KNOB[i][1] > SEA_KNOB[i][0] && (kv[i] < SEA_KNOB[i][0] || kv[i] > SEA_KNOB[i][1]))
            kv[i] = SEA_KNOB[i][3];
    sea.seed = seed | 1u;
    sea_place();
    sc_moon_repick(&sea.mn, 1.0f, sea.seed * 2654435761u + 11u);
    for (i = 0; i < SEA_NG; i++)
        sea_g[i].life = 0.0f;
    for (i = 0; i < SEA_NBL; i++)
        sea.bl[i].t = -1.0f;
    m = sc_mood_base(kv[SEA_K_MOOD], SEA_NMOOD);
    sea.hold = SEA_MOOD_DAY[m];
    sea.day = sea.hold >= 0.0f ? sea.hold : 0.40f + 0.06f * (float)(seed % 100u) * 0.01f;   /* (Natural: late
                                                       * afternoon, sundown on its way) */
    sc_glide_at(&sea.glide, sea.hold);
    sc_seed(sea.seed * 2654435761u + 7u);
    r8_dark(SEA_DARK);
    sea_light();
    sea_palette();
    sea.brk_u = sea.foam_t = -1.0f;
    sea.set_left = (int8_t)(3 + (int)(sc_rnd() % 3u));
    sea.wave_next = 3.0f + 4.0f * sc_frand();          /* (a breaker soon) */
    cd_init(seed);
    cd_activity((float)kv[SEA_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[SEA_K_ECHO] * 0.01f);
    cd_change_mode(1);                                /* (the key's drift: always slow) */
    if (m > 0)
        cd_tune(SEA_MOOD_SCALE[m], 0.0f);
    cd_range(SEA_KLO, SEA_KN);
    fm_part_patch(1, SEA_TONE_SLOT[kv[SEA_K_TONE] % SEA_NTONE]);   /* the glints */
    fm_part_patch(2, FM_ENG_SLOT + FM_ES_TRIPAD);     /* the drone: the sea's triangles, warm */
    fm_part_patch(3, FM_ENG_SLOT + FM_ES_HOLLOW);     /* a breaker's bowl, an octave up (the accent track: hollow,
                                                       * not the glints' triangle) */
    fm_part_patch(4, FM_ENG_SLOT + FM_ES_TRIPAD);     /* the bass */
    fm_part_patch(5, ZN_DEEP_PAD);                    /* (MIDI in's alone: the scene plays four) */
    fm_part_release(1, 2600);
    fm_part_release(2, 4000);
    fm_part_release(3, 4000);
    fm_part_release(4, 5000);
    fm_part_release(5, 4000);
    sea_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 10);
    fm_bed_style(FM_BED_WIND, kv[SEA_K_WINDIS]);
    fm_bed(FM_BED_RAIN, 0);
    cd_melody(kv[SEA_K_PHRASE] == 1);
    cd_arc_amount((float)kv[SEA_K_TIDE] * 0.01f);
    cd_depth_send(kv[SEA_K_WARMTH]);
}

SC_SMALL static void sea_leave(void)
{
    cd_stop();
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void sea_knob(int i, int32_t e)
{
    if (i == SEA_K_MOOD) {                            /* a mood: every knob to the sound, its time and scale */
        int m = sc_mood_base(sea.kv[SEA_K_MOOD], SEA_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != SEA_K_SPACE)
                sea_knob(j, 0);
        cd_tune(SEA_MOOD_SCALE[m], 0.0f);
        sea.hold = SEA_MOOD_DAY[m];
        return;
    }
    if (i == SEA_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || SEA_KNOB[i][1] <= SEA_KNOB[i][0])
        return;
    if (i == SEA_K_WINDIS)
        sc_air_wrap(&sea.kv[i], e);
    else if (i == SEA_K_TONE || i == SEA_K_SEAIS || i == SEA_K_PHRASE)
        sc_knob_wrap(&sea.kv[i], e, SEA_KNOB[i][0], SEA_KNOB[i][1]);
    else
        sc_knob_turn(&sea.kv[i], e, SEA_KNOB[i][0], SEA_KNOB[i][1], SEA_KNOB[i][2]);
    switch (i) {
    case SEA_K_ACT: cd_activity((float)sea.kv[SEA_K_ACT] * 0.01f); break;
    case SEA_K_TONE: fm_part_patch(1, SEA_TONE_SLOT[sea.kv[SEA_K_TONE] % SEA_NTONE]); break;
    case SEA_K_NOTES: case SEA_K_DRONE: case SEA_K_WIND: case SEA_K_SEA: case SEA_K_SEAIS: sea_mix(); break;
    case SEA_K_WINDIS: fm_bed_style(FM_BED_WIND, sea.kv[SEA_K_WINDIS]); break;
    case SEA_K_ECHO: cd_echo_amount((float)sea.kv[SEA_K_ECHO] * 0.01f); break;
    case SEA_K_WARMTH: cd_depth_send(sea.kv[SEA_K_WARMTH]); break;
    case SEA_K_CLOUDS:
        if (e)
            sea_background();                         /* (a turn now and then: the sky drawn again) */
        break;
    case SEA_K_PHRASE: cd_melody(sea.kv[SEA_K_PHRASE] == 1); break;
    case SEA_K_TIDE: cd_arc_amount((float)sea.kv[SEA_K_TIDE] * 0.01f); break;
    default: break;                                   /* (Waves: the breakers read it as they come) */
    }
}

SC_SMALL static void sea_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Waves", "Clouds", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != SEA_K_SPACE && SEA_KNOB[i][1] <= SEA_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case SEA_K_MOOD: copy_str(val, SEA_MOOD_NAME[sc_mood_base(sea.kv[SEA_K_MOOD], SEA_NMOOD)], 11); break;
    case SEA_K_TONE: copy_str(val, SEA_TONE_NAME[sea.kv[SEA_K_TONE] % SEA_NTONE], 11); break;
    case SEA_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case SEA_K_SEAIS: copy_str(val, sea.kv[SEA_K_SEAIS] ? SC_WATER_NAME[(sea.kv[SEA_K_SEAIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case SEA_K_WINDIS: copy_str(val, AIR[sea.kv[SEA_K_WINDIS] & 3], 11); break;
    case SEA_K_PHRASE: copy_str(val, PHRASE[sea.kv[SEA_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)sea.kv[i], val); break;
    }
}

/* a new picture (PLAY; the glue fades through dark): the sea goes on */
SC_SMALL static void sea_regrow(uint32_t seed)
{
    int i;
    sea.seed = seed | 1u;
    sea_place();
    sc_moon_repick(&sea.mn, 1.0f, sea.seed * 2654435761u + 11u);
    for (i = 0; i < SEA_NBL; i++)                     /* (a blot on the picture before) */
        sea.bl[i].t = -1.0f;
    sea_background();
}

/* a mood as it was made (the glue keeps the player's tweaks): the defaults, then the mood's own */
SC_SMALL static void sea_mood_kv(int m, int16_t *kv)
{
    sea_defaults(kv);
    m = sc_mood_base(m, SEA_NMOOD);
    kv[SEA_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, SEA_MOODS[m], 5);
}
static const char *sea_mood_name(int m) { return SEA_MOOD_NAME[sc_mood_base(m, SEA_NMOOD)]; }

static const scene_t SCENE_SEA = {"Sunset", 1, sea_defaults, sea_enter, sea_leave, sea_background, sea_step, sea_draw,
                                  sea_key, sea_knob, sea_knob_text, sea_regrow, 1, 0, SEA_NMOOD, sea_mood_kv,
                                  sea_mood_name};
