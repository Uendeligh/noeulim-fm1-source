/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Snowfield: a snowy field under far mountains, spruces near, the night sky, painted in
 * ink (the sky washed, the snow left as the paper). A flake settling becomes a note at its place
 * across (the conductor picks it), a clump of snow falling from a branch a low bell; each heard, a blot of ink. Its
 * frame follows the Sunset Sea's (scene_sea.c: the knob and mood tables, enter and leave, the day and its colors); its
 * picture and its world are its own. Included by ui.c.
 *
 *   the day      sn.day: 0 dawn, 0.25 noon, 0.5 sundown, 0.75 midnight (the host's dayat: the same); Natural goes
 *                round in 30 minutes, a mood holds its own time (sc_glide)
 *   the weather  sn.veil 0..1: how grey the sky, following the snow falling (Snow; in Natural it comes and goes)
 *   the knobs    Scene: Mood, Activity, Tone, Space / Volume: Notes, Drone, Wind, Water / Nature: Snow, Gusts, the
 *                wind's kind, the water's / Music: Echo, Warmth, Phrase, Tide (ui.c AMB_AT puts them on the pages) */

enum { SN_K_MOOD, SN_K_ACT, SN_K_TONE, SN_K_SPACE, SN_K_NOTES, SN_K_DRONE, SN_K_WIND, SN_K_WATER, SN_K_WINDIS,
       SN_K_WATERIS, SN_K_ECHO, SN_K_WARMTH, SN_K_SNOW, SN_K_GUSTS, SN_K_PHRASE, SN_K_TIDE };
#define SN_NTONE 4
static const uint8_t SN_TONE_SLOT[SN_NTONE] = {ZN_BELL, ZN_DROP, ZN_MALLET, FM_P_HARP};
static const char *const SN_TONE_NAME[SN_NTONE] = {"Bell", "Drop", "Mallet", "Harp"};
static const int16_t SN_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, SN_NTONE - 1, 1, 2}, {0, 0, 0, 0},   /* Mood (Natural), Activity, Tone
                                                                            * (Mallet: snow muffles), Space */
    {0, 100, 1, 55}, {0, 100, 1, 30}, {0, 100, 1, 35}, {0, 100, 1, 30},     /* Volume: set by ear */
    {0, 3, 1, FM_AIR_BREEZE_SYNTH}, {0, FM_WATER_RAIN + 1, 1, 0}, {0, 100, 1, 45}, {0, 100, 1, 15},
                                                                            /* the wind's kind, the water's (off:
                                                                             * a brook under the snow if wanted),
                                                                             * Echo, Warmth */
    {0, 100, 1, 45}, {0, 100, 1, 30}, {0, 1, 1, 0}, {0, 100, 1, 50},        /* Snow, Gusts, Phrase (Free, Loops),
                                                                            * Tide */
};
/* the moods: Natural (the day going round), then four that hold their time */
#define SN_NMOOD 5
static const char *const SN_MOOD_NAME[SN_NMOOD] = {"Natural", "Snowfall", "Blue Hour", "Blizzard", "Starlit"};
static const float SN_MOOD_DAY[SN_NMOOD] = {-1.0f, 0.30f, 0.545f, 0.38f, 0.80f};
static const int8_t SN_MOOD_SCALE[SN_NMOOD] = {-1, SC_BRIGHT, SC_MINYO, SC_MINYO, SC_YO};   /* (the bright
                                                       * pentatonic in the falling snow, gyemyeon's steps at blue hour
                                                       * and in the storm, pyeongjo's on a clear night) */
static const sc_set_t SN_MOODS[SN_NMOOD][6] = {
    {{SN_K_ACT, 30}, {SN_K_DRONE, 30}, {SN_K_WIND, 35}, {SN_K_SNOW, 45}, {SN_K_GUSTS, 30}, {SN_K_ECHO, 45}},
    {{SN_K_ACT, 34}, {SN_K_DRONE, 25}, {SN_K_WIND, 30}, {SN_K_SNOW, 75}, {SN_K_GUSTS, 20}, {SN_K_ECHO, 40}},
    {{SN_K_ACT, 24}, {SN_K_DRONE, 38}, {SN_K_WIND, 28}, {SN_K_SNOW, 25}, {SN_K_GUSTS, 15}, {SN_K_ECHO, 50}},
    {{SN_K_ACT, 40}, {SN_K_DRONE, 35}, {SN_K_WIND, 55}, {SN_K_SNOW, 100}, {SN_K_GUSTS, 90}, {SN_K_ECHO, 30}},
    {{SN_K_ACT, 20}, {SN_K_DRONE, 34}, {SN_K_WIND, 22}, {SN_K_SNOW, 8}, {SN_K_GUSTS, 10}, {SN_K_ECHO, 55}},
};

/* the palette's places (the open sky lowest: the sun and the moon are drawn only over what is below SN_C_CLOUD) */
enum {
    SN_C_SKY = 0,      /* SN_NB bands (overhead .. the horizon) x 3: the wash on the paper, a fibre, the Milky Way (the
                        * night's wash thinner there) */
    SN_C_STAR = 48,    /* SN_NB: a point left unpainted in the night's wash, by band (the band's own by day) */
    SN_C_CLOUD = 64,   /* SN_NB x 2: snow cloud, a wash light and darker */
    SN_C_SUN = 96,     /* 6: its rim, its body's tones */
    SN_C_MOON = 102,   /* 2: sc_ink_moon's lit, its night side */
    SN_C_HALO = 104,   /* 4: its light round it, brightest first */
    SN_C_FAR = 108,    /* SN_NFAR: the far range and its forest: their snow (lost in a snow sky's grey) .. their ink */
    SN_C_INK = 124,    /* SN_NI: the snow (the paper left) .. the darkest ink: the near range, the field, the spruces */
    SN_C_FLAKE = 188,  /* 4: a flake over the dark (the sky, the needles): white, near .. far */
    SN_C_FLINK = 192,  /* 4: a flake over the snow: a dot of light ink, near .. far */
    SN_C_SPARK = 196,  /* 2: a glitter on the snow */
};
#define SN_NB 16
#define SN_NFAR 16
#define SN_NI 64
#define SN_W 240
#define SN_H R8_VIEW_H                                /* the picture's rows (all on the screen) */
#define SN_K ((float)SN_H / 240.0f)                   /* (those rows to the 240 it was first laid out on) */
#define SN_SUN_A 46.7f                                /* the sun's path: its height over the field's edge at noon */
#define SN_MOON_A 65.0f                               /* the moon's: from 24 under the field's edge to 41 over it (the
                                                       * largest, its light round it, inside the picture's top with
                                                       * the edge at 73, the highest) */
#define SN_DARK 80                                    /* the panel's dark curve (render8.c r8_dark), as every scene */
#define SN_NTREE 9                                    /* spruces: a few small out on the field, the near ones */
#define SN_NF 160                                     /* snowflakes at most */
#define SN_NCLUMP 3                                   /* clumps of snow falling at once */
#define SN_NBL 6                                      /* blots of ink at once (a clump landed, a flake heard, a key) */
#define SN_KLO 7                                      /* the flakes' notes: white keys 7..15 (high and clear) */
#define SN_KN 9

/* the light through the day: keyframes, mixed (0 dawn, 0.25 noon, 0.5 sundown, 0.75 midnight). A winter's ink
 * painting: the sky washed, the snow left as the paper; a low sun; indigo over the sky and, more lightly, over the
 * snow at night (the moon lights it again) */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red, grey;         /* the paper; the wash overhead, its color at the horizon; the
                                                       * ink; the sun's red; a snow sky's grey */
    uint8_t top_amt, hor_amt, sun, stars, land;       /* how much wash overhead, at the horizon; how strong the sun's
                                                       * red; the stars (the night); the night's wash on the snow */
} sn_key_t;
static const sn_key_t SN_KEYS[] = {
    {0.00f, 0xE8E4DCu, 0x56607Eu, 0xE0B4A4u, 0x1E2230u, 0xD0684Au, 0x8A8E9Au, 110, 80, 150, 60, 70},
    {0.08f, 0xF0EEE8u, 0x7C8CA8u, 0xE6E2DCu, 0x1C2028u, 0xD47454u, 0xA4A8B2u, 50, 20, 90, 0, 0},
    {0.25f, 0xF3F2ECu, 0x8496B2u, 0xEAEAE6u, 0x1A1E26u, 0xD26048u, 0xA8ACB4u, 45, 12, 80, 0, 0},
    {0.40f, 0xF2EEE4u, 0x8890AEu, 0xE8D4BCu, 0x1C1E26u, 0xCE5A3Eu, 0xA4A4ACu, 50, 30, 130, 0, 5},
    {0.46f, 0xF0E6D6u, 0x7C7EA0u, 0xE6B88Cu, 0x1E1E28u, 0xCC4C34u, 0x9C98A0u, 60, 60, 200, 0, 15},
    {0.50f, 0xEEDECEu, 0x60648Eu, 0xE09A7Au, 0x201E2Au, 0xC8402Eu, 0x8E8894u, 85, 85, 240, 0, 35},
    {0.545f, 0xDCE0EAu, 0x223464u, 0x5A72A8u, 0x101A30u, 0xB04038u, 0x5C6480u, 170, 120, 60, 40, 110},
    {0.64f, 0xD6DAE2u, 0x121A38u, 0x2E3C68u, 0x080C1Au, 0xA03430u, 0x3A4058u, 215, 175, 0, 230, 150},
    {0.75f, 0xD8DCE4u, 0x0E1632u, 0x26325Eu, 0x060A16u, 0xA03430u, 0x343A52u, 225, 190, 0, 255, 160},
    {0.92f, 0xD8D8DCu, 0x1A2244u, 0x5C5878u, 0x0A0E1Cu, 0xB04030u, 0x404458u, 200, 150, 40, 190, 130},
};
#define SN_NKEY ((int)(sizeof SN_KEYS / sizeof SN_KEYS[0]))

