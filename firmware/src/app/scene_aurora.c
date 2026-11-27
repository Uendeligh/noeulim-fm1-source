/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Aurora: a northern lake in the polar night, mountains across it, spruces on the near
 * shore, the aurora's curtains over the ranges, painted in ink with one color, jade. A curtain
 * swelling becomes a long note, a star flaring a high one, a shooting star a phrase falling. Its frame follows the
 * Sunset Sea's and the Snowfield's (the knob and mood tables, enter and leave, the day and its colors); its picture
 * and its world are its own. Included by ui.c.
 *
 *   the day      au.day: 0 dawn, 0.25 noon (a blue twilight: the sun stays down), 0.5 dusk, 0.75 midnight (the
 *                host's dayat: the same); Natural goes round in 30 minutes, a mood holds its own time (sc_glide)
 *   the aurora   au.aur 0..1: Aurora x the night x a storm that rises and dies down over minutes
 *   the knobs    Scene: Mood, Activity, Tone, Space / Volume: Notes, Drone, Wind, Water / Nature: Aurora, Meteors,
 *                the wind's kind, the water's / Music: Echo, Warmth, Phrase, Tide (ui.c AMB_AT puts them on the pages) */

enum { AU_K_MOOD, AU_K_ACT, AU_K_TONE, AU_K_SPACE, AU_K_NOTES, AU_K_DRONE, AU_K_WIND, AU_K_WATER, AU_K_WINDIS,
       AU_K_WATERIS, AU_K_ECHO, AU_K_WARMTH, AU_K_AURORA, AU_K_METEORS, AU_K_PHRASE, AU_K_TIDE };
#define AU_NTONE 4
static const uint8_t AU_TONE_SLOT[AU_NTONE] = {ZN_BELL, FM_ENG_SLOT + FM_ES_SINE, ZN_DROP, FM_P_HARP};
static const char *const AU_TONE_NAME[AU_NTONE] = {"Bell", "Sine", "Drop", "Harp"};   /* (the default: Sine) */
static const int16_t AU_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, AU_NTONE - 1, 1, 1}, {0, 0, 0, 0},   /* Mood (Natural), Activity, Tone
                                                                            * (Drop: a star's drop of light), Space */
    {0, 100, 1, 55}, {0, 100, 1, 32}, {0, 100, 1, 25}, {0, 100, 1, 30},     /* Volume: set by ear */
    {0, 3, 1, FM_AIR_BREEZE_SYNTH}, {0, FM_WATER_RAIN + 1, 1, 0}, {0, 100, 1, 50}, {0, 100, 1, 20},
                                                                            /* the wind's kind, the water's (off:
                                                                             * the lake lapping if wanted), Echo,
                                                                             * Warmth */
    {0, 100, 1, 55}, {0, 100, 1, 30}, {0, 1, 1, 0}, {0, 100, 1, 50},        /* Aurora, Meteors, Phrase (Free,
                                                                            * Loops), Tide */
};
/* the moods: Natural (the day going round), then four that hold their time */
#define AU_NMOOD 5
static const char *const AU_MOOD_NAME[AU_NMOOD] = {"Natural", "Evening", "Dance", "Still", "Dawn"};
static const float AU_MOOD_DAY[AU_NMOOD] = {-1.0f, 0.56f, 0.75f, 0.84f, 0.97f};
static const int8_t AU_MOOD_SCALE[AU_NMOOD] = {-1, SC_MINYO, SC_YO, SC_MINYO, SC_BRIGHT};   /* (gyemyeon's steps
                                                       * as the night comes and in its stillness, pyeongjo's for the
                                                       * dance, the bright pentatonic toward dawn) */
static const sc_set_t AU_MOODS[AU_NMOOD][6] = {
    {{AU_K_ACT, 30}, {AU_K_DRONE, 32}, {AU_K_WIND, 25}, {AU_K_AURORA, 55}, {AU_K_METEORS, 30}, {AU_K_ECHO, 50}},
    {{AU_K_ACT, 26}, {AU_K_DRONE, 30}, {AU_K_WIND, 22}, {AU_K_AURORA, 40}, {AU_K_METEORS, 25}, {AU_K_ECHO, 45}},
    {{AU_K_ACT, 42}, {AU_K_DRONE, 26}, {AU_K_WIND, 30}, {AU_K_AURORA, 95}, {AU_K_METEORS, 45}, {AU_K_ECHO, 40}},
    {{AU_K_ACT, 18}, {AU_K_DRONE, 38}, {AU_K_WIND, 10}, {AU_K_AURORA, 28}, {AU_K_METEORS, 15}, {AU_K_ECHO, 60}},
    {{AU_K_ACT, 24}, {AU_K_DRONE, 34}, {AU_K_WIND, 20}, {AU_K_AURORA, 22}, {AU_K_METEORS, 10}, {AU_K_ECHO, 50}},
};

/* the palette's places (the open sky lowest: the aurora, the moon and the stars' light are drawn only over what is
 * below AU_C_AUR) */
enum {
    AU_C_SKY = 0,      /* AU_NB bands (overhead .. the horizon) x 2: the night's wash on the paper, a fibre (twice the
                        * other scenes' bands: the twilight's wash changes a lot down the sky) */
    AU_C_STAR = 64,    /* 16: a point left unpainted in the night's wash, by two bands */
    AU_C_AUR = 80,     /* AU_NAB bands x AU_NAL: the aurora's jade over the band, none .. its brightest */
    AU_C_MOON = 144,   /* 2: sc_ink_moon's lit, its night side (lit: a star flaring, a shooting star's head) */
    AU_C_HALO = 146,   /* 4: the moon's light round it (and a flare's arms, a shooting star's tail), brightest first */
    AU_C_INK = 150,    /* AU_NI: the snow on the shore (the paper, the night's wash on it) .. the darkest ink */
    AU_C_WATER = 214,  /* AU_NW: the lake's own wash .. its darkest (a mountain's reflection, a ripple) */
    AU_C_WAUR = 238,   /* 8: the aurora on the water, faint .. bright */
    AU_C_WLIT = 246,   /* 4: light on the water (the moon's, a star's), bright .. dim */
};
#define AU_NB 32
#define AU_NAB 8
#define AU_NAL 8
#define AU_NI 64
#define AU_NW 24
#define AU_W 240
#define AU_H R8_VIEW_H                                /* the picture's rows (all on the screen) */
#define AU_K ((float)AU_H / 240.0f)                   /* (those rows to the 240 it was first laid out on) */
#define AU_MOON_A 65.0f                               /* the moon's path: from 24 under the far shore to 41 over it (the
                                                       * largest, its light round it, inside the picture's top with
                                                       * the shore at 75, the highest) */
#define AU_DARK 80                                    /* the panel's dark curve (render8.c r8_dark), as every scene */
#define AU_NSTAR 24                                   /* the bright stars, the ones that flare */
#define AU_NSG 4                                      /* swells along the curtains at once */
#define AU_NFL 4                                      /* stars flaring at once */
#define AU_NTREE 4                                    /* spruces on the near shore */
#define AU_KLO 6                                      /* the notes: white keys 6..14 */
#define AU_KN 9
#define AU_SWELL_AT 1.2f                              /* a swell's brightest (and its note), s after it began */

