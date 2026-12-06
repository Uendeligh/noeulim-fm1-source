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
#define SEA_SCALE SC_YO                                /* fixed per scene: mood changes hold the scene's key and scale */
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
    SEA_C_SPR = 150,   /* 6: SEA_C_INK+58..63 (기존 미사용), SC_SPR_SEA_BOAT */
    SEA_C_WATER = 156, /* SEA_NW: the same paper .. the water's darkest line (a little short of the darkest ink) */
    SEA_C_PATH = 188,  /* 8: the sun's red (the moon's light) on the water, far .. near */
    SEA_C_GLINT = 196, /* 4: a glint, its heart .. its edge */
    SEA_C_FOAM = 200,  /* 4: foam (the paper left), brightest .. thin */
    SEA_C_ART = 204,   /* SC_ART_NC (48): 204..251, 수묵담채 배경 */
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
 * paper warms toward sundown with a pale peach wash low in the sky; indigo ink comes down in the evening and
 * covers the night only part way, the moon and the stars left unpainted */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red;               /* the paper; the wash overhead, its color at the horizon; the
                                                       * ink; the sun's red */
    uint8_t top_amt, hor_amt, sun, stars;             /* how much wash overhead, at the horizon; how strong the sun's
                                                       * red; the stars (the night) */
} sea_key_t;
static const sea_key_t SEA_KEYS[] = {
    {0.00f, 0xE6DED2u, 0x5A687Cu, 0xE2C8B4u, 0x2A3240u, 0xC07860u, 120, 90, 150, 60},
    {0.08f, 0xEFE9DCu, 0x8E9AA8u, 0xEED8C4u, 0x2A3038u, 0xC48068u, 30, 25, 90, 0},
    {0.25f, 0xF2EDE1u, 0x98A2B0u, 0xF2EDE1u, 0x2C3238u, 0xC07860u, 22, 0, 80, 0},
    {0.40f, 0xF1E8D6u, 0x94909Eu, 0xE6CEBAu, 0x2C3238u, 0xC08068u, 26, 30, 140, 0},
    {0.44f, 0xF0E6D4u, 0x908C9Au, 0xE6CEBAu, 0x2E343Cu, 0xC88870u, 40, 60, 200, 0},
    {0.50f, 0xEDD8C4u, 0x726C7Au, 0xDDB8A4u, 0x2E3038u, 0xC88878u, 70, 95, 255, 0},
    {0.56f, 0xD4CCC8u, 0x5A6478u, 0x9A8E9Eu, 0x2A3240u, 0xB08880u, 140, 100, 200, 60},
    {0.64f, 0xC8C6C8u, 0x3A4458u, 0x6E8098u, 0x242C40u, 0xA87870u, 205, 175, 60, 200},
    {0.75f, 0xC4C6CCu, 0x2A3448u, 0x5C6C84u, 0x1E2638u, 0x987068u, 220, 195, 0, 255},
    {0.92f, 0xD0D0D4u, 0x3A4458u, 0x7A8498u, 0x242C40u, 0xA87870u, 200, 150, 60, 190},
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
    sc_pic_t pic;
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
    uint32_t paper, top, hor, ink, red, lit, band[SEA_NB], base, c, d, wash_rgb, night_rgb, art_sky;
    float wash_amt, night_amt;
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
        float v = (float)i / (float)(SEA_NB - 1), tw = sc_tw4(0.7f + 0.18f * fm_sin_turns(sea.t * 0.23f + (float)i * 0.37f) +
                                                0.12f * fm_sin_turns(sea.t * 0.61f + (float)i * 0.83f));   /* (4-step quantized) */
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
    wash_rgb = r8_mix(hor, red, 0.22f);               /* 노을: 옅은 복숭아 바림 */
    wash_amt = glow * 0.28f;
    night_rgb = 0x242C40u;                            /* 밤: 쪽빛 담묵 */
    night_amt = st * 0.58f;
    art_sky = r8_mix(r8_mix(0xE8DCD0u, wash_rgb, wash_amt), night_rgb, night_amt);
    r8_pal_set(SEA_C_SUN, r8_mix(r8_mix(art_sky, red, sa), 0x902418u, 0.2f * sa));
    for (j = 0; j < 5; j++)
        r8_pal_set(SEA_C_SUN + 1 + j, r8_mix(art_sky, r8_mix(red, paper, 0.07f * (float)j), sa));
    r8_pal_set(SEA_C_MOON, lit);
    r8_pal_set(SEA_C_MOON + 1, r8_mix(art_sky, lit, 0.07f));
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_HALO + j, r8_mix(art_sky, paper, (0.3f - 0.07f * (float)j) * st));
    r8_pal_ramp(SEA_C_INK, SEA_NI, base, ink);
    r8_pal_ramp(SEA_C_WATER, SEA_NW, base, r8_mix(base, ink, SEA_WMAX));
    for (j = 0; j < 8; j++) {                         /* the light on the water: red by day, the paper by night */
        float v = (float)j / 7.0f;
        r8_pal_set(SEA_C_PATH + j, r8_mix(r8_mix(art_sky, red, (0.45f + 0.4f * v) * sa), r8_mix(art_sky, lit, 0.5f + 0.35f * v), st));
    }
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_GLINT + j, r8_mix(r8_mix(r8_mix(red, 0xFFF4E0u, 0.35f - 0.1f * (float)j), art_sky, 1.0f - sa * 0.9f - 0.1f),
                                           r8_mix(lit, art_sky, 0.15f * (float)j), st));
    for (j = 0; j < 4; j++)
        r8_pal_set(SEA_C_FOAM + j, r8_mix(lit, art_sky, 0.2f * (float)j));
    {
        /* Natural keeps today's wash. Named hours are absolute: pale apricot afternoon, peach sunset,
         * grey-violet dusk, indigo ink moon. ACC stays a vermilion seal (night amount stays low). */
        static const float BK[4] = {1.0f, 0.90f, 0.85f, 0.35f};
        static const sc_bank_t SEA_BANK[4] = {
            { 0xE6CEBAu, 0xE8D4C4u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.28f, 0.22f, 0.16f, 0.10f, 0.12f}, {0.06f, 0.04f, 0.03f, 0.02f, 0.0f} },
            { 0xDDB8A4u, 0xE6CEBAu, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.30f, 0.24f, 0.18f, 0.12f, 0.14f}, {0.18f, 0.14f, 0.10f, 0.06f, 0.0f} },
            { 0x9A8E9Eu, 0x8E96A4u, 0x242C40u, 0xE0703Cu, 0x242C40u,
              {0.26f, 0.20f, 0.14f, 0.10f, 0.08f}, {0.48f, 0.42f, 0.36f, 0.28f, 0.08f} },
            { 0x6E8098u, 0x5C6C84u, 0x1E2638u, 0xE0703Cu, 0x1E2638u,
              {0.16f, 0.12f, 0.10f, 0.08f, 0.0f}, {0.58f, 0.52f, 0.46f, 0.36f, 0.10f} },
        };
        float acc_sink = sc_smooth((st - 0.55f) * (1.0f / 0.20f));
        sc_bank_t nat, ba, bb, bo;
        int k;
        nat.wash = nat.far = wash_rgb;
        nat.night = night_rgb;
        nat.acc_w = red;
        nat.acc_n = art_sky;
        for (k = 0; k < 4; k++) {
            nat.w[k] = wash_amt * BK[k];
            nat.n[k] = night_amt * BK[k];
        }
        nat.w[4] = sa * 0.18f * (1.0f - acc_sink);
        nat.n[4] = 0.22f * acc_sink;
        sc_bank_sel(&ba, (int)sea.pic.a, &nat, SEA_BANK);
        sc_bank_sel(&bb, (int)sea.pic.b, &nat, SEA_BANK);
        sc_bank_blend(&bo, &sea.pic, &ba, &bb);
        sc_bank_apply(0, SEA_C_ART, &bo);
        sc_spr_pal(SC_SPR_SEA_BOAT, SEA_C_SPR, bo.wash, bo.w[0] * 0.70f, bo.night, bo.n[0] * 0.85f, 0);
    }
    r8_pal_commit(0xFFFFFFu, 0, 0);
    if (st <= 0.7f)
        r8_pal_commit_range_ex(SEA_C_ART + SC_ART_BANK0[SC_L_ACC], SC_ART_BANKN[SC_L_ACC], 0xFFFFFFu, 0, 0, 0);
}