typedef struct {
    float x, y, z, ph, land;                          /* z 0 far .. 1 near; land >= 0: settled, s ago */
    uint8_t on;
} sn_flake_t;
static sn_flake_t sn_f[SN_NF] OM_POOL;

typedef struct {
    float x, y, vy, yl, st, t, rx, ry, rt;            /* falling (t < 0) to row yl, then its dust (t s); where it
                                                       * came off the bough, rt s ago */
    uint8_t on;
} sn_clump_t;
typedef struct {
    float x, y, r, amt, t, life;                      /* where, how far it spreads and its ink; t s old (< 0: none) */
    uint32_t salt;                                    /* (its own outline) */
} sn_blot_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t, drift;                        /* the time of day; a mood's (< 0: none, Natural); the
                                                       * scene's own clock, seconds (folded: clk); the gusts summed
                                                       * (what the snow blown low has gone, 0..300) */
    sc_clock_t clk;
    sc_glide_t glide;
    sc_moon_t mn;
    int16_t hy, sx;                                   /* the field's far edge (row), the sun's column */
    int8_t wdir;                                      /* the wind's way across (1: to the right) */
    uint8_t ntree;
    sc_tree_t tree[SN_NTREE];                         /* far to near */
    float sun_e, spark, night, wph;                   /* the sun's height (-1..1), the glitter on the snow, the night
                                                       * (0..1), the weather's phase */
    float moon_x, moon_y, moon_up, moon_seen;
    float snow, veil, gust, gust_to, gust_next, wind; /* the snow falling 0..1, the sky's grey, the gust now and
                                                       * where it is going, the wind across (px/s) */
    float gk;                                         /* Gusts 0..1 as the wind has it (a mood's reached over some s) */
    uint8_t chimed;                                   /* the wind chime has rung in this gust */
    float clump_next;
    sn_clump_t cl[SN_NCLUMP];
    sn_blot_t bl[SN_NBL];
    int16_t bed_sent;                                 /* the wind's level last sent */
    uint32_t flakes, clumps, keys;                    /* (counted, for the tests) */
} sn;

/* ---------------------------------------------------------------- picture --- */
static float sn_noise2(float x, float y, uint32_t salt) { return sc_noise2(x, y, salt, sn.seed); }
static float sn_noise(float x, uint32_t salt) { return sc_noise2(x, 0.0f, salt, sn.seed); }

/* the colors now: the keyframes either side of the day, mixed, then the weather over them */
static void sn_palette(void)
{
    const sn_key_t *a = &SN_KEYS[SN_NKEY - 1], *b = &SN_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, sa, st, la, v = sn.veil, mo = sn.moon_up, hz;
    uint32_t paper, top, hor, ink, red, grey, lit, land, inkv, band[SN_NB], c;
    int i, j;
    for (i = 0; i + 1 < SN_NKEY; i++)
        if (sn.day >= SN_KEYS[i].day && sn.day < SN_KEYS[i + 1].day) {
            a = &SN_KEYS[i];
            b = &SN_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (sn.day >= SN_KEYS[SN_NKEY - 1].day) {         /* (round past midnight to dawn) */
        a = &SN_KEYS[SN_NKEY - 1];
        b = &SN_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((sn.day < da ? sn.day + 1.0f : sn.day) - da) / (db - da));
    paper = r8_mix(a->paper, b->paper, u);
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
    red = r8_mix(a->red, b->red, u);
    grey = r8_mix(a->grey, b->grey, u);
#define SN_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = SN_LERP(top_amt);
    ha = SN_LERP(hor_amt);
    sa = SN_LERP(sun);
    st = SN_LERP(stars);
    la = SN_LERP(land);
#undef SN_LERP
    sn.night = st;
    /* under a snow sky: the sky its grey, the stars and the sun all but gone, the far range lost in it, the ink softer */
    st *= (1.0f - v) * (1.0f - v);
    sa *= 1.0f - 0.65f * v;
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);
    for (i = 0; i < SN_NB; i++) {                     /* the sky's bands: the wash on the paper, the snow sky's grey */
        float w = (float)i / (float)(SN_NB - 1), tw = 0.7f + 0.2f * fm_sin_turns(sn.t * 0.21f + (float)i * 0.41f) +
                                                             0.1f * fm_sin_turns(sn.t * 0.37f + (float)i * 0.73f);   /* (two
                                                       * periods: the bands not twinkling to one beat) */
        c = r8_mix(paper, r8_mix(top, hor, w), ta + (ha - ta) * w);
        c = r8_mix(c, grey, v * (0.8f - 0.3f * w));
        band[i] = c;
        r8_pal_set(SN_C_SKY + i * 3, c);
        r8_pal_set(SN_C_SKY + i * 3 + 1, r8_mix(c, ink, 0.05f));
        r8_pal_set(SN_C_SKY + i * 3 + 2, r8_mix(c, lit, st * 0.2f));
        r8_pal_set(SN_C_STAR + i, r8_mix(c, lit, st * tw * (w < 0.8f ? 0.85f : 0.35f)));
        r8_pal_set(SN_C_CLOUD + i * 2, r8_mix(c, r8_mix(ink, grey, 0.5f), 0.045f + 0.11f * v + 0.06f * st));
        r8_pal_set(SN_C_CLOUD + i * 2 + 1, r8_mix(c, r8_mix(ink, grey, 0.5f), 0.09f + 0.18f * v + 0.1f * st));
    }
    /* the snow: the paper, the night's wash on it (the moon lighting it again) */
    land = r8_mix(paper, r8_mix(top, hor, 0.6f), la * (1.0f - 0.45f * mo));
    land = r8_mix(land, hor, 0.1f * sa * (1.0f - la));
    inkv = r8_mix(ink, grey, 0.3f * v);
    r8_pal_set(SN_C_SUN, r8_mix(r8_mix(band[12], red, sa), 0x902418u, 0.2f * sa));
    for (j = 0; j < 5; j++)
        r8_pal_set(SN_C_SUN + 1 + j, r8_mix(band[12], r8_mix(red, paper, 0.07f * (float)j), sa));
    r8_pal_set(SN_C_MOON, r8_mix(lit, band[8], 0.8f * v));
    i = (int)(sn.moon_y * (float)(SN_NB - 1) / (float)sn.hy);   /* its night side: the sky at its height */
    r8_pal_set(SN_C_MOON + 1, r8_mix(band[i < 0 ? 0 : i > SN_NB - 1 ? SN_NB - 1 : i], lit, 0.07f * (1.0f - v)));
    for (j = 0; j < 4; j++)
        r8_pal_set(SN_C_HALO + j, r8_mix(band[8], paper, (0.3f - 0.07f * (float)j) * st));
    hz = 0.2f + 0.75f * v;
    r8_pal_ramp(SN_C_FAR, SN_NFAR, r8_mix(land, band[13], hz), r8_mix(r8_mix(land, inkv, 0.6f), band[13], hz));
    r8_pal_ramp(SN_C_INK, SN_NI, land, inkv);
    for (j = 0; j < 4; j++) {
        r8_pal_set(SN_C_FLAKE + j, r8_mix(r8_mix(0xFFFFFFu, land, 0.15f), band[10], 0.2f * (float)j));
        r8_pal_set(SN_C_FLINK + j, r8_mix(land, inkv, 0.3f - 0.06f * (float)j));
    }
    r8_pal_set(SN_C_SPARK, 0xFFFFFFu);
    r8_pal_set(SN_C_SPARK + 1, r8_mix(0xFFFFFFu, land, 0.5f));
    r8_pal_commit(0xFFFFFFu, 0, 0);
}