/* the light through the day: keyframes, mixed (0 dawn, 0.25 noon, 0.5 dusk, 0.75 midnight). The polar night: the sun
 * never rises; at noon a blue twilight, a rose low in the south behind us, a few bright stars still out */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink, jade;              /* the paper; the wash overhead, its color at the horizon; the
                                                       * ink; the aurora's color */
    uint8_t top_amt, hor_amt, stars, aur, land;       /* how much wash overhead, at the horizon; the stars; how much
                                                       * of the aurora shows; the night's wash on the snow */
} au_key_t;
static const au_key_t AU_KEYS[] = {
    {0.00f, 0xDCDCE0u, 0x1A2448u, 0x8A7A98u, 0x0A0E1Cu, 0x7FD8B0u, 200, 140, 170, 140, 120},
    {0.12f, 0xE2E2E6u, 0x2E3E70u, 0xC89AA0u, 0x101628u, 0x88D8B8u, 160, 90, 60, 50, 80},
    {0.25f, 0xE6E6EAu, 0x3E5288u, 0xD8A8A8u, 0x141A2Cu, 0x90DCC0u, 170, 95, 30, 22, 70},
    {0.40f, 0xE2E2E6u, 0x2A3A6Cu, 0xB89098u, 0x101628u, 0x88D8B8u, 165, 95, 70, 60, 85},
    {0.50f, 0xDCDCE2u, 0x18224Au, 0x4A5480u, 0x0A0E1Cu, 0x7CD6AEu, 200, 150, 180, 170, 120},
    {0.62f, 0xD8DAE0u, 0x0E1636u, 0x24305Eu, 0x060A16u, 0x76D4A8u, 225, 185, 240, 230, 150},
    {0.75f, 0xD8DAE2u, 0x0A1230u, 0x1E2A58u, 0x060914u, 0x74D2A6u, 232, 195, 255, 255, 160},
    {0.90f, 0xDADAE0u, 0x10183Au, 0x3A3E68u, 0x080C1Au, 0x7AD6ACu, 220, 170, 230, 210, 145},
};
#define AU_NKEY ((int)(sizeof AU_KEYS / sizeof AU_KEYS[0]))

typedef struct {
    float x, t, st;                                   /* where along its curtain, s since it began (< 0: none), how
                                                       * strong */
    uint8_t c, sung;                                  /* which curtain; its note given */
} au_surge_t;
typedef struct {
    int16_t x, y;
    float t;                                          /* s since it flared (< 0: none) */
} au_flare_t;
typedef struct {
    float x, y, vx, vy, t, life;                      /* where it began, its way (px/s), s since (< 0: none) */
} au_meteor_t;
typedef struct {
    int16_t x, y;
} au_star_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t, tw;                           /* the time of day; a mood's (< 0: none, Natural); the
                                                       * scene's own clock, seconds (folded: clk); the curtains' own,
                                                       * faster with the Aurora knob (wclk) */
    sc_clock_t clk, wclk;
    sc_glide_t glide;
    sc_moon_t mn;
    int16_t hy;                                       /* the far shore's row: the lake's top */
    uint8_t sy[AU_W];                                 /* the near shore's top row, each column */
    uint8_t ntree;
    sc_tree_t tree[AU_NTREE];
    au_star_t star[AU_NSTAR];
    float cb[2], ca[2], ck[2], cw[2], cp[2], ch[2], cx0[2], cx1[2];   /* the curtains: their edge's row, its waves
                                                       * (height, length, speed, phase), their rays' height, where
                                                       * across they reach */
    float night, aurday, aur, sph, gust;              /* the night (0..1), how much aurora the hour allows, the
                                                       * aurora now, the storm's phase, the wind */
    float moon_x, moon_y, moon_up, moon_seen;
    float swell_next, flare_next, met_next;
    float aurd, rip, kr_t;                            /* the aurora drawn less the aurora now (a mood just chosen:
                                                       * gliding to 0); the lake's ripples' way (px, folded); s since
                                                       * a black key's ring (< 0: none) */
    int16_t kr_x, kr_y;
    uint8_t aurj;                                     /* a mood was chosen: the next weather glides */
    au_surge_t sg[AU_NSG];
    au_flare_t fl[AU_NFL];
    au_meteor_t met;
    int16_t bed_sent;                                 /* the wind's level last sent */
    uint32_t swells, flares, meteors, keys;           /* (counted, for the tests) */
} au;

/* each curtain this frame, by column: its edge's row (x 4), its light (0..255), its rays' height (px) */
static int16_t au_base[2][AU_W];
static uint8_t au_bri[2][AU_W], au_hgt[2][AU_W];
static uint8_t au_band[AU_H];                         /* the aurora's band (0..AU_NAB - 1) of each sky row */
static float au_ray[64];                              /* the rays' fine light, round (random, from the picture's seed) */
static uint8_t au_thr[32 * 32];                       /* the paper's own thresholds (as sc_mott), a tile: the aurora's
                                                       * many pixels a frame read them rather than hash them */

/* ---------------------------------------------------------------- picture --- */
static float au_noise2(float x, float y, uint32_t salt) { return sc_noise2(x, y, salt, au.seed); }

/* the colors now: the keyframes either side of the day, mixed; the aurora's strength over them */
static void au_palette(void)
{
    const au_key_t *a = &AU_KEYS[AU_NKEY - 1], *b = &AU_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, st, la;
    uint32_t paper, top, hor, ink, jade, lit, land, base, band[AU_NB], c;
    int i, j;
    for (i = 0; i + 1 < AU_NKEY; i++)
        if (au.day >= AU_KEYS[i].day && au.day < AU_KEYS[i + 1].day) {
            a = &AU_KEYS[i];
            b = &AU_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (au.day >= AU_KEYS[AU_NKEY - 1].day) {         /* (round past midnight to dawn) */
        a = &AU_KEYS[AU_NKEY - 1];
        b = &AU_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((au.day < da ? au.day + 1.0f : au.day) - da) / (db - da));
    paper = r8_mix(a->paper, b->paper, u);
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
    jade = r8_mix(a->jade, b->jade, u);
#define AU_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = AU_LERP(top_amt);
    ha = AU_LERP(hor_amt);
    st = AU_LERP(stars);
    au.aurday = AU_LERP(aur);
    la = AU_LERP(land);
#undef AU_LERP
    au.night = st;
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);
    for (i = 0; i < AU_NB; i++) {                     /* the sky's bands: the night's wash on the paper */
        float w = (float)i / (float)(AU_NB - 1), tw = 0.7f + 0.2f * fm_sin_turns(au.t * 0.19f + (float)i * 0.43f) +
                                                          0.1f * fm_sin_turns(au.t * 0.11f + (float)i * 0.29f);   /* (two
                                                       * periods: the bands never twinkle in step for long) */
        c = r8_mix(paper, r8_mix(top, hor, w), ta + (ha - ta) * w);
        band[i] = c;
        r8_pal_set(AU_C_SKY + i * 2, c);
        r8_pal_set(AU_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.05f));
        if (i & 1)
            r8_pal_set(AU_C_STAR + i / 2, r8_mix(c, lit, st * tw * (w < 0.85f ? 0.9f : 0.4f)));
    }
    for (i = 0; i < AU_NAB; i++) {                    /* the aurora: jade, a breath of violet high up, whitening
                                                       * at its brightest */
        float v = (float)i / (float)(AU_NAB - 1);
        uint32_t bc = band[i * 4 + 2], jc = r8_mix(jade, 0x9C88C8u, 0.55f * (1.0f - v) * (1.0f - v));
        for (j = 0; j < AU_NAL; j++) {
            float f = (float)j / (float)(AU_NAL - 1);
            r8_pal_set(AU_C_AUR + i * AU_NAL + j, r8_mix(bc, r8_mix(jc, 0xF2FFF6u, 0.3f * f * f), fm_powf(f, 0.8f)));
        }
    }
    r8_pal_set(AU_C_MOON, lit);
    i = (int)(au.moon_y * (float)(AU_NB - 1) / (float)au.hy);   /* its night side: the sky at its height */
    r8_pal_set(AU_C_MOON + 1, r8_mix(band[i < 0 ? 0 : i > AU_NB - 1 ? AU_NB - 1 : i], lit, 0.07f));
    for (j = 0; j < 4; j++)
        r8_pal_set(AU_C_HALO + j, r8_mix(band[14], paper, (0.34f - 0.08f * (float)j) * fm_maxf(st, 0.3f)));
    land = r8_mix(paper, r8_mix(top, hor, 0.6f), la * (1.0f - 0.4f * au.moon_up));   /* the snow: the moon lights it */
    r8_pal_ramp(AU_C_INK, AU_NI, land, ink);
    base = r8_mix(band[AU_NB - 1], ink, 0.12f);       /* the lake: the sky at the horizon, a little darker */
    r8_pal_ramp(AU_C_WATER, AU_NW, base, r8_mix(base, ink, 0.65f));
    for (j = 0; j < 8; j++)
        r8_pal_set(AU_C_WAUR + j, r8_mix(base, jade, (float)(j + 1) * (1.0f / 8.0f) * 0.42f));
    for (j = 0; j < 4; j++)
        r8_pal_set(AU_C_WLIT + j, r8_mix(base, lit, (0.7f - 0.15f * (float)j) * st));
    r8_pal_commit(0xFFFFFFu, 0, 0);
}