/* the picture's own places, from its seed: the horizon, the sun's column, the near rock */
SC_SMALL static void sea_place(void)
{
    uint32_t h = sea.seed * 2654435761u;
    int32_t x, w, wr = 46 + (int32_t)(h >> 23 & 31u), hr = 20 + (int32_t)(h >> 1 & 15u);
    sea.hy = (int16_t)(61 + (int)(h >> 8 & 15u) * 9 / 15);
    sea.by = 125;
    sea.sx = (int16_t)SC_ART_ACC_X[0];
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

SC_SMALL static void sea_background(void)
{
    sc_art_decode(0, r8_bg.px, SEA_C_ART);
}

static int sea_wet(uint8_t c) { return sc_art_layer(c, SEA_C_ART) == SC_L_MID; }

static float sea_draw_moon(const sc_moon_t *m, float cx, float cy, int32_t ymax)
{
    int32_t ox = (int32_t)cx - SC_MST / 2, oy = (int32_t)cy - SC_MST / 2, x, y;
    uint32_t on = 0, seen = 0;
    if (sc_mst_r != m->r || sc_mst_off != m->off || sc_mst_side != m->side || sc_mst_seed != sea.seed)
        sc_moon_stamp(m, sea.seed);
    for (y = oy < 0 ? 0 : oy; y < oy + SC_MST && y < R8_H; y++) {
        const uint8_t *st = sc_mst + (y - oy) * SC_MST;
        for (x = ox < 0 ? 0 : ox; x < ox + SC_MST && x < R8_W; x++) {
            uint8_t v = st[x - ox];
            if (!v)
                continue;
            on += v < 3;
            if (y >= ymax || sc_art_layer(r8_bg.px[y * R8_W + x], SEA_C_ART) != SC_L_SKY)
                continue;
            if (v < 3) {
                r8_fb.px[y * R8_W + x] = (uint8_t)(SEA_C_MOON + v - 1);
                seen++;
            } else {
                r8_fb.px[y * R8_W + x] = (uint8_t)(SEA_C_HALO + v - 3);
            }
        }
    }
    return on ? (float)seen / (float)on : 0.0f;
}

static void sea_draw_gull(int32_t cx, int32_t cy, int frame, int dir, float vis)
{
    /* 11x6 px 뚜렷한 V자 날갯짓 갈매기 (3단계: 0 위, 1 수평, 2 아래), SKY 레이어에만 */
    static const int8_t WY[3][6] = {
        { 0, -1, -2, -3, -3, -2 }, /* 날개 위로 */
        { 0, -1, -1, -1,  0,  0 }, /* 활공/중간 */
        { 0,  0,  1,  2,  3,  2 }, /* 날개 아래로 */
    };
    int32_t k, hy = sea.hy;
    int f = frame % 3;
    uint8_t dark = (uint8_t)(SEA_C_INK + 52), mid = (uint8_t)(SEA_C_INK + 34);
    if (f < 0)
        f += 3;
    for (k = -5; k <= 5; k++) {
        int32_t ak = k < 0 ? -k : k;
        int32_t x = cx + k;
        int32_t y = cy + (int32_t)WY[f][ak];
        uint8_t col = ak <= 2 ? dark : mid;
        if (x >= 0 && x < SEA_W && y >= 0 && y < hy &&
            (vis >= 0.98f || sc_mott(x, y, (int)(vis * 16.0f), sea.seed)) &&
            sc_art_layer(r8_bg.px[y * SEA_W + x], SEA_C_ART) == SC_L_SKY)
            r8_fb.px[y * SEA_W + x] = col;
        if (ak <= 3) {
            int32_t y2 = y + 1;
            if (x >= 0 && x < SEA_W && y2 >= 0 && y2 < hy &&
                (vis >= 0.98f || sc_mott(x, y2, (int)(vis * 16.0f), sea.seed + 3u)) &&
                sc_art_layer(r8_bg.px[y2 * SEA_W + x], SEA_C_ART) == SC_L_SKY)
                r8_fb.px[y2 * SEA_W + x] = ak <= 1 ? dark : mid;
        }
    }
    /* 진행 방향 머리/부리 1px 강조 */
    {
        int32_t hx = cx + (dir >= 0 ? 1 : -1), hy2 = cy - 1;
        if (hx >= 0 && hx < SEA_W && hy2 >= 0 && hy2 < hy &&
            (vis >= 0.98f || sc_mott(hx, hy2, (int)(vis * 16.0f), sea.seed + 5u)) &&
            sc_art_layer(r8_bg.px[hy2 * SEA_W + hx], SEA_C_ART) == SC_L_SKY)
            r8_fb.px[hy2 * SEA_W + hx] = dark;
    }
}

static int sea_eff_mood(void)
{
    int m = sc_mood_base(sea.kv[SEA_K_MOOD], SEA_NMOOD);
    if (m != 0)
        return m;
    if (sea.day >= 0.63f && sea.day < 0.95f)
        return 4;
    if (sea.day >= 0.53f || sea.day < 0.06f)
        return 3;
    if (sea.day >= 0.47f)
        return 2;
    return 1;
}

static void sea_draw(void)
{
    int32_t x, y, i, hy = sea.hy, by = sea.by, tick = (int32_t)(sea.t * 6.0f);
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px;
    float wn = sc_pic_w(&sea.pic, 0), w1 = sc_pic_w(&sea.pic, 1), w2 = sc_pic_w(&sea.pic, 2);
    float w3 = sc_pic_w(&sea.pic, 3), w4 = sc_pic_w(&sea.pic, 4);
    float ng = sc_smooth((sea.day - 0.45f) * 25.0f) * (1.0f - sc_smooth((sea.day - 0.52f) * 25.0f));
    float nt = sc_smooth((sea.day - 0.51f) * 25.0f) * (1.0f - sc_smooth((sea.day - 0.62f) * 25.0f));
    float nmn, glow_w, twi_w, moon_w, gold_w, rest;
    if (sea.day < 0.08f)
        nt = fm_maxf(nt, 1.0f - sc_smooth((sea.day - 0.03f) * 20.0f));
    nmn = sc_smooth((sea.night - 0.55f) * 3.5f);
    glow_w = w2 + wn * ng;
    twi_w = w3 + wn * nt;
    moon_w = w4 + wn * nmn;
    gold_w = w1 + wn * (1.0f - fm_maxf(ng, fm_maxf(nt, nmn)));
    rest = fm_maxf(0.0f, 1.0f - gold_w - moon_w);
    r8_copy(&r8_fb, &r8_bg);
    {
        int phase = (int)(sea.t * (glow_w > 0.55f ? 13.0f : moon_w > 0.55f ? 7.0f : 10.0f));
        int amp = sea.kv[SEA_K_WAVES] >= 25 ? 2 : sea.kv[SEA_K_WAVES] >= 8 ? 1 : 0;
        if (sea.kv[SEA_K_WIND] >= 70 && amp < 2)
            amp++;
        if (glow_w > 0.55f && amp < 2)
            amp = 2;
        else if ((gold_w > 0.55f || moon_w > 0.55f) && amp > 1 && sea.kv[SEA_K_WAVES] < 75)
            amp = 1;
        sc_art_shear_mid(fb, bg, hy > 12 ? hy - 12 : 0, SEA_H, phase, amp, SEA_C_ART, phase & 1);
    }
    if (sea.night > 0.05f) {                          /* 밤하늘 별: SKY 레이어에만 (Moonlit에서 강조) */
        int32_t nstar = 64 + (int32_t)(32.0f * moon_w);
        for (i = 0; i < nstar; i++) {
            uint32_t h = sea_hash(i, 17, 3);
            float v = (float)(h >> 16 & 255u) * (1.0f / 256.0f);
            x = (int32_t)(h % SEA_W);
            y = (int32_t)((float)hy * 0.82f * v * v);
            if (y >= 0 && y < hy && sc_art_layer(bg[y * SEA_W + x], SEA_C_ART) == SC_L_SKY) {
                uint8_t sc = (uint8_t)(SEA_C_STAR + y * (SEA_NB - 1) / hy);
                fb[y * SEA_W + x] = sc;
                if (moon_w > 0.5f && i < 14 && ((tick >> 2) + i) % 5 != 0) {
                    if (x + 1 < SEA_W && sc_art_layer(bg[y * SEA_W + x + 1], SEA_C_ART) == SC_L_SKY)
                        fb[y * SEA_W + x + 1] = sc;
                    if (y + 1 < hy && sc_art_layer(bg[(y + 1) * SEA_W + x], SEA_C_ART) == SC_L_SKY)
                        fb[(y + 1) * SEA_W + x] = (uint8_t)(SEA_C_HALO + 1);
                }
            }
        }
    }
    if (sea.sun_e > -0.15f && sea.night <= 0.7f) {    /* 그림 속 ACC 해 둘레의 옅은 노을 후광 (SKY 픽셀에만) */
        int32_t cx = SC_ART_ACC_X[0], cy = SC_ART_ACC_Y[0];
        for (y = cy - 9; y <= cy + 9; y++)
            for (x = cx - 9; x <= cx + 9; x++) {
                int32_t dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
                if (x < 0 || x >= SEA_W || y < 0 || y >= hy || d2 > 81 ||
                    sc_art_layer(bg[y * SEA_W + x], SEA_C_ART) != SC_L_SKY)
                    continue;
                if (d2 <= 56 || sc_mott(x, y, 16 - (d2 - 56) / 2, sea.seed))
                    fb[y * SEA_W + x] = (uint8_t)(SEA_C_SUN + 5);
            }
    }
    if (twi_w > 0.1f) {                               /* Twilight: 수평선 위로 흐르는 저녁 안개 띠 (반투명 디더 2겹) */
        int32_t band;
        for (band = 0; band < 2; band++) {
            float spd = band == 0 ? 5.5f : -3.8f;
            int32_t y_mid = hy - 7 + band * 7;
            int32_t hh = 5 + band * 2;
            uint8_t mcol = band == 0 ? (uint8_t)(SEA_C_FOAM + 3) : (uint8_t)(SEA_C_CLOUD + (SEA_NB - 2) * 2);
            for (y = y_mid - hh; y <= y_mid + hh; y++) {
                float dy = fm_fabsf((float)(y - y_mid)) / (float)(hh + 1);
                if (y < 2 || y >= by - 4)
                    continue;
                for (x = 0; x < SEA_W; x++) {
                    int lay = sc_art_layer(bg[y * SEA_W + x], SEA_C_ART);
                    float n;
                    int32_t dens;
                    if (lay == SC_L_NEAR || lay == SC_L_ACC)
                        continue;
                    n = sc_noise2(((float)x + sea.t * spd) * 0.025f, (float)y * 0.18f + (float)band * 5.0f,
                                  140u + (uint32_t)band, sea.seed);
                    dens = (int32_t)((1.0f - dy) * twi_w * (n - 0.25f) * 16.0f);
                    if (dens > 0 && sc_mott(x, y, dens > 11 ? 11 : dens, sea.seed + 21u + (uint32_t)band))
                        fb[y * SEA_W + x] = mcol;
                }
            }
        }
    }
    if (sea.moon_up > 0.0f)
        sea.moon_seen = sea_draw_moon(&sea.mn, sea.moon_x, sea.moon_y, hy);
    if (gold_w > 0.08f) {                             /* Golden: 갈매기 3마리 하늘 활발히 선회 */
        for (i = 0; i < 3; i++) {
            float cyc = sea.t * (0.048f + 0.009f * (float)i) + (float)i * 0.31f + (float)(sea.seed & 15u) * 0.05f;
            float u = cyc - fm_floorf(cyc);
            int dir = (i & 1) ? -1 : 1;
            float bx = dir > 0 ? (-12.0f + 264.0f * u) : (252.0f - 264.0f * u);
            float by_g = 11.0f + (float)i * 9.5f + 4.5f * fm_sin_turns(u * 1.5f + (float)i * 0.37f);
            int fr = (int)(sea.t * (4.6f + 0.6f * (float)i) + (float)i) % 3;
            sea_draw_gull((int32_t)bx, (int32_t)by_g, fr, dir, gold_w);
        }
    }
    if (glow_w > 0.08f) {                             /* Glow: 갈매기 최소화 (먼 하늘 1마리만) */
        float cyc = sea.t * 0.028f + (float)(sea.seed & 15u) * 0.05f;
        float u = cyc - fm_floorf(cyc);
        float bx = -12.0f + 264.0f * u;
        float by_g = 12.0f + 3.0f * fm_sin_turns(u * 1.2f);
        int fr = (int)(sea.t * 3.4f) % 3;
        sea_draw_gull((int32_t)bx, (int32_t)by_g, fr, 1, glow_w);
    }
    if (twi_w > 0.08f) {                              /* Twilight: 갈매기 3마리 편대가 수평선 쪽으로 귀소 */
        static const int8_t HOX[3] = {0, -14, -26}, HOY[3] = {0, -4, 3};
        float cyc = sea.t * 0.032f + (float)(sea.seed & 7u) * 0.09f;
        float u = cyc - fm_floorf(cyc);
        int dir = sea.cape0 == 0 ? -1 : 1;
        float lead_x = dir > 0 ? (-18.0f + 276.0f * u) : (258.0f - 276.0f * u);
        float lead_y = 14.0f + (float)(hy - 26) * sc_smooth(u);
        for (i = 0; i < 3; i++) {
            float gx = lead_x + (float)(HOX[i] * dir);
            float gy = lead_y + (float)HOY[i] + 1.8f * fm_sin_turns(u * 1.5f + (float)i * 0.25f);
            int fr = (int)(sea.t * 3.6f + (float)i) % 3;
            sea_draw_gull((int32_t)gx, (int32_t)gy, fr, dir, twi_w);
        }
    }
    if (sea.fly > 0.0f && moon_w < 0.6f) {            /* 갈매기 호출 시 3마리 편대 횡단 (Moonlit 제외) */
        float u = 1.0f - sea.fly * (1.0f / SEA_FLY_S), bx = sea.fly_d > 0 ? -8.0f + 256.0f * u : 248.0f - 256.0f * u;
        static const int8_t GOX[3] = {0, -14, -24}, GOY[3] = {0, -5, 4};
        float vis = 1.0f - moon_w;
        for (i = 0; i < 3; i++) {
            float gx = bx + (float)(GOX[i] * (int)sea.fly_d);
            float gy = sea.fly_y + (float)GOY[i] + 2.5f * fm_sin_turns(u * 1.5f + (float)i * 0.25f);
            int fr = (int)(sea.fly * 4.8f + (float)i) % 3;
            sea_draw_gull((int32_t)gx, (int32_t)gy, fr, (int)sea.fly_d, vis);
        }
    }
    if (sea.light > 0.02f) {                          /* 주홍 해/달 아래 선명하게 일렁이는 수평 빛길 */
        float pw_mul = 1.0f + 0.68f * glow_w + 0.28f * moon_w;
        float on_thr = 0.42f - 0.18f * sea.light - 0.14f * glow_w - 0.08f * moon_w;
        for (y = hy + 1; y < by; y++) {
            float d = (float)(y - hy) / (float)(by - hy), on = sc_noise2((float)y * 0.65f, sea.t * 0.45f, 130, sea.seed),
                  sway = (2.0f + 5.0f * d) * (1.0f + 0.25f * glow_w - 0.3f * moon_w) * fm_sin_turns(sea.t * 0.45f + d * 2.4f),
                  lx = sea.lx + sway,
                  w = (4.0f + 24.0f * d) * pw_mul * (0.45f + 0.55f * on) * (1.0f - 0.25f * sc_smooth(sea.night * 2.0f - 0.5f));
            uint8_t c = (uint8_t)(SEA_C_PATH + (int32_t)(d * 7.99f));
            if (on < on_thr)
                continue;
            for (x = (int32_t)(lx - w); x <= (int32_t)(lx + w); x++) {
                float e = 1.0f - fm_fabsf((float)x - lx) / (w + 0.5f);
                if (x < 0 || x >= SEA_W || !sea_wet(bg[y * SEA_W + x]) ||
                    sc_noise2((float)x * 0.25f, (float)y * 0.8f + sea.t * 0.7f, 131, sea.seed) >
                        e * (0.45f + 0.95f * sea.light + 0.25f * glow_w + 0.15f * moon_w))
                    continue;
                fb[y * SEA_W + x] = (e > (0.68f - 0.14f * glow_w) && ((y + (int32_t)(sea.t * 8.0f)) & 3) == 0)
                                        ? (uint8_t)(SEA_C_GLINT + 1)
                                        : c;
            }
        }
    }
    {
        float sw_th = 0.68f * gold_w + 0.58f * moon_w + (1.0f + 0.55f * glow_w) * rest;
        float sw_tone = 0.72f * gold_w + 0.62f * moon_w + (1.0f + 0.35f * glow_w) * rest;
        int32_t foam_mott = glow_w > 0.5f ? 13 : (gold_w > 0.5f || moon_w > 0.5f) ? 6 : 10;
        for (i = 0; i < SEA_NSWELL; i++) {            /* 수평 너울 띠 (Glow 강조, Golden/Moonlit 잔잔) */
            float ph = sea.t * (1.0f / (glow_w > 0.5f ? 7.8f : 9.5f)) + (float)i / (float)SEA_NSWELL, u = ph - fm_floorf(ph), yy, tone, th;
            int32_t gen = (int32_t)fm_floorf(ph), k;
            uint32_t hg = sea_hash(i, gen, 7);
            if (glow_w < 0.5f && hg % 6u == 0u)
                continue;
            u = (u - (float)(hg >> 24) * (0.25f / 256.0f)) / (1.0f - (float)(hg >> 24) * (0.25f / 256.0f));
            if (u <= 0.0f)
                continue;
            yy = (float)hy + (float)(by - hy) * u * u;
            tone = (0.18f + 0.38f * u) * sw_tone * sc_smooth(u * 5.0f) * sc_smooth((1.0f - u) * 7.0f) * (1.0f / SEA_WMAX);
            th = (0.85f + 1.55f * u) * sw_th;
            for (k = 0; k < 3; k++) {
                uint32_t h = sea_hash(i, gen, k);
                float len = (18.0f + 68.0f * u) * (0.45f + 0.55f * (float)(h >> 24) * (1.0f / 256.0f)),
                      x0 = (float)(h % 300u) - 30.0f - len * 0.5f;
                for (x = (int32_t)x0; x < (int32_t)(x0 + len); x++) {
                    float uu = ((float)x - x0) / len, w = th * fm_sqrtf(fm_maxf(0.0f, fm_sin_turns(uu * 0.5f))),
                          yc = yy + (0.5f + 2.4f * u) * fm_sin_turns((float)x * 0.012f + (float)i * 0.37f + (float)gen * 0.21f);
                    int32_t ytop;
                    if (x < 0 || x >= SEA_W)
                        continue;
                    ytop = (int32_t)(yc - w);
                    for (y = (int32_t)(yc - w - 0.5f); y <= (int32_t)(yc + w + 0.5f); y++)
                        if (y > hy && y < by && sea_wet(bg[y * SEA_W + x])) {
                            if (u > 0.22f && y == ytop && sc_mott(x, y, foam_mott, sea.seed))
                                fb[y * SEA_W + x] = (uint8_t)(SEA_C_FOAM + (u < 0.55f ? 2 : 1));
                            else
                                fb[y * SEA_W + x] = sc_ink_art(fb[y * SEA_W + x],
                                    tone * fm_clampf(w + 0.5f - fm_fabsf((float)y + 0.5f - yc), 0.0f, 1.0f) * 0.72f,
                                    x, y, SEA_C_ART, sea.seed);
                        }
                }
            }
        }
    }
    if (sea.brk_u >= 0.0f) {                          /* 쇄파: Glow에서 굵고 거품 풍부, Golden/Moonlit에서 잔잔 */
        float brk_mul = 0.75f * gold_w + 0.65f * moon_w + (1.0f + 0.45f * glow_w) * rest;
        float u = sea.brk_u, d = 0.35f + 0.65f * u, yb = (float)hy + (float)(by - hy) * d * d,
              in = sc_smooth(u * 4.0f),
              w = (30.0f + 70.0f * u) * (0.5f + sea.brk_st) * in * (0.85f + 0.25f * glow_w) + 0.5f,
              hgt = (1.0f + 5.0f * sea.brk_st * u) * in * brk_mul;
        for (x = (int32_t)(sea.brk_x - w); x <= (int32_t)(sea.brk_x + w); x++) {
            float e = ((float)x - sea.brk_x) / w, yt, ct;
            if (x < 0 || x >= SEA_W)
                continue;
            e = 1.0f - e * e;
            yt = yb - hgt * e - (0.5f + 1.5f * u) * fm_sin_turns((float)x * 0.021f + sea.brk_st * 3.0f);
            ct = (0.5f + 1.1f * u * e) * brk_mul * (sc_noise2((float)x * 0.12f, sea.brk_st * 9.0f, 134, sea.seed) < 0.3f ? 0.3f : 1.0f);
            for (y = (int32_t)(yt - ct); y <= (int32_t)yb + 1 && y < by; y++) {
                uint8_t *p = fb + y * SEA_W + x;
                float dc = fm_fabsf((float)y + 0.5f - yt);
                if (!sea_wet(bg[y * SEA_W + x]))
                    continue;
                if (dc < ct)
                    *p = sc_ink_art(*p, (0.3f + 0.45f * u * e) * in * 0.45f * brk_mul, x, y, SEA_C_ART, sea.seed);
                else if ((float)y > yt)
                    *p = sc_ink_art(*p, (0.1f + 0.1f * u) * e * in * 0.45f * brk_mul, x, y, SEA_C_ART, sea.seed);
                else if (u > (0.6f - 0.15f * glow_w) && e > 0.25f &&
                         sc_noise2((float)x * 0.5f, sea.t * 2.0f, 132, sea.seed) > (0.45f - 0.18f * glow_w))
                    *p = (uint8_t)(SEA_C_FOAM + (u < 0.8f));
            }
        }
    }
    if (gold_w > 0.12f || twi_w > 0.12f) {            /* 돛단배: Golden 활발히 왕복, Twilight 정박, 사라질 때 아래로 */
        int dock = twi_w > gold_w;
        float boat_w = dock ? twi_w : gold_w;
        int boat_flip;
        float bx_f, bob;
        int boat_dy, boat_x, boat_y, boat_fr, wake_n;
        if (!dock) {
            float u = sea.t * (4.2f / 320.0f);
            float p = u - fm_floorf(u);
            boat_flip = p >= 0.5f;
            bx_f = boat_flip ? (184.0f - (p - 0.5f) * 336.0f) : (16.0f + p * 336.0f);
            bob = fm_sin_turns(sea.t * 0.30f + bx_f * 0.015f) + 0.55f * sea.surge * fm_sin_turns(sea.t * 0.75f);
            wake_n = 4;
        } else {
            boat_flip = 1;
            bx_f = 166.0f + 5.0f * fm_sin_turns(sea.t * 0.025f);
            bob = 0.65f * fm_sin_turns(sea.t * 0.20f) + 0.35f * sea.surge * fm_sin_turns(sea.t * 0.55f);
            wake_n = 2;
        }
        boat_dy = (int)(fm_clampf(bob, -1.0f, 1.0f) * 2.0f + (bob >= 0.0f ? 0.5f : -0.5f));
        boat_x = (int)bx_f;
        boat_y = (dock ? 75 : 72) + boat_dy + (int)((1.0f - boat_w) * 8.0f);
        boat_fr = boat_dy > 0 ? 2 : boat_dy < 0 ? 0 : 1;
        sc_spr_draw(SC_SPR_SEA_BOAT, boat_fr, boat_x, boat_y, SEA_C_SPR, boat_flip, SC_L_MID, SEA_C_ART);
        {                                             /* 뱃머리 아래 작은 잔물결 */
            int wx = boat_flip ? (boat_x + 2) : (boat_x + 20);
            int wy = boat_y + 16;
            int k;
            if (wy >= hy && wy < by) {
                for (k = 0; k < wake_n; k++) {
                    int px = wx + (boat_flip ? -k : k);
                    if ((unsigned)px < (unsigned)SEA_W && sea_wet(bg[wy * SEA_W + px]))
                        fb[wy * SEA_W + px] = (uint8_t)(SEA_C_FOAM + (k > 1 ? 2 : 1));
                }
            }
        }
    }
    for (i = 0; i < SEA_NG; i++) {                    /* glints: Glow에서 활발한 주홍 윤슬 강조 */
        sea_glint_t *g = &sea_g[i];
        float a;
        int32_t n, k;
        if (g->life <= 0.0f)
            continue;
        a = fm_sin_turns(g->age / g->life * 0.5f);
        x = (int32_t)g->x;
        y = (int32_t)g->y;
        n = (int32_t)(a * (1.0f + (2.5f + 1.4f * glow_w) * (float)(y - hy) / (float)(by - hy)) + 0.5f);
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
                fb[y * SEA_W + x] = sc_ink_art(fb[y * SEA_W + x], 0.12f, x, y, SEA_C_ART, sea.seed);
            if (ye < yr && ye < SEA_H && sc_noise2((float)x * 0.15f, sea.t * 0.2f, 133, sea.seed) > 0.3f)
                fb[ye * SEA_W + x] = sc_ink_art(fb[ye * SEA_W + x], 0.24f, x, ye, SEA_C_ART, sea.seed);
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
        sc_blot_art(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.36f, b->amt * (1.0f - k) * (1.0f - k),
                    b->salt, SEA_C_ART, sea.seed);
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
    int i, glow = sc_mood_base(sea.kv[SEA_K_MOOD], SEA_NMOOD) == 2;
    for (i = 0; i < SEA_NG; i++)
        if (sea_g[i].life > 0.0f && (sea_g[i].age += dt) >= sea_g[i].life)
            sea_g[i].life = 0.0f;
    sea.glint_next -= dt * (0.3f + 2.2f * sea.light) * (0.4f + 0.012f * (float)sea.kv[SEA_K_ACT]) *
                      (1.0f - 0.005f * (float)sea.kv[SEA_K_CLOUDS]) * (glow ? 1.45f : 1.0f);
    if (sea.glint_next > 0.0f || sea.light < 0.05f)
        return;
    sea.glint_next = 0.2f + 0.8f * sc_frand();
    for (i = 0; i < SEA_NG; i++)
        if (sea_g[i].life <= 0.0f) {
            float d = 0.15f + 0.85f * sc_frand();
            sea_g[i].y = (float)sea.hy + (float)(sea.by - sea.hy) * d;
            sea_g[i].x = sea.lx + (sc_frand() - 0.5f) * 2.0f * (2.0f + (glow ? 38.0f : 28.0f) * d);
            sea_g[i].age = 0.0f;
            sea_g[i].life = 0.5f + 0.7f * sc_frand();
            if (sc_frand() < (glow ? 0.18f : 0.25f)) { /* (one in four heard: the light glitters more than it sings) */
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
    sea_glints(dt);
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
    sc_pic_step(&sea.pic, sc_mood_base(sea.kv[SEA_K_MOOD], SEA_NMOOD), dt);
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
    sc_pic_at(&sea.pic, m);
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
    cd_change_mode(m == 0);
    cd_tune(SEA_SCALE, 0.0f);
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
        cd_change_mode(m == 0);
        cd_tune(SEA_SCALE, 0.0f);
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