/* the picture's own places, from its seed: the field's edge, the sun's column, the wind's way, the spruces */
SC_SMALL static void sn_place(void)
{
    uint32_t keep = sc_rnd_state, h;
    int i, j, nn, nm, side;
    sc_seed(sn.seed * 2654435761u + 9u);
    h = sc_rnd();
    sn.hy = (int16_t)(73 + (int)(h >> 8 & 15u) * 9 / 15);
    sn.sx = (int16_t)(46 + (int)(h >> 12 & 127u) * 148 / 127);
    sn.wdir = (int8_t)(h >> 20 & 1u ? 1 : -1);
    side = (int)(h >> 21 & 1u);                       /* the near spruces' side (1: the right) */
    nm = 2 + (int)(sc_rnd() % 3u);                    /* out on the field: 2..4, small */
    nn = 3 + (int)(sc_rnd() % 3u);                    /* near: 3..5 in a group, the fifth on the other side */
    sn.ntree = 0;
    for (i = 0; i < nm; i++) {                        /* (their heights: 0.8 of what they had at 240 for the same
                                                       * place, the near ones' tops inside the picture) */
        sc_tree_t *t = &sn.tree[sn.ntree++];
        t->yb = (int16_t)(sn.hy + 7 + (int)(sc_frand() * 16.3f));
        t->x = (int16_t)(14.0f + sc_frand() * 212.0f);
        t->h = (int16_t)(0.8f * ((float)(t->yb - sn.hy) * (1.0f / SN_K) * (0.9f + 0.5f * sc_frand()) + 8.0f));
    }
    for (i = 0; i < nn; i++) {
        sc_tree_t *t = &sn.tree[sn.ntree++];
        float c = side ? 190.0f : 50.0f;
        if (i == 4)
            c = 240.0f - c;
        t->yb = (int16_t)(107 + (int)(sc_frand() * 27.0f));
        t->x = (int16_t)(c + (sc_frand() - 0.5f) * 76.0f);
        t->h = (int16_t)(0.8f * (((float)t->yb * (1.0f / SN_K) - 150.0f) * (1.15f + 0.35f * sc_frand()) + 22.0f));
    }
    for (i = 1; i < sn.ntree; i++)                    /* far to near: drawn in that order */
        for (j = i; j > 0 && sn.tree[j].yb < sn.tree[j - 1].yb; j--) {
            sc_tree_t s = sn.tree[j];
            sn.tree[j] = sn.tree[j - 1];
            sn.tree[j - 1] = s;
        }
    sn.wph = (float)(h >> 24) * (1.0f / 256.0f);
    sc_rnd_state = keep;
}

/* the far range's and the near range's heights at column x, px above the field's edge as at 240 (x SN_K on the
 * picture; their light from these, as it was: ridged, sharp summits, soft saddles); the low hill under the far
 * forest */
static float sn_ridged(float x, uint32_t salt) { return 1.0f - fm_fabsf(2.0f * sn_noise(x, salt) - 1.0f); }
static float sn_far(int32_t x)
{
    float u = (float)x, r = sn_ridged(u * (1.0f / 80.0f), 14);
    return 16.0f + 30.0f * r * r + 8.0f * sn_ridged(u * (1.0f / 27.0f), 15) * r + 2.0f * sn_noise(u * 0.2f, 16);
}
static float sn_ridge(int32_t x)
{
    float u = (float)x, r = sn_ridged(u * (1.0f / 74.0f), 11);
    return 3.0f + 32.0f * r * r + 13.0f * sn_ridged(u * (1.0f / 23.0f), 12) * (0.3f + 0.7f * r) +
           3.0f * sn_noise(u * (1.0f / 5.0f), 13);
}
static float sn_hill(int32_t x) { return 2.3f + 4.7f * sn_noise((float)x * (1.0f / 40.0f), 21) + 1.75f * sn_noise((float)x * (1.0f / 11.0f), 22); }

/* the sky: the wash's bands (their steps mixed by the paper's grain), the Milky Way where the night's wash is
 * thinner, snow cloud lying low, the stars to be left unpainted */
SC_SMALL static void sn_sky(void)
{
    int32_t x, y, i, hy = sn.hy;
    uint8_t *px = r8_bg.px;
    float m0 = 3.5f + 23.3f * sc_frand(), m1 = 3.5f + 23.3f * sc_frand();   /* the Milky Way's ends, across */
    for (y = 0; y < hy; y++) {
        int32_t f = y * (SN_NB - 1) * 16 / hy;
        uint8_t *p = px + y * SN_W;
        for (x = 0; x < SN_W; x++) {
            float mc = m0 + (m1 - m0) * (float)x * (1.0f / 240.0f), dm = ((float)y - mc) * (1.0f / 9.3f), cl;
            int32_t b = (f >> 4) + sc_mott(x, y, f & 15, sn.seed);
            b = b > SN_NB - 1 ? SN_NB - 1 : b;
            p[x] = (uint8_t)(SN_C_SKY + b * 3 + sc_fibre(x, y, sn.seed));
            if (dm * dm < 1.0f && y < hy * 3 / 5) {   /* the Milky Way: streaky along its length, a dark rift */
                float a = (float)x, t = dm + 0.18f * fm_sin_turns(a * 0.006f + m0 * 0.1f),
                      n = 0.65f * sn_noise2(a * 0.05f, t * 3.0f, 3) + 0.35f * sn_noise2(a * 0.16f, t * 7.0f, 4),
                      dens = (1.0f - dm * dm) * (1.0f - dm * dm) * (0.2f + 1.3f * n) - 0.42f;
                if (fm_fabsf(t - 0.12f) < 0.1f + 0.08f * sn_noise(a * 0.04f, 5))
                    dens -= 0.3f;
                if (dens > 0.0f && sc_mott(x, y, (int)(dens * 26.0f), sn.seed + 1u))
                    p[x] = (uint8_t)(SN_C_SKY + b * 3 + 2);
            }
            cl = y > hy / 3 ? 0.65f * sn_noise2((float)x * 0.013f + (float)y * 0.006f, (float)y * 0.1f, 6) +
                                  0.35f * sn_noise2((float)x * 0.05f, (float)y * 0.4f, 7) : 0.0f;   /* clouds lie low,
                                                       * streaked by the brush */
            if (cl > 0.53f && sc_mott(x + 3, y, (int32_t)((cl - 0.53f) * 160.0f), sn.seed)) {
                int32_t k = (int32_t)((cl - 0.6f) * 90.0f);
                p[x] = (uint8_t)(SN_C_CLOUD + b * 2 + (k > 0 && sc_mott(x + 1, y, k, sn.seed)));
            }
        }
    }
    for (i = 0; i < 111; i++) {                       /* stars: more overhead and along the Milky Way (as far apart as
                                                       * at 240: 190 on its rows) */
        float v = sc_frand();
        x = (int32_t)(sc_frand() * (float)SN_W);
        if (i < 47)
            y = (int32_t)(m0 + (m1 - m0) * (float)x * (1.0f / 240.0f) + (v - 0.5f) * 16.3f * sc_frand());
        else
            y = (int32_t)((float)hy * 0.85f * v * v);
        if (y >= 0 && y < hy - 4 && px[y * SN_W + x] < SN_C_STAR)
            r8_pset(&r8_bg, x, y, (uint8_t)(SN_C_STAR + y * (SN_NB - 1) / hy));
    }
}

/* the near range's spurs: ridged noise slanting down both ways */
static float sn_spur(int32_t x, int32_t y)
{
    float a = (float)x, b = (float)y;
    return 1.0f - fm_fabsf(2.0f * sn_noise2(a * 0.055f + b * 0.05f, b * 0.03f, 18) - 1.0f) +
           0.7f * (1.0f - fm_fabsf(2.0f * sn_noise2(a * 0.055f - b * 0.05f, b * 0.03f + 9.0f, 19) - 1.0f));
}
/* the mountains, their snow left as the paper: a far range pale in the haze, its shaded faces a light wash and its
 * ridge a fine line; a nearer one, its ridge a pressed line, its faces away from the light washed and grained with
 * strokes (준), rock dark in the steep gullies; a low hill under the far forest, small spruces in ink, snow on them */