/* the picture's own places, from its seed: the far shore, the near shore's line, the spruces, the bright stars, the
 * curtains' shapes */
SC_SMALL static void au_place(void)
{
    uint32_t keep = sc_rnd_state, h;
    int i, side, c;
    int32_t x;
    sc_seed(au.seed * 2654435761u + 13u);
    h = sc_rnd();
    au.hy = (int16_t)(75 + (int)(h >> 8 & 15u) * 9 / 15);
    side = (int)(h >> 20 & 1u);                       /* the spruces' side (1: the right), the shore higher there */
    for (x = 0; x < AU_W; x++) {
        float u = side ? (float)x / 240.0f : 1.0f - (float)x / 240.0f;
        au.sy[x] = (uint8_t)(AU_K * (214.0f - 16.0f * sc_smooth(u * 1.6f - 0.4f) + 5.0f * au_noise2((float)x * 0.04f, 2.0f, 40) -
                                     2.0f * au_noise2((float)x * 0.2f, 3.0f, 41)));   /* (as at 240, x AU_K) */
    }
    au.ntree = (uint8_t)(2 + sc_rnd() % 3u);
    for (i = 0; i < au.ntree; i++) {                  /* (their heights 0.8 of what they had at 240: the tallest's top
                                                       * inside the picture, and the aurora over them) */
        sc_tree_t *t = &au.tree[i];
        t->x = (int16_t)((side ? 196.0f : 44.0f) + (sc_frand() - 0.5f) * 70.0f);
        t->x = (int16_t)(t->x < 4 ? 4 : t->x > 236 ? 236 : t->x);
        t->yb = (int16_t)(au.sy[t->x] + (int)(3.5f + 10.5f * sc_frand()));
        t->h = (int16_t)(0.8f * (70.0f + 50.0f * sc_frand()));
    }
    for (i = 1; i < au.ntree; i++) {                  /* far to near: drawn in that order */
        int j;
        for (j = i; j > 0 && au.tree[j].yb < au.tree[j - 1].yb; j--) {
            sc_tree_t s = au.tree[j];
            au.tree[j] = au.tree[j - 1];
            au.tree[j - 1] = s;
        }
    }
    for (i = 0; i < AU_NSTAR; i++) {
        float v = sc_frand();
        au.star[i].x = (int16_t)(8.0f + 224.0f * sc_frand());
        au.star[i].y = (int16_t)(4.0f + (float)(au.hy - 31) * v * v);   /* (4: room for a flare's arms) */
    }
    for (c = 0; c < 2; c++) {                         /* the main curtain low over the ranges, a fainter one higher
                                                       * (their rows, waves and rays as at 240, x AU_K) */
        au.cb[c] = c ? AU_K * (30.0f + 16.0f * sc_frand()) : (float)au.hy - AU_K * (52.0f + 14.0f * sc_frand());
        au.ca[c] = AU_K * (c ? 6.0f + 6.0f * sc_frand() : 11.0f + 9.0f * sc_frand());
        au.ck[c] = (0.8f + 0.9f * sc_frand()) * (1.0f / 240.0f);
        au.cw[c] = (0.006f + 0.008f * sc_frand()) * (sc_frand() < 0.5f ? -1.0f : 1.0f);
        au.cp[c] = sc_frand();
        au.ch[c] = AU_K * (c ? 30.0f + 20.0f * sc_frand() : 64.0f + 30.0f * sc_frand());
        au.cx0[c] = c ? 20.0f + 100.0f * sc_frand() : -40.0f;
        au.cx1[c] = c ? au.cx0[c] + 90.0f + 60.0f * sc_frand() : 280.0f;
    }
    au.sph = (float)(h >> 24) * (1.0f / 256.0f);
    for (i = 0; i < 64; i++)
        au_ray[i] = sc_frand();
    for (i = 0; i < 32 * 32; i++)
        au_thr[i] = (uint8_t)(sc_rnd() >> 28);
    sc_rnd_state = keep;
    for (x = 0; x < AU_H; x++)
        au_band[x] = (uint8_t)(x < au.hy ? x * AU_NAB / au.hy : AU_NAB - 1);
}

/* the sky: the night's wash in bands (their steps mixed by the paper's grain), the stars to be left unpainted, the
 * bright ones a little larger */
SC_SMALL static void au_sky(void)
{
    int32_t x, y, i, hy = au.hy;
    uint8_t *px = r8_bg.px;
    for (y = 0; y < hy; y++) {
        int32_t f = y * (AU_NB - 1) * 16 / hy;
        for (x = 0; x < AU_W; x++) {
            int32_t b = (f + ((int32_t)(sc_hash(x, y, 63, au.seed) >> 28) - 8) * 2) >> 4;   /* (the steps mixed
                                                       * widely) */
            b = b < 0 ? 0 : b;
            px[y * AU_W + x] = (uint8_t)(AU_C_SKY + (b > AU_NB - 1 ? AU_NB - 1 : b) * 2 + sc_fibre(x, y, au.seed));
        }
    }
    for (i = 0; i < 134; i++) {                       /* (as far apart as at 240: 230 on its rows) */
        float v = sc_frand();
        x = (int32_t)(sc_frand() * (float)AU_W);
        y = (int32_t)(((float)hy - 3.5f) * v * v);
        r8_pset(&r8_bg, x, y, (uint8_t)(AU_C_STAR + y * 15 / hy));
    }
    for (i = 0; i < AU_NSTAR; i++) {
        uint8_t c = (uint8_t)(AU_C_STAR + au.star[i].y * 15 / hy);
        x = au.star[i].x;
        y = au.star[i].y;
        r8_pset(&r8_bg, x, y, c);
        r8_pset(&r8_bg, x + 1, y, c);
        r8_pset(&r8_bg, x, y + 1, c);
    }
}

/* the ranges across the lake: a far one, a pale wash; a near one dark, its snow left in streaks down its faces, its
 * ridge a pressed line; their reflections in the lake, upside down, broken by the ripples */