SC_SMALL static void sn_mountains(void)
{
    int32_t x, y, i, hy = sn.hy;
    uint8_t *px = r8_bg.px;
    float ls = sn.sx >= 120 ? 1.0f : -1.0f;           /* (the light's side) */
    for (x = 0; x < SN_W; x++) {
        float hf = sn_far(x), lf = (sn_far(x - 2) - sn_far(x + 2)) * ls * 0.3f;
        int32_t top = hy - (int32_t)(hf * SN_K);
        for (y = top; y < hy; y++) {                  /* the far range: its snow, its shade, its ridge */
            float dd = (float)(y - top), near = sc_smooth(1.0f - dd * (1.0f / 5.8f)),
                  t = near * lf + (1.0f - near) * (sn_spur(x * 2 - 1 + 300, y * 2) - sn_spur(x * 2 + 1 + 300, y * 2)) * ls * 1.4f,
                  d = dd < 1.2f ? 0.5f : fm_clampf(-t * 1.2f, 0.0f, 0.6f) * sc_smooth((float)(hy - y) * 0.15f);
            px[y * SN_W + x] = (uint8_t)(SN_C_FAR + sc_fibre(x, y, sn.seed));
            sc_ink(px + y * SN_W + x, x, y, d, SN_C_FAR, SN_NFAR, sn.seed);
        }
    }
    for (x = 0; x < SN_W; x++) {
        float hn = sn_ridge(x), ln = (sn_ridge(x - 1) - sn_ridge(x + 1)) * ls * 0.6f;
        int32_t top = hy - (int32_t)(hn * SN_K);
        for (y = top; y < hy; y++) {                  /* the near range */
            int32_t dd = y - top;
            float near = sc_smooth(1.0f - (float)dd * (1.0f / 8.2f)),    /* (the crest's own slope near the top) */
                  sp = (sn_spur(x - 1, y) - sn_spur(x + 1, y)) * ls * 2.2f, lit = near * ln + (1.0f - near) * sp,
                  gully = sn_noise2((float)x * 0.3f, (float)y * 0.08f + (float)x * 0.04f, 16), d;
            uint8_t *p = px + y * SN_W + x;
            *p = (uint8_t)(SN_C_INK + sc_fibre(x, y, sn.seed));
            d = fm_clampf(-lit * 0.8f - 0.02f, 0.0f, 0.5f) * (0.5f + 1.0f * sn_noise2((float)x * 0.2f, (float)y * 0.35f, 17));
            if (lit < -0.12f && gully > 0.62f - 0.0069f * (float)dd && dd > 3)
                d = 0.62f;                            /* rock in the shade, where it is too steep for snow */
            if (dd < 3)
                d = fm_maxf(d, (dd == 0 ? 0.72f : dd == 1 ? 0.42f : 0.12f) * (0.7f + 0.5f * sn_noise((float)x * 0.15f, 20)));   /* its
                                                       * ridge, a pressed line */
            sc_ink(p, x, y, d * sc_smooth((float)(hy - y) * 0.12f + 0.3f), SN_C_INK, SN_NI, sn.seed);
        }
        for (y = hy - (int32_t)sn_hill(x); y < hy; y++)   /* the hill under the forest, snow */
            px[y * SN_W + x] = (uint8_t)(SN_C_INK + sc_fibre(x, y, sn.seed));
        y = hy - (int32_t)sn_hill(x);
        sc_ink(px + y * SN_W + x, x, y, 0.2f, SN_C_INK, SN_NI, sn.seed);
    }
    for (i = 0; i < 128; i++) {                       /* the near range's grain: strokes down its shaded faces; trees
                                                       * in the snow low on them, dots (as many to its rows as at 240:
                                                       * 220) */
        int32_t x0 = (int32_t)(sc_frand() * (float)SN_W), top = hy - (int32_t)(sn_ridge(x0) * SN_K), y0;
        float len, sh;
        if (hy - top < 5)
            continue;
        y0 = top + 2 + (int32_t)(sc_frand() * (float)(hy - top - 2) * (i < 93 ? 0.6f : 1.0f));
        sh = (sn_spur(x0 - 1, y0) - sn_spur(x0 + 1, y0)) * ls;
        if (i >= 93) {
            if (y0 > top + (hy - top) / 2 && sh < 0.1f)
                sc_stroke(&r8_bg, (float)x0 - 1.0f, (float)y0, (float)x0 + 1.0f, (float)y0 + 0.3f, 0.7f, 0.5f, 0.6f, 0.0f,
                          SN_C_INK, SN_NI, sn.seed);
            continue;
        }
        if (sh > -0.04f)
            continue;
        len = 5.0f + 12.0f * sc_frand();
        sc_stroke(&r8_bg, (float)x0, (float)y0, (float)x0 - ls * len * 0.5f, (float)y0 + len, 0.7f, 0.35f,
                  0.35f + 0.25f * sc_frand(), 0.35f, SN_C_INK, SN_NI, sn.seed);
    }
    for (i = 0; i < 150; i++) {                       /* the far forest: further up the hill first, in patches */
        float fx = -3.0f + 246.0f * sc_frand(), fh;
        int32_t cx = (int32_t)fx, base, th, r, dx, yh;
        if (sc_frand() > 0.15f + 1.0f * sn_noise(fx * (1.0f / 30.0f), 23))
            continue;
        yh = hy - (int32_t)sn_hill(cx);
        base = yh + 1 + (int32_t)((float)(hy - yh + 2) * (float)i * (1.0f / 150.0f));
        fh = 3.0f + 7.0f * sc_frand() * sc_frand();
        th = (int32_t)fh;
        for (r = 0; r <= th; r++) {
            int32_t yy = base - th + r, hw = (int32_t)((float)r * 0.4f + 0.3f);
            if (yy < 0 || yy > hy)
                continue;
            for (dx = -hw; dx <= hw; dx++) {
                int32_t xx = cx + dx;
                if (xx < 0 || xx >= SN_W)
                    continue;
                if (r > 0 && (r % 3) == 1 && (float)dx * ls >= 0.0f && (sc_hash(xx, yy, 24, sn.seed) >> 30) != 0)
                    px[yy * SN_W + xx] = SN_C_INK;    /* snow on a bough: the paper */
                else
                    sc_ink(px + yy * SN_W + xx, xx, yy, 0.5f + ((float)dx * ls > 0.0f ? 0.0f : 0.15f), SN_C_INK, SN_NI, sn.seed);
            }
        }
    }
}

/* the field, its snow the paper: drifts the wind laid (a faint wash in the shadow past each crest, closer together far
 * off), the spruces' long shadows, a few buried humps; a line of prints */
SC_SMALL static void sn_field(void)
{
    int32_t x, y, i, hy = sn.hy;
    uint8_t *px = r8_bg.px;
    float ph1 = sc_frand(), ph2 = sc_frand();
    for (y = hy; y < SN_H; y++) {
        float d = (float)(y - hy) / (float)(SN_H - hy), z = 1.0f / (d + 0.07f), k = sc_smooth(d * 2.2f + 0.1f);
        uint8_t *p = px + y * SN_W;
        for (x = 0; x < SN_W; x++) {
            float X = (float)(x - 120) * (1.0f / 100.0f) / (d + 0.07f),
                  ph = z * 0.32f + 0.22f * fm_sin_turns(X * 0.09f + ph1) + 0.1f * fm_sin_turns(X * 0.31f + ph2), g;
            g = ph - fm_floorf(ph);
            p[x] = (uint8_t)(SN_C_INK + sc_fibre(x, y, sn.seed));
            if (g > 0.78f)                            /* (the shadow past a drift's crest) */
                sc_ink(p + x, x, y, (0.03f + 0.1f * k) * sc_smooth((g - 0.78f) * 12.0f) *
                                        (0.6f + 0.8f * sn_noise2((float)x * 0.08f, (float)y * 0.5f, 31)),
                       SN_C_INK, SN_NI, sn.seed);
        }
    }
    for (i = 0; i < 5; i++) {                         /* humps: snow over a stone or a bush, a line under it */
        float cx = 10.0f + 220.0f * sc_frand(), by = (float)hy + 6.0f + (float)(SN_H - hy - 8) * sc_frand(),
              d = (by - (float)hy) / (float)(SN_H - hy), rx = 4.0f + 16.0f * d * (0.6f + 0.6f * sc_frand()), ry = rx * 0.34f,
              ls = (float)sn.sx > cx ? 1.0f : -1.0f;
        int32_t xx;
        for (xx = (int32_t)(cx - rx); xx <= (int32_t)(cx + rx); xx++) {
            float ex = ((float)xx - cx) / rx, yy = by - ry * fm_sqrtf(fm_maxf(0.0f, 1.0f - ex * ex));
            if (xx < 0 || xx >= SN_W)
                continue;
            if (ex * ls < 0.2f)                       /* (its shaded side: a line and a wash under it) */
                sc_stroke(&r8_bg, (float)xx, yy, (float)xx, by, 0.5f, 0.5f, 0.07f * (0.2f - ex * ls), 0.3f, SN_C_INK,
                          SN_NI, sn.seed);
            sc_ink(px + (int32_t)by * SN_W + xx, xx, (int32_t)by, 0.22f * (1.0f - ex * ex), SN_C_INK, SN_NI, sn.seed);
        }
    }
    for (i = 0; i < sn.ntree; i++) {                  /* the spruces' shadows: long, away from the sun, tiered */
        const sc_tree_t *t = &sn.tree[i];
        float dir = sn.sx >= t->x ? -1.0f : 1.0f, len = (float)t->h * 0.95f, thk = 1.0f + (float)t->h * 0.05f;
        int32_t n = (int32_t)len, s, nt = sc_tiers(t);
        for (s = 0; s <= n; s++) {
            float u = (float)s / len, ht = thk * (u < 0.12f ? 0.4f + 5.0f * u : (1.0f - u) * 1.15f) *
                                           (0.7f + 0.3f * fm_fabsf(fm_sin_turns(u * (float)nt * 0.5f)));
            int32_t xx = t->x + (int32_t)(dir * (float)s), yy;
            if (xx < 0 || xx >= SN_W)
                continue;
            for (yy = t->yb - (int32_t)(ht * 0.5f); yy <= t->yb + (int32_t)ht; yy++)
                if (yy >= hy && yy < SN_H)
                    sc_ink(px + yy * SN_W + xx, xx, yy, 0.09f * (1.0f - 0.6f * u), SN_C_INK, SN_NI, sn.seed);
        }
    }
    {                                                 /* a fox's prints, wandering in from the near snow */
        float x0 = 50.0f + 140.0f * sc_frand(), x1 = 30.0f + 180.0f * sc_frand(), ph = sc_frand(), yf = 137.0f;
        int32_t n;
        for (n = 0; n < 90 && yf > (float)(hy + 6); n++) {
            float d = (yf - (float)hy) / (float)(SN_H - hy), u = (137.0f - yf) / (float)(137 - hy - 6),
                  xf = x0 + (x1 - x0) * u + 14.0f * d * fm_sin_turns(u * 1.3f + ph) + ((n & 1) ? 1.0f : -1.0f) * (0.6f + 2.2f * d);
            sc_stroke(&r8_bg, xf - 0.4f * d, yf, xf + 0.4f * d, yf + 0.3f * d, 0.4f + 0.7f * d, 0.4f + 0.6f * d, 0.3f, 0.0f,
                      SN_C_INK, SN_NI, sn.seed);
            yf -= 0.82f + 3.8f * d;
        }
    }
}