static float au_far(int32_t x)
{
    float r = 1.0f - fm_fabsf(2.0f * au_noise2((float)x * (1.0f / 60.0f), 4.0f, 42) - 1.0f);
    return 14.0f + 26.0f * r * r + 3.0f * au_noise2((float)x * 0.2f, 5.0f, 43);
}
static float au_near(int32_t x)
{
    float r = 1.0f - fm_fabsf(2.0f * au_noise2((float)x * (1.0f / 44.0f), 6.0f, 44) - 1.0f);
    return 4.0f + 30.0f * r * r * r + 8.0f * (1.0f - fm_fabsf(2.0f * au_noise2((float)x * (1.0f / 13.0f), 7.0f, 45) - 1.0f)) * r +
           2.0f * au_noise2((float)x * 0.3f, 8.0f, 46);
}
SC_SMALL static void au_mountains(void)
{
    int32_t x, y, hy = au.hy;
    uint8_t *px = r8_bg.px;
    for (x = 0; x < AU_W; x++) {
        float hf = au_far(x) * AU_K, hn = au_near(x) * AU_K;   /* (their heights as at 240, x AU_K) */
        sc_wash(x, (float)hy - hf, hy, 0.32f, hf + 8.0f * AU_K, 0.35f, AU_C_INK, AU_NI, au.seed);
        for (y = hy - (int32_t)hn; y < hy; y++) {     /* the near range: dark, the snow left in streaks (down it as
                                                       * at 240: yk) */
            float dd = (float)y - ((float)hy - hn), yk = (float)y * (1.0f / AU_K),
                  snow = au_noise2((float)x * 0.3f + yk * 0.04f, yk * 0.06f, 47),
                  d = dd < 1.0f ? 0.9f : 0.72f + 0.12f * au_noise2((float)x * 0.1f, yk * 0.1f, 48);
            if (dd > 1.5f && snow > 0.6f - 0.25f * sc_smooth(1.0f - dd / (hn + 1.0f)))
                d = 0.18f + 0.2f * (1.0f - snow);
            px[y * AU_W + x] = AU_C_INK;
            sc_ink(px + y * AU_W + x, x, y, d * sc_smooth((float)(hy - y) * 0.3f + 0.2f), AU_C_INK, AU_NI, au.seed);
        }
    }
}

/* the lake: its wash, a little darker near; the ranges upside down in it (broken by the ripples); fine ripple lines;
 * the stars faintly in it */
SC_SMALL static void au_lake(void)
{
    int32_t x, y, i, hy = au.hy;
    uint8_t *px = r8_bg.px;
    for (y = hy; y < AU_H; y++) {
        float d = (float)(y - hy) / (float)(AU_H - hy);
        int32_t f = (int32_t)((1.0f + 3.0f * d) * 16.0f), gap = au_noise2((float)y * 0.7f, 9.0f, 49) < 0.3f;
        for (x = 0; x < AU_W; x++) {
            int32_t yr = 2 * hy - y, lv = (f >> 4) + sc_mott(x, y, f & 15, au.seed);
            uint8_t m;
            if (yr >= 0 && yr < hy) {                 /* (the ranges above, mirrored) */
                m = px[yr * AU_W + x];
                if (m >= AU_C_INK && m < AU_C_INK + AU_NI)
                    lv += (int32_t)((float)(m - AU_C_INK) * (gap ? 0.15f : 0.3f));
            }
            px[y * AU_W + x] = (uint8_t)(AU_C_WATER + (lv > AU_NW - 1 ? AU_NW - 1 : lv));
        }
    }
    for (i = 0; i < 23; i++) {                        /* ripple lines: fine, closer together far (as far apart as at
                                                       * 240: 40 on its rows) */
        float s = sc_frand(), d = s * s, yl = (float)hy + 2.0f + (float)(AU_H - hy - 4) * d,
              len = 8.0f + 50.0f * d * (0.5f + sc_frand()), x0 = sc_frand() * 260.0f - 20.0f;
        sc_stroke(&r8_bg, x0, yl, x0 + len, yl + (sc_frand() - 0.5f) * 1.5f, 0.5f + 0.4f * d, 0.3f, 0.12f + 0.12f * d,
                  0.5f, AU_C_WATER, AU_NW, au.seed);
    }
    for (i = 0; i < 41; i++) {                        /* the stars, faint in it (70 at 240) */
        float v = sc_frand();
        x = (int32_t)(sc_frand() * (float)AU_W);
        y = hy + 2 + (int32_t)((float)(AU_H - hy) * 0.6f * v * v);
        if (y < AU_H && px[y * AU_W + x] < AU_C_WATER + 6)
            px[y * AU_W + x] = (uint8_t)(AU_C_WLIT + 2 + (v > 0.5f));
    }
}

/* the near shore: snow (the paper), its edge on the water a broken line, dark stones in it capped with snow, dry
 * grass; spruces */
SC_SMALL static void au_shore(void)
{
    int32_t x, y, i;
    uint8_t *px = r8_bg.px;
    for (x = 0; x < AU_W; x++) {
        int32_t s = au.sy[x];
        for (y = s; y < AU_H; y++)
            px[y * AU_W + x] = (uint8_t)(AU_C_INK + sc_fibre(x, y, au.seed));
        if (au_noise2((float)x * 0.12f, 10.0f, 50) > 0.25f)
            sc_ink(px + s * AU_W + x, x, s, 0.55f, AU_C_INK, AU_NI, au.seed);
        sc_ink(px + (s + 1) * AU_W + x, x, s + 1, 0.15f, AU_C_INK, AU_NI, au.seed);
        for (y = s + 2; y < AU_H; y++)                /* (a faint wash low on the snow: the night) */
            sc_ink(px + y * AU_W + x, x, y, 0.06f * (float)(y - s) / (float)(AU_H - s), AU_C_INK, AU_NI, au.seed);
    }
    for (i = 0; i < 7; i++) {                         /* stones at the water's edge, snow on them */
        float cx = 10.0f + 220.0f * sc_frand(), rx = 3.0f + 6.0f * sc_frand(), ry = rx * 0.45f;
        int32_t s = au.sy[(int32_t)cx], xx, yy;
        for (yy = s - (int32_t)ry; yy <= s + 1; yy++)
            for (xx = (int32_t)(cx - rx); xx <= (int32_t)(cx + rx); xx++) {
                float ex = ((float)xx - cx) / rx, ey = ((float)yy - (float)s) / ry, e = ex * ex + ey * ey;
                if (e > 1.0f || xx < 0 || xx >= AU_W || yy < 0)
                    continue;
                sc_put(xx, yy, ey < -0.45f + 0.3f * au_noise2((float)xx * 0.5f, 11.0f, 51) ? 0.05f : 0.8f, AU_C_INK, AU_NI,
                       au.seed);
            }
    }
    for (i = 0; i < 5; i++) {                         /* dry grass through the snow (as far apart as at 240: 9 on its
                                                       * rows; its foot inside the picture) */
        float bx = 6.0f + 228.0f * sc_frand(), by = fm_minf((float)au.sy[(int32_t)bx] + 4.7f + 11.7f * sc_frand(), (float)(AU_H - 2));
        int j, n = 3 + (int)(sc_rnd() % 4u);
        for (j = 0; j < n; j++) {
            float fan = ((float)j - (float)(n - 1) * 0.5f) * 0.3f, hg = 5.0f + 9.0f * sc_frand();
            sc_stroke(&r8_bg, bx + fan * 2.0f, by, bx + fan * hg * 0.8f, by - hg, 0.55f, 0.25f, 0.7f, 0.25f, AU_C_INK, AU_NI,
                      au.seed);
        }
    }
    for (i = 0; i < au.ntree; i++)
        sc_spruce(&au.tree[i], i, au.tree[i].x > 120 ? -1.0f : 1.0f, au.sy[au.tree[i].x], AU_C_INK, AU_NI, au.seed);
}

SC_SMALL static void au_background(void)
{
    uint32_t keep = sc_rnd_state;
    sc_seed(au.seed * 2246822519u + 7u);
    au_sky();
    au_mountains();
    au_lake();
    au_shore();
    sc_rnd_state = keep;
}

/* the curtains this frame, by column: their edge waving, their light drifting along them (worked out every 8 columns,
 * between them mixed: the noise a column had been most of the frame), fine rays (a table, drifting), the swells */