/* dry stalks through the near snow, fanned and bent by the wind, a seed head on some: a dry brush */
SC_SMALL static void sn_grass(void)
{
    int32_t i, j, k;
    for (i = 0; i < 6; i++) {                         /* (as far apart as at 240: 11 on its 32 rows) */
        float bx = 6.0f + 228.0f * sc_frand(), by = 120.0f + 18.6f * sc_frand(), d = (by - (float)sn.hy) / (float)(SN_H - sn.hy);
        int n = 4 + (int)(sc_rnd() % 6u), hide = 0;
        for (k = 0; k < sn.ntree; k++)                /* (not behind a spruce's foot) */
            hide |= fm_fabsf(bx - (float)sn.tree[k].x) < (float)sn.tree[k].h * 0.28f && by < (float)sn.tree[k].yb + 4.0f;
        if (hide)
            continue;
        for (j = 0; j < n; j++) {
            float fan = ((float)j - (float)(n - 1) * 0.5f) * 0.22f, hg = (6.0f + 13.0f * sc_frand()) * d,
                  lean = fan + (sc_frand() - 0.5f) * 0.2f + 0.25f * (float)sn.wdir, x0 = bx + fan * 3.0f,
                  xm = x0 + lean * hg * 0.35f, xt = x0 + lean * hg;
            sc_stroke(&r8_bg, x0, by, xm, by - hg * 0.55f, 0.6f, 0.45f, 0.75f, 0.2f, SN_C_INK, SN_NI, sn.seed);
            sc_stroke(&r8_bg, xm, by - hg * 0.55f, xt, by - hg, 0.45f, 0.25f, 0.6f, 0.3f, SN_C_INK, SN_NI, sn.seed);
            if (sc_frand() < 0.4f)                    /* a seed head */
                sc_stroke(&r8_bg, xt, by - hg - 0.5f, xt + (lean > 0.0f ? 1.0f : -1.0f), by - hg - 1.5f, 0.6f, 0.4f, 0.8f,
                          0.0f, SN_C_INK, SN_NI, sn.seed);
        }
        for (j = -3; j <= 3; j++)                     /* (snow heaped at its foot: the paper) */
            r8_pset(&r8_bg, (int32_t)bx + j, (int32_t)by + 1 - (j * j < 3), SN_C_INK);
    }
}

SC_SMALL static void sn_background(void)
{
    uint32_t keep = sc_rnd_state;
    int i;
    sc_seed(sn.seed * 2246822519u + 5u);
    sn_sky();
    sn_mountains();
    sn_field();
    for (i = 0; i < sn.ntree; i++)
        sc_spruce(&sn.tree[i], i, sn.sx >= sn.tree[i].x ? 1.0f : -1.0f, sn.hy, SN_C_INK, SN_NI, sn.seed);
    sn_grass();
    sc_rnd_state = keep;
}

static float sn_land_y(float z) { return (float)sn.hy + 2.0f + (float)(SN_H - 3 - sn.hy) * z; }   /* where a flake
                                                       * of depth z settles */

/* ink over what is on the frame (sc_blot): the snow's own, the far range's; on a flake, the snow under it */
static uint8_t sn_inked(uint8_t c, float d, int32_t x, int32_t y)
{
    uint8_t p = c;
    if (c >= SN_C_INK && c < SN_C_INK + SN_NI) {
        sc_ink(&p, x, y, d, SN_C_INK, SN_NI, sn.seed);
    } else if (c >= SN_C_FAR && c < SN_C_FAR + SN_NFAR) {
        sc_ink(&p, x, y, d, SN_C_FAR, SN_NFAR, sn.seed);
    } else if (c >= SN_C_FLAKE) {
        p = SN_C_INK;
        sc_ink(&p, x, y, d, SN_C_INK, SN_NI, sn.seed);
        if (p < SN_C_INK + 3)
            p = c;
    }
    return p;
}
/* a flake's color over what is behind it: white over the dark (the sky, the needles, the far range), a dot of light
 * ink over the snow; near .. far (k 0..3) */
static uint8_t sn_flake_c(int32_t x, int32_t y, int k)
{
    uint8_t c = r8_bg.px[y * SN_W + x];
    return (uint8_t)((c >= SN_C_INK && c < SN_C_INK + 12 ? SN_C_FLINK : SN_C_FLAKE) + k);
}