static void au_curtains(void)
{
    float t = au.t, w = au.tw, bs[31], hs[31];
    int32_t c, x, i;
    for (c = 0; c < 2; c++) {
        for (i = 0; i < 31; i++) {
            float fx = (float)(i * 8);
            bs[i] = sc_smooth((au_noise2(fx * 0.022f - w * 0.035f, (float)c * 7.0f + t * 0.012f, 52) - 0.2f) * 1.7f);
            hs[i] = 0.65f + 0.35f * au_noise2(fx * 0.018f + t * 0.02f, (float)c * 5.0f + 1.0f, 54);
        }
        for (x = 0; x < AU_W; x++) {
            float fx = (float)x, b, br, h, sw = 0.0f, u = (float)(x & 7) * 0.125f, ru = fx * 0.4f + w * 0.3f + (float)c * 17.0f, rf;
            int32_t k = x >> 3, ri = (int32_t)ru;
            b = au.cb[c] + au.ca[c] * fm_sin_turns(fx * au.ck[c] + w * au.cw[c] + au.cp[c]) +
                au.ca[c] * 0.45f * fm_sin_turns(fx * au.ck[c] * 2.7f - w * au.cw[c] * 1.6f + au.cp[c] * 3.0f);
            br = (bs[k] + (bs[k + 1] - bs[k]) * u) * sc_smooth((fx - au.cx0[c]) * (1.0f / 30.0f)) *
                 sc_smooth((au.cx1[c] - fx) * (1.0f / 30.0f)) * (c ? 0.75f : 1.0f);
            for (i = 0; i < AU_NSG; i++) {           /* a swell: brighter and taller there, spreading */
                const au_surge_t *s = &au.sg[i];
                float kk, w, d;
                if (s->t < 0.0f || s->c != c)
                    continue;
                kk = s->t < AU_SWELL_AT ? sc_smooth(s->t / AU_SWELL_AT) : 1.0f - sc_smooth((s->t - AU_SWELL_AT) / 4.5f);
                w = 14.0f + 18.0f * s->st + 10.0f * s->t;
                d = (fx - s->x) / w;
                if (d * d < 1.0f)
                    sw += s->st * kk * (1.0f - d * d) * (1.0f - d * d);
            }
            rf = ru - (float)ri;
            br = fm_minf(1.0f, br * (0.55f + 0.45f * (au_ray[ri & 63] + (au_ray[(ri + 1) & 63] - au_ray[ri & 63]) * rf)) + sw);
            h = au.ch[c] * (hs[k] + (hs[k + 1] - hs[k]) * u) * (1.0f + 0.5f * sw);
            au_base[c][x] = (int16_t)(b * 4.0f);
            au_bri[c][x] = (uint8_t)(br * 255.0f);
            au_hgt[c][x] = (uint8_t)fm_minf(h, 250.0f);
        }
    }
}

/* the aurora's fall up the rays (prof, by 63rds of a ray's height) and its strength (gain), this frame: a faint
 * aurora draws nothing rather than a band of jade over the sky's own */
static float au_gain;
static uint8_t au_prof8[64];
static void au_draw(void)
{
    int32_t x, y, c, i, hy = au.hy;
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px;
    float av = au.aur + au.aurd;                      /* (the aurora drawn: the aurora now but just after a mood) */
    r8_copy(&r8_fb, &r8_bg);
    if (au.moon_up > 0.0f)                            /* (the moon and its light first: the aurora in front of it) */
        au.moon_seen = sc_ink_moon(&au.mn, au.moon_x, au.moon_y, AU_C_AUR, AU_C_MOON, AU_C_HALO, 4, au.seed);
    if (av > 0.03f) {
        au_gain = fm_minf(1.0f, av * 1.4f) * ((float)(AU_NAL - 1) * 16.0f / 255.0f);
        for (i = 0; i < 64; i++) {                    /* its light up the rays: brightest at the edge, a soft fall */
            float u = (float)i / 63.0f;
            au_prof8[i] = (uint8_t)(255.0f * (u < 0.05f ? 1.0f : 0.9f * fm_powf(1.0f - u, 1.1f)));
        }
        au_curtains();
        for (c = 0; c < 2; c++)                       /* the curtains over the open sky (down each column, its level
                                                       * worked out as au_level, without a division a pixel) */
            for (x = 0; x < AU_W; x++) {
                float bf = (float)au_base[c][x] * 0.25f, h = (float)au_hgt[c][x], g = (float)au_bri[c][x] * au_gain,
                      k = 63.0f / (h + 0.01f), um;
                int32_t y0, y1 = (int32_t)(bf + 2.0f), gi = (int32_t)g, ki, ip;
                if (au_bri[c][x] < 6 || h < 2.0f || g < 1.0f)
                    continue;
                um = 1.0f - fm_powf(1.0f / (0.9f * g), 1.0f / 1.1f);   /* (above this its light rounds to nothing) */
                y0 = (int32_t)(bf - h * fm_clampf(um, 0.05f, 1.0f));
                y0 = y0 < 0 ? 0 : y0;
                ki = (int32_t)(k * 65536.0f);         /* (its place up the ray, 16.16, stepping down the rows) */
                ip = (int32_t)((bf - (float)y0) * k * 65536.0f);
                for (y = y0; y <= y1 && y < hy; y++, ip -= ki) {
                    uint8_t *p = fb + y * AU_W + x;
                    int32_t lv, v;
                    if (bg[y * AU_W + x] >= AU_C_AUR)
                        continue;
                    v = ip < 0 ? (int32_t)(g * (1.0f + 0.5f * (bf - (float)y))) :   /* (just under its edge: fading) */
                        (gi * au_prof8[ip >= 63 << 16 ? 63 : ip >> 16]) >> 8;
                    lv = (v >> 4) + ((v & 15) > au_thr[(y & 31) << 5 | (x & 31)]);
                    if (lv <= 0)
                        continue;
                    if (*p >= AU_C_AUR && *p < AU_C_AUR + AU_NAB * AU_NAL && (*p - AU_C_AUR) % AU_NAL > lv)
                        continue;                     /* (the other curtain brighter here) */
                    *p = (uint8_t)(AU_C_AUR + au_band[y] * AU_NAL + (lv > AU_NAL - 1 ? AU_NAL - 1 : lv));
                }
            }
        for (y = hy + 1; y < AU_H; y++) {             /* and in the lake: the sky above it mirrored (as just drawn),
                                                       * in the ripples' streaks */
            int32_t ys = 2 * hy - y, lv, dim;
            const uint8_t *q;
            float n;
            if (ys < 0 || (n = au_noise2((float)y * 0.55f, au.t * 0.25f, 55)) < 0.45f)
                continue;
            dim = n < 0.58f;                          /* (a streak coming or going: fainter, not all at once) */
            q = fb + ys * AU_W + (int32_t)(1.5f * fm_sin_turns((float)y * 0.37f + au.t * 0.3f));   /* (and swaying a
                                                       * pixel either way, each row in its own time) */
            for (x = 1; x < AU_W - 1; x++) {
                uint8_t *p = fb + y * AU_W + x;
                if (q[x] < AU_C_AUR || q[x] >= AU_C_AUR + AU_NAB * AU_NAL || *p < AU_C_WATER || *p >= AU_C_WATER + 8)
                    continue;
                lv = (q[x] - AU_C_AUR) % AU_NAL - dim;
                if (lv > 1)
                    *p = (uint8_t)(AU_C_WAUR + lv - 1);
            }
        }
    }
    if (au.moon_up > 0.0f) {
        sc_ink_moon(&au.mn, au.moon_x, au.moon_y, AU_C_AUR, AU_C_MOON, AU_C_HALO, -1, au.seed);   /* (its lit part
                                                       * shining through the aurora; the night side behind it) */
        if (au.moon_y < (float)hy)                    /* its light on the lake: short strokes under it */
            for (y = hy + 2; y < AU_H; y++) {
                float d = (float)(y - hy) / (float)(AU_H - hy), w = (1.0f + 10.0f * d) * au.moon_up;
                if (au_noise2((float)y * 0.8f, au.t * 0.3f, 56) < 0.55f)
                    continue;
                for (x = (int32_t)(au.moon_x - w); x <= (int32_t)(au.moon_x + w); x++)
                    if (x >= 0 && x < AU_W && fb[y * AU_W + x] >= AU_C_WATER && fb[y * AU_W + x] < AU_C_WATER + 10 &&
                        au_noise2((float)x * 0.3f, (float)y + au.t * 0.4f, 57) < 0.6f)
                        fb[y * AU_W + x] = (uint8_t)(AU_C_WLIT + (d < 0.3f));
            }
    }
    for (i = 0; i < 6; i++) {                         /* ripples going down the wind: short ink strokes on the lake,
                                                       * longer in a gust (the wind seen, the noon's picture not still) */
        uint32_t h = sc_hash(i, 0, 64, au.seed);
        int32_t n = 5 + (int32_t)((float)(10u + (h >> 8 & 15u)) * au.gust), k,
                x0 = (int32_t)((float)(h >> 12 & 255u) + au.rip * (float)(3 + i % 3) * 0.25f) % 300 - 30;
        uint8_t *p = fb + (hy + 3 + (int32_t)(h % (uint32_t)(AU_H - hy - 4))) * AU_W;
        for (k = 0; k < n; k++)
            if (x0 + k >= 0 && x0 + k < AU_W && p[x0 + k] >= AU_C_WATER && p[x0 + k] < AU_C_WATER + AU_NW - 7 &&
                sc_hash(k, i, 65, au.seed) >> 30)
                p[x0 + k] = (uint8_t)(au.night > 0.4f ? AU_C_WLIT + 3 - (k > 1 && k < n - 2) :   /* (light by night) */
                                      p[x0 + k] + (k > 1 && k < n - 2 ? 7 : 3));
    }
    if (au.kr_t >= 0.0f) {                            /* a black key: a ring spreading on the lake, fading */
        int32_t r = 2 + (int32_t)(au.kr_t * 9.0f), k = (int32_t)(au.kr_t * 2.4f), dy;
        for (x = -r; x <= r; x++)
            for (dy = -1; dy <= 1; dy++) {
                int32_t ax = x < 0 ? -x : x, px2 = au.kr_x + x;
                uint8_t *p = fb + (au.kr_y + dy) * AU_W + px2;
                if ((dy ? ax > r - 2 : ax < r - 1) || px2 < 0 || px2 >= AU_W || *p < AU_C_WATER || *p >= AU_C_WATER + AU_NW - 8)
                    continue;
                *p = (uint8_t)(au.night > 0.4f ? AU_C_WLIT + k : *p + 8 - 2 * k);   /* (light by night, ink by day) */
            }
    }
    for (i = 0; i < AU_NFL; i++) {                    /* a star flaring: its arms out and back */
        const au_flare_t *f = &au.fl[i];
        int32_t n, k;
        float a;
        if (f->t < 0.0f)
            continue;
        a = fm_sin_turns(fm_minf(f->t / 1.4f, 1.0f) * 0.5f);
        n = (int32_t)(a * 3.5f);
        x = f->x;
        y = f->y;
        if (x < 4 || x >= AU_W - 4 || y < 4 || y >= hy)
            continue;
        if (bg[y * AU_W + x] < AU_C_AUR)
            fb[y * AU_W + x] = AU_C_MOON;
        for (k = 1; k <= n; k++) {
            uint8_t cc = (uint8_t)(AU_C_HALO + (k - 1 > 3 ? 3 : k - 1));
            if (bg[y * AU_W + x - k] < AU_C_AUR) fb[y * AU_W + x - k] = cc;
            if (bg[y * AU_W + x + k] < AU_C_AUR) fb[y * AU_W + x + k] = cc;
            if (bg[(y - k) * AU_W + x] < AU_C_AUR) fb[(y - k) * AU_W + x] = cc;
            if (bg[(y + k) * AU_W + x] < AU_C_AUR) fb[(y + k) * AU_W + x] = cc;
        }
    }
    if (au.met.t >= 0.0f) {                           /* a shooting star: a white stroke, its tail fading */
        const au_meteor_t *m = &au.met;
        float u = m->t > m->life ? (m->t - m->life) / 0.6f : 0.0f,   /* its end: slowing to a stop, all of it paling */
              tt = fm_minf(m->t, m->life) + 0.6f * (u - 0.5f * u * u),
              len = 34.0f * (u > 0.0f ? 1.0f - 0.5f * u : fm_minf(1.0f, m->t * 3.0f)),
              hx = m->x + m->vx * tt, hy2 = m->y + m->vy * tt, sp = fm_sqrtf(m->vx * m->vx + m->vy * m->vy), k;
        for (k = 0.0f; k < len; k += 0.7f) {
            int32_t px2 = (int32_t)(hx - m->vx / sp * k), py2 = (int32_t)(hy2 - m->vy / sp * k);
            if (px2 < 0 || px2 >= AU_W || py2 < 0 || py2 >= hy || bg[py2 * AU_W + px2] >= AU_C_AUR)
                continue;
            c = (int32_t)(u * 4.0f) + (int32_t)(k * 4.0f / (len + 1.0f));
            if (c < 4)
                fb[py2 * AU_W + px2] = (uint8_t)(k < 1.5f && u <= 0.0f ? AU_C_MOON : AU_C_HALO + c);
        }
    }
}

/* ------------------------------------------------------------------ world --- */
/* the light now: the moon's place */
static void au_light(void)
{
    float n = (au.day - 0.53f) * (1.0f / 0.44f);
    au.moon_up = n > 0.0f && n < 1.0f ? sc_smooth(n * 8.0f) * sc_smooth((1.0f - n) * 8.0f) : 0.0f;
    au.moon_x = 40.0f + 160.0f * n;
    au.moon_y = (float)au.hy + 24.0f - fm_sin_turns(n * 0.5f) * AU_MOON_A;   /* (from behind the ranges and back) */
}

/* the aurora now: Aurora x the hour x a storm rising and dying down over some minutes; the wind */
static void au_weather(void)
{
    float storm = 0.6f + 0.4f * fm_sin_turns(au.t * (1.0f / 330.0f) + au.sph), was = au.aur;
    au.aur = (float)au.kv[AU_K_AURORA] * 0.01f * au.aurday * (au.hold < 0.0f ? storm : 0.85f + 0.15f * storm);
    if (au.aurj) {                                    /* a mood just chosen: the sound has the aurora at once, the
                                                       * picture from where it was (au_step glides aurd to 0) */
        au.aurd += was - au.aur;
        au.aurj = 0;
    }
    au.gust = au_noise2(au.t * 0.05f, 60.0f, 61);
}

/* the swells: the stronger the aurora, the oftener the curtain swells where it is bright; at its brightest, a long
 * note there */
static void au_swells(float dt)
{
    int i, k;
    for (i = 0; i < AU_NSG; i++) {
        au_surge_t *s = &au.sg[i];
        if (s->t < 0.0f)
            continue;
        s->t += dt;
        if (!s->sung && s->t >= AU_SWELL_AT) {
            s->sung = 1;
            if (cd_swell(s->x * (1.0f / 240.0f), 0.3f + 0.6f * s->st, 4500))
                au.swells++;
        }
        if (s->t > AU_SWELL_AT + 4.5f)
            s->t = -1.0f;
    }
    au.swell_next -= dt * (0.15f + 0.85f * au.aur) * (0.6f + 0.008f * (float)au.kv[AU_K_ACT]);
    if (au.swell_next > 0.0f || au.aur < 0.06f)
        return;
    au.swell_next = 4.0f + 6.0f * sc_frand();
    for (i = 0; i < AU_NSG; i++)
        if (au.sg[i].t < 0.0f) {
            au_surge_t *s = &au.sg[i];
            int c = sc_frand() < 0.7f ? 0 : 1, best = (int)(sc_frand() * 239.0f);
            for (k = 0; k < 6; k++) {                 /* (where the curtain is bright: a few looks) */
                int x = 8 + (int)(sc_frand() * 224.0f);
                if (au_bri[c][x] > au_bri[c][best])
                    best = x;
            }
            s->c = (uint8_t)c;
            s->x = (float)best;
            s->st = 0.4f + 0.6f * sc_frand();
            s->t = 0.0f;
            s->sung = 0;
            return;
        }
}