static void sn_draw(void)
{
    int32_t x, y, i, hy = sn.hy, tick = (int32_t)(sn.t * 2.5f);
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px;
    r8_copy(&r8_fb, &r8_bg);
    if (sn.sun_e > -0.12f)                            /* the sun, low, flattened a little near the hills */
        sc_ink_sun((float)sn.sx, (float)hy - sn.sun_e * SN_SUN_A, 10.0f, 0.84f + 0.16f * sc_smooth(sn.sun_e * 6.0f), SN_C_SUN,
                   6, SN_C_CLOUD, hy, sn.seed);
    if (sn.moon_up > 0.0f)
        sn.moon_seen = sc_ink_moon(&sn.mn, sn.moon_x, sn.moon_y, SN_C_CLOUD, SN_C_MOON, SN_C_HALO, 4, sn.seed);
    for (i = 0; i < (int32_t)(sn.spark * 30.0f); i++) {   /* the snow glittering in the sun or the moon */
        uint32_t h = sc_hash(i, (int32_t)(sn.t * 2.5f + (float)i * 0.37f), 7, sn.seed);   /* (each at its own moment) */
        x = (int32_t)(h % SN_W);
        y = hy + 2 + (int32_t)((h >> 9) % (uint32_t)(SN_H - hy - 2));
        if (bg[y * SN_W + x] < SN_C_INK + 2 && bg[y * SN_W + x] >= SN_C_INK)
            fb[y * SN_W + x] = (uint8_t)(SN_C_SPARK + (h >> 31));
    }
    if (sn.gust > 0.35f) {                            /* a strong gust: snow blown low over the field */
        int32_t n = (int32_t)((sn.gust - 0.35f) * 90.0f * sn.gk), s;
        for (i = 0; i < n && i < 40; i++) {
            uint32_t h = sc_hash(i, 3, 11, sn.seed);
            int32_t y0 = hy + 12 + (int32_t)(h % (uint32_t)(SN_H - hy - 12)), len = 10 + (int32_t)(h >> 8 & 31u);
            float u = ((float)(h >> 20 & 255u) + sn.drift * (70.0f + (float)(h >> 16 & 63u)) * (float)sn.wdir) * (1.0f / 300.0f);
            int32_t x0 = (int32_t)((u - fm_floorf(u)) * 300.0f) - 30;
            for (s = 0; s < len; s++) {
                x = x0 - (int32_t)sn.wdir * s;
                y = y0 + (int32_t)(1.5f * fm_sin_turns((float)(x + i * 37) * 0.02f));
                if (x >= 0 && x < SN_W && y < SN_H && sc_mott(x, y, 16 - s * 16 / len, sn.seed + 2u))
                    fb[y * SN_W + x] = sn_flake_c(x, y, 2 + (s > len / 2));
            }
        }
    }
    if (sn.gust > 0.25f)                              /* a gust seen: powder blown off the spruces' tops, thinning
                                                       * down the wind (sn.drift x a whole number: folds unbroken) */
        for (i = 0; i < sn.ntree; i++) {
            const sc_tree_t *t = &sn.tree[i];
            int32_t n = (int32_t)((sn.gust - 0.25f) * 40.0f * (0.3f + sn.gk)), k;
            float len = 4.0f + (float)t->h * 0.3f;
            for (k = 0; k < n && k < 6 + t->h / 5; k++) {
                uint32_t h = sc_hash(k, i, 13, sn.seed);
                float u = (float)(h & 255u) * (1.0f / 256.0f) + sn.drift * (float)(1u + (h >> 8 & 1u));
                u -= fm_floorf(u);
                if ((float)(h >> 16 & 15u) < u * 13.0f)
                    continue;
                x = t->x + (int32_t)sn.wdir * (int32_t)(u * len);
                y = t->yb - t->h + (int32_t)(h >> 12 & 3u) + (int32_t)(u * u * len * 0.3f + fm_sin_turns(u * 2.0f + (float)k * 0.3f));
                if (x >= 0 && x < SN_W && y >= 0 && y < SN_H)
                    fb[y * SN_W + x] = sn_flake_c(x, y, (u > 0.3f) + (u > 0.6f));
            }
        }
    for (i = 0; i < SN_NCLUMP; i++) {                 /* clumps falling, the dust where they came off and landed */
        const sn_clump_t *c = &sn.cl[i];
        int32_t cx, cy, r, k;
        if (!c->on)
            continue;
        if (c->rt < 0.9f) {                           /* (its dust off the bough, drifting down and thinning) */
            float rr = 1.5f + 6.0f * c->rt, dens = (1.0f - c->rt / 0.9f) * 12.0f;
            for (y = (int32_t)(c->ry - rr * 0.5f); y <= (int32_t)(c->ry + rr * 1.2f); y++)
                for (x = (int32_t)(c->rx - rr); x <= (int32_t)(c->rx + rr); x++)
                    if (x >= 0 && x < SN_W && y >= 0 && y < SN_H && (int32_t)(sc_hash(x, y, tick + i, sn.seed) >> 28) < (int32_t)dens)
                        fb[y * SN_W + x] = sn_flake_c(x, y, 1 + (int32_t)(sc_hash(y, x, 5, sn.seed) >> 31));
        }
        cx = (int32_t)c->x;
        cy = (int32_t)c->y;
        if (c->t < 0.0f) {                            /* falling: a ball of snow, a thin wake of dust */
            r = 1 + (int32_t)(c->st * 1.6f);
            for (y = -r; y <= r; y++)
                for (x = -r; x <= r; x++)
                    if (x * x + y * y <= r * r + 1 && cx + x >= 0 && cx + x < SN_W && cy + y >= 0 && cy + y < SN_H)
                        fb[(cy + y) * SN_W + cx + x] = x * x + y * y > r * r - 1 ? sn_flake_c(cx + x, cy + y, 0) : SN_C_FLAKE;
            for (k = 1; k < 9; k++)
                if ((int32_t)(sc_hash(k, cy, i, sn.seed) >> 29) < 8 - k) {
                    x = cx + (int32_t)(sc_hash(cy, k, i, sn.seed) >> 30) - 1;
                    y = cy - r - k;
                    if (x >= 0 && x < SN_W && y >= 0 && y < SN_H)
                        fb[y * SN_W + x] = sn_flake_c(x, y, 1 + (k > 4));
                }
        } else {                                      /* landed: its dust spreading, settling */
            float u = c->t / 1.6f, rr = (3.0f + 12.0f * u) * (0.5f + c->st), dens = (1.0f - u) * 15.0f;
            for (y = cy - (int32_t)(rr * 0.6f); y <= cy + 2; y++)
                for (x = cx - (int32_t)rr; x <= cx + (int32_t)rr; x++) {
                    float ex = (float)(x - cx) / rr, ey = (float)(y - cy) / (rr * 0.45f), e = ex * ex + ey * ey;
                    if (e < 1.0f && x >= 0 && x < SN_W && y >= 0 && y < SN_H &&
                        (float)(sc_hash(x, y, tick, sn.seed) >> 28) < dens * (1.0f - e))
                        fb[y * SN_W + x] = sn_flake_c(x, y, 1 + (e > 0.4f) + (e > 0.75f));
                }
        }
    }
    for (i = 0; i < SN_NBL; i++) {                    /* blots of ink: spreading, drying */
        const sn_blot_t *b = &sn.bl[i];
        float k;
        if (b->t < 0.0f)
            continue;
        k = b->t / b->life;
        sc_blot(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.4f, b->amt * (1.0f - k) * (1.0f - k) * sc_smooth(b->t * 4.0f),
                b->salt, sn_inked);                   /* (soaking in over a quarter second, not there at once) */
    }
    for (i = 0; i < SN_NF; i++) {                     /* the flakes: far ones a faint point, near ones a soft dab */
        const sn_flake_t *f = &sn_f[i];
        if (!f->on)
            continue;
        x = (int32_t)f->x;
        y = (int32_t)f->y;
        if (x < 0 || x >= SN_W - 1 || y < 0 || y >= SN_H - 1)
            continue;
        if (f->land >= 0.0f) {                        /* settled: a moment's dot of it on the snow */
            if (f->z > 0.3f && f->land < 0.5f)
                fb[y * SN_W + x] = sn_flake_c(x, y, 1 + (f->land > 0.25f));
            continue;
        }
        if (f->z > 0.78f) {
            fb[y * SN_W + x] = sn_flake_c(x, y, 0);
            fb[y * SN_W + x + 1] = sn_flake_c(x + 1, y, 0);
            fb[(y + 1) * SN_W + x] = sn_flake_c(x, y + 1, 1);
            fb[(y + 1) * SN_W + x + 1] = sn_flake_c(x + 1, y + 1, 1);
        } else {
            fb[y * SN_W + x] = sn_flake_c(x, y, f->z > 0.45f ? 1 : f->z > 0.2f ? 2 : 3);
        }
        if (sn.wind > 14.0f && f->z > 0.3f) {         /* (blown: a streak behind it, longer in the storm) */
            int32_t k, n = 1 + (int32_t)(sn.wind * f->z * (1.0f / 16.0f));
            for (k = 1; k <= n && k < 5; k++) {
                int32_t xx = x - sn.wdir * k, yy = y - (k >> 2);
                if (xx >= 0 && xx < SN_W && yy >= 0)
                    fb[yy * SN_W + xx] = sn_flake_c(xx, yy, 1 + (k > 1) + (k > 2));
            }
        }
    }
}

/* ------------------------------------------------------------------ world --- */
/* the light now: the sun's height, the moon's place, the glitter on the snow */
static void sn_light(void)
{
    float n = (sn.day - 0.53f) * (1.0f / 0.44f), direct;
    sn.sun_e = fm_sin_turns(sn.day);
    sn.moon_up = n > 0.0f && n < 1.0f ? sc_smooth(n * 8.0f) * sc_smooth((1.0f - n) * 8.0f) : 0.0f;
    sn.moon_x = 40.0f + 160.0f * n;
    sn.moon_y = (float)sn.hy + 24.0f - fm_sin_turns(n * 0.5f) * SN_MOON_A;   /* (from behind the mountains and back) */
    direct = sn.sun_e > -0.05f ? sc_smooth((sn.sun_e + 0.05f) * 6.0f) : 0.8f * sn.moon_up;
    sn.spark = direct * (1.0f - sn.veil);
}

/* the weather: the snow falling (Snow; in Natural it eases off and comes again over some minutes), the sky greying
 * with it; the gusts (Gusts: how strong, how often) */
static void sn_weather(float dt)
{
    float g = (float)sn.kv[SN_K_GUSTS] * 0.01f, wx = 1.0f, v;
    if (sn.hold < 0.0f)
        wx = 0.25f + 0.75f * (0.5f + 0.5f * fm_sin_turns(sn.t * (1.0f / 480.0f) + sn.wph));
    sn.snow = (float)sn.kv[SN_K_SNOW] * 0.01f * wx;
    v = fm_minf(1.0f, sn.snow * 1.15f);
    sn.veil = sn.veil < 0.0f ? v : sn.veil + fm_clampf(v - sn.veil, -dt * 0.04f, dt * 0.04f);
    if ((sn.gust_next -= dt) <= 0.0f) {
        sn.gust_to = sc_frand() < 0.25f ? 0.05f : (0.25f + 0.75f * sc_frand()) * (0.2f + 0.8f * g);
        sn.gust_next = 4.0f + 12.0f * sc_frand();
    }
    sn.gust += fm_clampf(sn.gust_to - sn.gust, -dt * 0.2f, dt * 0.3f);
    if (sn.gust > 0.5f && !sn.chimed) {               /* a gust rising: the wind chime, once a gust */
        sn.chimed = 1;
        if (!cd_quiet())
            cd_chime(0.3f + 0.4f * sc_frand(), 1 + (int)(sc_rnd() % 2u), sn.gust);
    } else if (sn.gust < 0.3f)
        sn.chimed = 0;
    if ((sn.drift += sn.gust * dt) >= 300.0f)         /* (each wisp's speed a whole number of px: folds unbroken) */
        sn.drift -= 300.0f;
    sn.gk = fm_fabsf(g - sn.gk) <= dt * 0.15f ? g : sn.gk + (g > sn.gk ? dt : -dt) * 0.15f;   /* (a mood's wind rises
                                                       * over some seconds, not in a frame) */
    sn.wind = (0.35f * sn.gk + sn.gust) * (6.0f + 64.0f * sn.gk);   /* (a steady wind under the gusts: a storm's) */
}

/* a blot of ink (a sound) at (x, y): spreading to r, amt its ink, drying over life s; the oldest gives way. Its
 * outline from what has sounded so far (the world's own randomness left alone) */
static void sn_blot(float x, float y, float r, float amt, float life)
{
    int i, k = 0;
    sn_blot_t *b;
    for (i = 0; i < SN_NBL; i++) {
        if (sn.bl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (sn.bl[i].t > sn.bl[k].t)
            k = i;
    }
    b = &sn.bl[k];
    b->x = x;
    b->y = y;
    b->r = r;
    b->amt = amt;
    b->t = 0.0f;
    b->life = life;
    b->salt = sc_hash((int32_t)sn.flakes, (int32_t)sn.clumps, (int32_t)sn.keys, sn.seed);
}

static void sn_flake_new(sn_flake_t *f, int fresh)    /* fresh: anywhere in its fall (the scene starting) */
{
    float r = 1.0f - sc_frand();
    f->z = 1.0f - fm_powf(r, 1.0f + sn.snow);         /* (the heavier the snow, the more of it close by) */
    f->x = -30.0f + 300.0f * sc_frand();
    f->y = fresh ? sn_land_y(f->z) * sc_frand() : -1.2f - 7.0f * sc_frand();
    f->ph = sc_frand();
    f->land = -1.0f;
    f->on = 1;
}

/* the flakes: as many as the snow, each falling at its depth (the near ones faster), swaying, blown across; one
 * settling may be heard, where it settled */
static void sn_flakes(float dt)
{
    int i, n = 4 + (int)(sn.snow * (float)(SN_NF - 4));
    for (i = 0; i < SN_NF; i++) {
        sn_flake_t *f = &sn_f[i];
        if (!f->on) {
            if (i < n && sc_frand() < dt * 0.5f)      /* (each its own moment to begin) */
                sn_flake_new(f, 0);
            continue;
        }
        if (f->land >= 0.0f) {                        /* settled: a glint, then another from the sky (or none) */
            if ((f->land += dt) > 0.6f) {
                if (i < n)
                    sn_flake_new(f, 0);
                else
                    f->on = 0;
            }
            continue;
        }
        f->y += dt * (7.0f + 23.0f * f->z) * SN_K * (1.0f + 0.3f * sn.gust);   /* (as long a fall as at 240: as
                                                       * many settling) */
        f->x += dt * ((float)sn.wdir * sn.wind * (0.3f + 0.7f * f->z) + 5.0f * f->z * fm_sin_turns(sn.t * 0.23f + f->ph));
        if (f->x > 270.0f)
            f->x -= 300.0f;
        else if (f->x < -30.0f)
            f->x += 300.0f;
        if (f->y >= sn_land_y(f->z)) {
            f->y = sn_land_y(f->z);
            f->land = 0.0f;
            sn.flakes++;
            if (f->z > 0.2f && f->x >= 0.0f && f->x < 240.0f && sc_frand() * (float)(n + 20) < 10.0f) {
                if (cd_pluck(f->x * (1.0f / 240.0f), 0.25f + 0.5f * f->z, 1600))   /* (fewer of each heard the more
                                                       * there are: a snowfall is no busier than a few flakes; a blot: a
                                                       * note taken) */
                    sn_blot(f->x, f->y, 2.5f + 6.0f * f->z, 0.3f, 2.5f);
            }
        }
    }
}

/* the clumps: now and then (the stronger the gusts, the oftener) snow slides off a near spruce's bough and falls;
 * where it lands, a low bell and its dust */
static void sn_clumps(float dt)
{
    float g = (float)sn.kv[SN_K_GUSTS] * 0.01f;
    int i, k, j;
    for (i = 0; i < SN_NCLUMP; i++) {
        sn_clump_t *c = &sn.cl[i];
        if (!c->on)
            continue;
        c->rt += dt;
        if (c->t < 0.0f) {
            c->vy += 150.0f * dt;
            c->y += c->vy * dt;
            c->x += (float)sn.wdir * sn.wind * 0.15f * dt;
            if (c->y >= c->yl) {
                c->y = c->yl;
                c->t = 0.0f;
                if (cd_heavy(c->x * (1.0f / 240.0f), c->st))
                    sn_blot(c->x, c->y, 20.0f * (0.5f + c->st), 0.4f + 0.3f * c->st, 4.5f);
                sn.clumps++;
            }
        } else if ((c->t += dt) > 1.6f) {
            c->on = 0;
        }
    }
    if ((sn.clump_next -= dt * (0.3f + 1.5f * sn.gust) * (0.5f + g)) > 0.0f)
        return;
    sn.clump_next = 8.0f + 16.0f * sc_frand();
    for (j = 0; j < 4; j++) {                         /* a near spruce (a few tries) */
        const sc_tree_t *t = &sn.tree[sc_rnd() % (uint32_t)(sn.ntree ? sn.ntree : 1)];
        int nt = sc_tiers(t);
        float yt, yb, w, side = sc_frand() < 0.5f ? -1.0f : 1.0f;
        if (t->yb < 107)
            continue;                                 /* (one out on the field: too far for its dust to show) */
        k = nt / 3 + (int)(sc_rnd() % (uint32_t)(nt - nt / 3));
        sc_tier(t, k, nt, &yt, &yb, &w);
        for (i = 0; i < SN_NCLUMP; i++)
            if (!sn.cl[i].on) {
                sn_clump_t *c = &sn.cl[i];
                c->on = 1;
                c->x = c->rx = (float)t->x + side * w * (0.5f + 0.35f * sc_frand());
                c->y = c->ry = yt + (yb - yt) * 0.3f;
                c->yl = fm_minf((float)t->yb + 1.0f + 5.0f * sc_frand(), 137.0f);
                c->vy = 8.0f;
                c->st = (0.35f + 0.65f * sc_frand()) * (0.6f + 0.4f * (float)k / (float)nt);
                c->t = -1.0f;
                c->rt = 0.0f;
                break;
            }
        return;
    }
}

/* the wind's own sound, rising and falling with the gusts (its kind: Wind is; its level: Wind) */
static void sn_bed(void)
{
    int lv = (int)((float)sn.kv[SN_K_WIND] * (0.45f + 0.55f * sn.gust));
    if (lv - sn.bed_sent > 1 || sn.bed_sent - lv > 1 || (lv == 0 && sn.bed_sent)) {
        fm_bed(FM_BED_WIND, lv);
        sn.bed_sent = (int16_t)lv;
    }
}

static void sn_mix(void)
{
    fm_part_level(1, sn.kv[SN_K_NOTES]);
    fm_part_level(3, sn.kv[SN_K_NOTES]);              /* (a clump's low bell) */
    fm_part_level(4, sc_bass_level(2, sn.kv[SN_K_NOTES]));            /* (a clump's swell and its bell: notes too) */
    fm_part_level(5, sn.kv[SN_K_NOTES]);
    cd_drone_level(sn.kv[SN_K_DRONE]);
    if (sn.kv[SN_K_WATERIS] > 0)
        fm_bed_style(FM_BED_STREAM, sn.kv[SN_K_WATERIS] - 1);
    fm_bed(FM_BED_STREAM, sn.kv[SN_K_WATERIS] > 0 ? sn.kv[SN_K_WATER] : 0);
    sn.bed_sent = -9;                                 /* (the wind sent again at the next step) */
}

static void sn_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    int i;
    sn.t = sc_clock(&sn.clk, dt);
    for (i = 0; i < SN_NBL; i++)                      /* (the blots drying) */
        if (sn.bl[i].t >= 0.0f && (sn.bl[i].t += dt) > sn.bl[i].life)
            sn.bl[i].t = -1.0f;
    if (sn.hold < 0.0f) {
        float was = sn.day;
        sn.day += dt * (1.0f / 1800.0f);              /* (a day in 30 minutes) */
        sn.day -= fm_floorf(sn.day);
        sc_glide_at(&sn.glide, sn.hold);              /* (a mood chosen next glides from here) */
        if (sn.day < was) {                           /* dawn: a new moon for the night to come; the key may move */
            sc_moon_repick(&sn.mn, 1.0f, sn.seed * 2654435761u + (uint32_t)(sn.t * 10.0f));
            cd_dawn();
        }
    } else {
        sn.day = sc_glide(&sn.glide, sn.day, sn.hold, dt);
    }
    sn_weather(dt);
    sn_light();
    cd_step(dt_ms);
    cd_light(sn.day > 0.42f && sn.day < 0.60f ? SC_YO : sn.day >= 0.60f && sn.day < 0.92f ? SC_MINYO : SC_BRIGHT);
    sn_flakes(dt);                                    /* (Natural: the scale the light's; a mood holds its own) */
    sn_clumps(dt);
    sn_bed();
    sc_tone(2, -0.3f + 1.2f * sn.gust);             /* (a gust: the wind's drone rises; the grey: the bass darker) */
    sc_tone(4, 0.2f - 0.6f * sn.veil);
    sn_palette();
}

/* the keys: a white one settles a flake on the snow at its place, a blot of ink round it, and plays its note; a
 * black one, a note of its own (the next draft gives them more) */