/* the stars: now and then (the darker the night, the oftener) a bright one flares, a high note; none behind a
 * mountain, a spruce or the moon */
static int au_hidden(int32_t x, int32_t y)
{
    float dx = (float)x - (float)(int32_t)au.moon_x, dy = (float)y - (float)(int32_t)au.moon_y, r = au.mn.r + 2.0f;
    return r8_bg.px[y * AU_W + x] >= AU_C_AUR || (au.moon_up > 0.0f && dx * dx + dy * dy < r * r);
}
static void au_flare_at(int32_t x, int32_t y)
{
    int i, k = 0;
    for (i = 0; i < AU_NFL; i++) {
        if (au.fl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (au.fl[i].t > au.fl[k].t)
            k = i;
    }
    au.fl[k].x = (int16_t)x;
    au.fl[k].y = (int16_t)y;
    au.fl[k].t = 0.0f;
}
static void au_flares(float dt)
{
    int i;
    for (i = 0; i < AU_NFL; i++)
        if (au.fl[i].t >= 0.0f && (au.fl[i].t += dt) > 1.4f)
            au.fl[i].t = -1.0f;
    au.flare_next -= dt * (0.15f + 0.85f * au.night) * (0.4f + 0.012f * (float)au.kv[AU_K_ACT]);
    if (au.flare_next > 0.0f)
        return;
    au.flare_next = 2.0f + 4.5f * sc_frand();
    i = (int)(sc_rnd() % AU_NSTAR);
    if (au_hidden(au.star[i].x, au.star[i].y))
        return;                                       /* (none this time) */
    au_flare_at(au.star[i].x, au.star[i].y);
    if (cd_pluck((float)au.star[i].x * (1.0f / 240.0f), 0.3f + 0.4f * sc_frand(), 1500))
        au.flares++;
}

/* the shooting stars (Meteors: how often; none at 0): a stroke across the sky, a phrase falling */
static void au_meteors(float dt)
{
    float m = (float)au.kv[AU_K_METEORS] * 0.01f;
    au_meteor_t *s = &au.met;
    if (s->t >= 0.0f && (s->t += dt) > s->life + 0.6f)
        s->t = -1.0f;
    if (m <= 0.0f)
        return;
    au.met_next -= dt * m * (0.3f + 0.7f * au.night);
    if (au.met_next > 0.0f || s->t >= 0.0f)
        return;
    au.met_next = 15.0f + 50.0f * sc_frand();
    s->x = 30.0f + 180.0f * sc_frand();
    s->y = 8.0f * AU_K + (float)au.hy * 0.4f * sc_frand();
    s->vx = (90.0f + 70.0f * sc_frand()) * (s->x > 120.0f ? -1.0f : 1.0f);
    s->vy = (60.0f + 50.0f * sc_frand()) * AU_K;     /* (down as much of the sky as at 240) */
    s->life = 0.7f + 0.5f * sc_frand();
    s->t = 0.0f;
    cd_run(s->x * (1.0f / 240.0f), -1, 3 + (int)(sc_rnd() % 3u), 110u + sc_rnd() % 70u, 0.4f + 0.3f * sc_frand());
    au.meteors++;
}

/* the wind's own sound, rising and falling (its kind: Wind is; its level: Wind) */
static void au_bed(void)
{
    int lv = (int)((float)au.kv[AU_K_WIND] * (0.55f + 0.45f * au.gust));
    if (lv - au.bed_sent > 1 || au.bed_sent - lv > 1 || (lv == 0 && au.bed_sent)) {
        fm_bed(FM_BED_WIND, lv);
        au.bed_sent = (int16_t)lv;
    }
}

static void au_mix(void)
{
    fm_part_level(1, au.kv[AU_K_NOTES]);
    fm_part_level(3, au.kv[AU_K_NOTES]);              /* (a shooting star's phrase) */
    fm_part_level(4, sc_bass_level(3, au.kv[AU_K_NOTES]));            /* (a swell) */
    fm_part_level(5, au.kv[AU_K_NOTES]);              /* (MIDI in's alone; nothing of the scene before left on it) */
    cd_drone_level(au.kv[AU_K_DRONE]);
    if (au.kv[AU_K_WATERIS] > 0)
        fm_bed_style(FM_BED_STREAM, au.kv[AU_K_WATERIS] - 1);
    fm_bed(FM_BED_STREAM, au.kv[AU_K_WATERIS] > 0 ? au.kv[AU_K_WATER] : 0);
    au.bed_sent = -9;                                 /* (the wind sent again at the next step) */
}

static void au_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    au.t = sc_clock(&au.clk, dt);
    au.tw = sc_clock(&au.wclk, dt * (0.5f + 0.01f * (float)au.kv[AU_K_AURORA]));   /* (a knob turned: they go faster, never jump) */
    if (au.hold < 0.0f) {
        float was = au.day;
        au.day += dt * (1.0f / 1800.0f);              /* (a day in 30 minutes) */
        au.day -= fm_floorf(au.day);
        sc_glide_at(&au.glide, au.hold);              /* (a mood chosen next glides from here) */
        if (au.day < was) {                           /* dawn: a new moon for the night to come; the key may move */
            sc_moon_repick(&au.mn, 1.0f, au.seed * 2654435761u + (uint32_t)(au.t * 10.0f));
            cd_dawn();
        }
    } else {
        au.day = sc_glide(&au.glide, au.day, au.hold, dt);
    }
    au_weather();
    if (au.aurd != 0.0f) {                            /* (some seconds, then exactly the aurora now) */
        au.aurd -= au.aurd * fm_minf(1.0f, dt * 0.6f);
        if (fm_fabsf(au.aurd) < 0.004f)
            au.aurd = 0.0f;
    }
    au.rip += dt * (3.0f + 12.0f * au.gust);          /* (the wind's speed added up: a gust never jumps them) */
    if (au.rip >= 1200.0f)
        au.rip -= 1200.0f;
    if (au.kr_t >= 0.0f && (au.kr_t += dt) > 1.6f)
        au.kr_t = -1.0f;
    au_light();
    cd_step(dt_ms);
    cd_light(au.day > 0.42f && au.day < 0.60f ? SC_YO : au.day >= 0.60f && au.day < 0.92f ? SC_MINYO : SC_BRIGHT);
    au_swells(dt);                                    /* (Natural: the scale the light's; a mood holds its own) */
    au_flares(dt);
    au_meteors(dt);
    au_bed();
    sc_tone(2, -0.3f + 1.2f * au.aur);              /* (the aurora strong: its sines bloom) */
    sc_tone(4, -0.2f + 0.8f * au.aur);
    au_palette();
}

/* the keys: a white one flares a star in the sky at its place and plays its note; a black one, a note of its own
 * (the next draft gives them more) */
SC_SMALL static void au_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};   /* (over the white keys' notes) */
    int b;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            cd_note_key(AU_KLO + BK_W[b], pos, 0.45f, 1500, 1, 0u);
            if (sc_key_pic) {
                au.kr_x = (int16_t)(12.0f + 216.0f * pos);
                au.kr_y = (int16_t)(au.hy + 8 + (int32_t)(sc_hash(b, (int32_t)au.keys, 66, au.seed) % 14u));
                au.kr_t = 0.0f;
            }
            if (!proj.kbd[0])
                cd_run(pos, -1, 3, 130u, 0.5f);       /* (a meteor's fall; on the Piano they are its notes) */
            au.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            int32_t x = 12 + 216 * b / (FM_NWHITE - 1), y = 6 + (int32_t)(sc_hash(b, (int32_t)au.keys, 62, au.seed) % 23u);
            while (y < au.hy - 4 && au_hidden(x, y))
                y++;
            if (sc_key_pic)
                au_flare_at(x, y);
            cd_note_key(AU_KLO + b, (float)x * (1.0f / 240.0f), 0.6f, 1500, 1, 0u);
            au.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void au_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = AU_KNOB[i][3];
}