SC_SMALL static void sn_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};   /* (over the white keys' notes) */
    int b;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            cd_note_key(SN_KLO + BK_W[b], pos, 0.45f, 1600, 1, 0u);
            if (!proj.kbd[0])
                cd_chime(pos, 2, 0.6f);               /* (the wind chime; on the Piano they are its notes) */
            if (sc_key_pic)                           /* (seen too: a small blot far out on the snow) */
                sn_blot(12.0f + 216.0f * pos, sn_land_y(0.3f), 5.0f, 0.3f, 2.0f);
            sn.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            sn_flake_t *f = &sn_f[(sn.keys * 37u + (uint32_t)b) % SN_NF];
            float x = 12.0f + 216.0f * (float)b / (float)(FM_NWHITE - 1);
            if (sc_key_pic) {
                f->on = 1;
                f->z = 0.6f;
                f->x = x;
                f->y = sn_land_y(f->z);
                f->land = 0.0f;
                sn_blot(x, f->y, 8.0f, 0.4f, 3.0f);
            }
            cd_note_key(SN_KLO + b, x * (1.0f / 240.0f), 0.6f, 1600, 1, 0u);
            sn.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void sn_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = SN_KNOB[i][3];
}

SC_SMALL static void sn_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&sn, 0, sizeof sn);
    sn.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)                    /* (an older or damaged save: that knob as made) */
        if (SN_KNOB[i][1] > SN_KNOB[i][0] && (kv[i] < SN_KNOB[i][0] || kv[i] > SN_KNOB[i][1]))
            kv[i] = SN_KNOB[i][3];
    sn.seed = seed | 1u;
    sn_place();
    sc_moon_repick(&sn.mn, 1.0f, sn.seed * 2654435761u + 11u);
    for (i = 0; i < SN_NBL; i++)
        sn.bl[i].t = -1.0f;
    m = sc_mood_base(kv[SN_K_MOOD], SN_NMOOD);
    sn.hold = SN_MOOD_DAY[m];
    sn.day = sn.hold >= 0.0f ? sn.hold : 0.30f + 0.06f * (float)(seed % 100u) * 0.01f;   /* (Natural: an afternoon
                                                       * of snow) */
    sc_glide_at(&sn.glide, sn.hold);
    sc_seed(sn.seed * 2654435761u + 7u);
    r8_dark(SN_DARK);
    sn.veil = -1.0f;                                  /* (the sky as the snow has it, at once) */
    sn.gust = sn.gust_to = 0.2f * (float)kv[SN_K_GUSTS] * 0.01f;
    sn.gk = (float)kv[SN_K_GUSTS] * 0.01f;            /* (there already) */
    sn.gust_next = 3.0f;
    sn_weather(0.0f);
    sn_light();
    sn_palette();
    for (i = 0; i < SN_NF; i++) {                     /* (snow already falling) */
        sn_flake_new(&sn_f[i], 1);
        sn_f[i].on = (uint8_t)(i < 4 + (int)(sn.snow * (float)(SN_NF - 4)));
    }
    sn.clump_next = 3.0f + 5.0f * sc_frand();         /* (a clump soon) */
    cd_init(seed);
    cd_activity((float)kv[SN_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[SN_K_ECHO] * 0.01f);
    cd_change_mode(1);                                /* (the key's drift: always slow) */
    if (m > 0)
        cd_tune(SN_MOOD_SCALE[m], 0.0f);
    cd_range(SN_KLO, SN_KN);
    fm_part_patch(1, SN_TONE_SLOT[kv[SN_K_TONE] % SN_NTONE]);   /* the flakes */
    fm_part_patch(2, FM_ENG_SLOT + FM_ES_WIND);       /* the drone: the wind's own note */
    fm_part_patch(3, FM_ENG_SLOT + FM_ES_GLASS);                        /* a clump's bell an octave up: a low bell (the accent track; the
                                                       * gusts' chime would share it, the next draft) */
    fm_part_patch(4, ZN_DEEP_PAD);                    /* the bass */
    fm_part_patch(5, ZN_DEEP_PAD);                    /* (MIDI in's alone: the scene plays four) */
    fm_part_release(1, 3000);
    fm_part_release(2, 4000);
    fm_part_release(3, 4000);                         /* (the glass rings on by itself) */
    fm_part_release(4, 5000);
    fm_part_release(5, 4000);
    sn_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 10 + kv[SN_K_GUSTS] * 2 / 5);
    fm_bed_style(FM_BED_WIND, kv[SN_K_WINDIS]);
    fm_bed(FM_BED_RAIN, 0);
    cd_melody(kv[SN_K_PHRASE] == 1);
    cd_arc_amount((float)kv[SN_K_TIDE] * 0.01f);
    cd_depth_send(kv[SN_K_WARMTH]);
}

SC_SMALL static void sn_leave(void)
{
    cd_stop();
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void sn_knob(int i, int32_t e)
{
    if (i == SN_K_MOOD) {                             /* a mood: every knob to the sound, its time and scale */
        int m = sc_mood_base(sn.kv[SN_K_MOOD], SN_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != SN_K_SPACE)
                sn_knob(j, 0);
        cd_tune(SN_MOOD_SCALE[m], 0.0f);
        sn.hold = SN_MOOD_DAY[m];
        return;
    }
    if (i == SN_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || SN_KNOB[i][1] <= SN_KNOB[i][0])
        return;
    if (i == SN_K_WINDIS)
        sc_air_wrap(&sn.kv[i], e);
    else if (i == SN_K_TONE || i == SN_K_WATERIS || i == SN_K_PHRASE)
        sc_knob_wrap(&sn.kv[i], e, SN_KNOB[i][0], SN_KNOB[i][1]);
    else
        sc_knob_turn(&sn.kv[i], e, SN_KNOB[i][0], SN_KNOB[i][1], SN_KNOB[i][2]);
    switch (i) {
    case SN_K_ACT: cd_activity((float)sn.kv[SN_K_ACT] * 0.01f); break;
    case SN_K_TONE: fm_part_patch(1, SN_TONE_SLOT[sn.kv[SN_K_TONE] % SN_NTONE]); break;
    case SN_K_NOTES: case SN_K_DRONE: case SN_K_WIND: case SN_K_WATER: case SN_K_WATERIS: sn_mix(); break;
    case SN_K_WINDIS: fm_bed_style(FM_BED_WIND, sn.kv[SN_K_WINDIS]); break;
    case SN_K_ECHO: cd_echo_amount((float)sn.kv[SN_K_ECHO] * 0.01f); break;
    case SN_K_WARMTH: cd_depth_send(sn.kv[SN_K_WARMTH]); break;
    case SN_K_GUSTS: fm_bed_mod(FM_BED_WIND, 10 + sn.kv[SN_K_GUSTS] * 2 / 5); break;
    case SN_K_PHRASE: cd_melody(sn.kv[SN_K_PHRASE] == 1); break;
    case SN_K_TIDE: cd_arc_amount((float)sn.kv[SN_K_TIDE] * 0.01f); break;
    default: break;                                   /* (Snow: the weather reads it as it goes) */
    }
}

SC_SMALL static void sn_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Snow", "Gusts", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != SN_K_SPACE && SN_KNOB[i][1] <= SN_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case SN_K_MOOD: copy_str(val, SN_MOOD_NAME[sc_mood_base(sn.kv[SN_K_MOOD], SN_NMOOD)], 11); break;
    case SN_K_TONE: copy_str(val, SN_TONE_NAME[sn.kv[SN_K_TONE] % SN_NTONE], 11); break;
    case SN_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case SN_K_WATERIS: copy_str(val, sn.kv[SN_K_WATERIS] ? SC_WATER_NAME[(sn.kv[SN_K_WATERIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case SN_K_WINDIS: copy_str(val, AIR[sn.kv[SN_K_WINDIS] & 3], 11); break;
    case SN_K_PHRASE: copy_str(val, PHRASE[sn.kv[SN_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)sn.kv[i], val); break;
    }
}

/* a new picture (PLAY; the glue fades through dark): the snow goes on */
SC_SMALL static void sn_regrow(uint32_t seed)
{
    int i;
    sn.seed = seed | 1u;
    sn_place();
    sc_moon_repick(&sn.mn, 1.0f, sn.seed * 2654435761u + 11u);
    for (i = 0; i < SN_NCLUMP; i++)                   /* (a clump in the air belonged to a spruce now gone) */
        sn.cl[i].on = 0;
    for (i = 0; i < SN_NBL; i++)                      /* (a blot on the picture before) */
        sn.bl[i].t = -1.0f;
    sn_background();
}

/* a mood as it was made (the glue keeps the player's tweaks): the defaults, then the mood's own */
SC_SMALL static void sn_mood_kv(int m, int16_t *kv)
{
    sn_defaults(kv);
    m = sc_mood_base(m, SN_NMOOD);
    kv[SN_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, SN_MOODS[m], 6);
}
static const char *sn_mood_name(int m) { return SN_MOOD_NAME[sc_mood_base(m, SN_NMOOD)]; }

static const scene_t SCENE_SNOW = {"Snow", 2, sn_defaults, sn_enter, sn_leave, sn_background, sn_step, sn_draw,
                                   sn_key, sn_knob, sn_knob_text, sn_regrow, 1, 0, SN_NMOOD, sn_mood_kv,
                                   sn_mood_name};