SC_SMALL static void au_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&au, 0, sizeof au);
    au.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)                    /* (an older or damaged save: that knob as made) */
        if (AU_KNOB[i][1] > AU_KNOB[i][0] && (kv[i] < AU_KNOB[i][0] || kv[i] > AU_KNOB[i][1]))
            kv[i] = AU_KNOB[i][3];
    au.seed = seed | 1u;
    au_place();
    sc_moon_repick(&au.mn, 1.0f, au.seed * 2654435761u + 11u);
    for (i = 0; i < AU_NSG; i++)
        au.sg[i].t = -1.0f;
    for (i = 0; i < AU_NFL; i++)
        au.fl[i].t = -1.0f;
    au.met.t = au.kr_t = -1.0f;
    m = sc_mood_base(kv[AU_K_MOOD], AU_NMOOD);
    au.hold = AU_MOOD_DAY[m];
    au.day = au.hold >= 0.0f ? au.hold : 0.58f + 0.06f * (float)(seed % 100u) * 0.01f;   /* (Natural: the evening,
                                                       * the aurora coming) */
    sc_glide_at(&au.glide, au.hold);
    sc_seed(au.seed * 2654435761u + 7u);
    r8_dark(AU_DARK);
    au_light();
    au_palette();                                     /* (the hour's aurora first, then the aurora now) */
    au_weather();
    au_palette();
    au.swell_next = 2.0f + 3.0f * sc_frand();         /* (a swell soon) */
    au.flare_next = 1.0f + 3.0f * sc_frand();
    au.met_next = 8.0f + 20.0f * sc_frand();
    cd_init(seed);
    cd_activity((float)kv[AU_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[AU_K_ECHO] * 0.01f);
    cd_change_mode(1);                                /* (the key's drift: always slow) */
    if (m > 0)
        cd_tune(AU_MOOD_SCALE[m], 0.0f);
    cd_range(AU_KLO, AU_KN);
    fm_part_patch(1, AU_TONE_SLOT[kv[AU_K_TONE] % AU_NTONE]);   /* the stars */
    fm_part_patch(2, FM_ENG_SLOT + FM_ES_SINEPAD);    /* the drone: the night's sines, clear */
    fm_part_patch(3, FM_ENG_SLOT + FM_ES_SINESWELL);  /* a shooting star's phrase (blooming, not the stars' plucks) */
    fm_part_patch(4, FM_ENG_SLOT + FM_ES_SINEPAD);    /* the bass, a curtain's swell */
    fm_part_patch(5, ZN_DEEP_PAD);                    /* (MIDI in's alone: the scene plays four) */
    fm_part_release(1, 2600);
    fm_part_release(2, 4000);
    fm_part_release(3, 2400);
    fm_part_release(4, 5500);
    fm_part_release(5, 4000);
    au_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 14);
    fm_bed_style(FM_BED_WIND, kv[AU_K_WINDIS]);
    fm_bed(FM_BED_RAIN, 0);
    cd_melody(kv[AU_K_PHRASE] == 1);
    cd_arc_amount((float)kv[AU_K_TIDE] * 0.01f);
    cd_depth_send(kv[AU_K_WARMTH]);
}

SC_SMALL static void au_leave(void)
{
    cd_stop();
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void au_knob(int i, int32_t e)
{
    if (i == AU_K_MOOD) {                             /* a mood: every knob to the sound, its time and scale */
        int m = sc_mood_base(au.kv[AU_K_MOOD], AU_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != AU_K_SPACE)
                au_knob(j, 0);
        cd_tune(AU_MOOD_SCALE[m], 0.0f);
        au.hold = AU_MOOD_DAY[m];
        au.aurj = 1;
        return;
    }
    if (i == AU_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || AU_KNOB[i][1] <= AU_KNOB[i][0])
        return;
    if (i == AU_K_WINDIS)
        sc_air_wrap(&au.kv[i], e);
    else if (i == AU_K_TONE || i == AU_K_WATERIS || i == AU_K_PHRASE)
        sc_knob_wrap(&au.kv[i], e, AU_KNOB[i][0], AU_KNOB[i][1]);
    else
        sc_knob_turn(&au.kv[i], e, AU_KNOB[i][0], AU_KNOB[i][1], AU_KNOB[i][2]);
    switch (i) {
    case AU_K_ACT: cd_activity((float)au.kv[AU_K_ACT] * 0.01f); break;
    case AU_K_TONE: fm_part_patch(1, AU_TONE_SLOT[au.kv[AU_K_TONE] % AU_NTONE]); break;
    case AU_K_NOTES: case AU_K_DRONE: case AU_K_WIND: case AU_K_WATER: case AU_K_WATERIS: au_mix(); break;
    case AU_K_WINDIS: fm_bed_style(FM_BED_WIND, au.kv[AU_K_WINDIS]); break;
    case AU_K_ECHO: cd_echo_amount((float)au.kv[AU_K_ECHO] * 0.01f); break;
    case AU_K_WARMTH: cd_depth_send(au.kv[AU_K_WARMTH]); break;
    case AU_K_PHRASE: cd_melody(au.kv[AU_K_PHRASE] == 1); break;
    case AU_K_TIDE: cd_arc_amount((float)au.kv[AU_K_TIDE] * 0.01f); break;
    default: break;                                   /* (Aurora, Meteors: the sky reads them as it goes) */
    }
}

SC_SMALL static void au_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Aurora", "Meteors", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != AU_K_SPACE && AU_KNOB[i][1] <= AU_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case AU_K_MOOD: copy_str(val, AU_MOOD_NAME[sc_mood_base(au.kv[AU_K_MOOD], AU_NMOOD)], 11); break;
    case AU_K_TONE: copy_str(val, AU_TONE_NAME[au.kv[AU_K_TONE] % AU_NTONE], 11); break;
    case AU_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case AU_K_WATERIS: copy_str(val, au.kv[AU_K_WATERIS] ? SC_WATER_NAME[(au.kv[AU_K_WATERIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case AU_K_WINDIS: copy_str(val, AIR[au.kv[AU_K_WINDIS] & 3], 11); break;
    case AU_K_PHRASE: copy_str(val, PHRASE[au.kv[AU_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)au.kv[i], val); break;
    }
}

/* a new picture (PLAY; the glue fades through dark): the sky goes on */
SC_SMALL static void au_regrow(uint32_t seed)
{
    int i;
    au.seed = seed | 1u;
    au_place();
    sc_moon_repick(&au.mn, 1.0f, au.seed * 2654435761u + 11u);
    for (i = 0; i < AU_NSG; i++)                      /* (a swell or a flare on the picture before) */
        au.sg[i].t = -1.0f;
    for (i = 0; i < AU_NFL; i++)
        au.fl[i].t = -1.0f;
    au_background();
}

/* a mood as it was made (the glue keeps the player's tweaks): the defaults, then the mood's own */
SC_SMALL static void au_mood_kv(int m, int16_t *kv)
{
    au_defaults(kv);
    m = sc_mood_base(m, AU_NMOOD);
    kv[AU_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, AU_MOODS[m], 6);
}
static const char *au_mood_name(int m) { return AU_MOOD_NAME[sc_mood_base(m, AU_NMOOD)]; }

static const scene_t SCENE_AURORA = {"Aurora", 3, au_defaults, au_enter, au_leave, au_background, au_step, au_draw,
                                     au_key, au_knob, au_knob_text, au_regrow, 1, 0, AU_NMOOD, au_mood_kv,
                                     au_mood_name};
