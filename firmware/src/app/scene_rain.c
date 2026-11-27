/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Mountain Rain: rain in the hills, painted in ink: ridges in mist
 * one behind another, pines on a rock, a pavilion by a pond, the rain falling across it all. Drops ringing out on the
 * pond, the eaves dripping, a big drop off the pines and a shower coming on become notes (the conductor picks them);
 * each heard, a blot of ink. At night a lamp burns in the pavilion, the one color. Included by ui.c.
 *
 *   the day     rn.day: 0 dawn, 0.25 noon, 0.5 dusk, 0.75 midnight (the host's dayat: the same); Natural goes round in
 *               30 minutes, a mood holds its own time (sc_glide)
 *   the rain    rn.rain 0..1: the Rain knob, heavier and lighter by turns over minutes (a shower now and then)
 *   the knobs   as the Sunset Sea's; its own two Rain and Mist (ui.c AMB_AT puts them on the Music page) */

enum { RN_K_MOOD, RN_K_ACT, RN_K_TONE, RN_K_SPACE, RN_K_NOTES, RN_K_DRONE, RN_K_WIND, RN_K_WATER, RN_K_WINDIS,
       RN_K_WATERIS, RN_K_ECHO, RN_K_WARMTH, RN_K_RAIN, RN_K_MIST, RN_K_PHRASE, RN_K_TIDE };
#define RN_NTONE 4
static const uint8_t RN_TONE_SLOT[RN_NTONE] = {FM_ENG_SLOT + FM_ES_ZITHER, ZN_DROP, ZN_BELL, FM_P_HARP};
static const char *const RN_TONE_NAME[RN_NTONE] = {"Zither", "Drop", "Bell", "Harp"};
static const int16_t RN_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, RN_NTONE - 1, 1, 0}, {0, 0, 0, 0},     /* Mood (Natural), Activity, Tone, Space */
    {0, 100, 1, 55}, {0, 100, 1, 30}, {0, 100, 1, 20}, {0, 100, 1, 25},       /* Notes, Drone, Wind, Water */
    {0, 3, 1, FM_AIR_BREEZE_SYNTH}, {0, FM_WATER_RAIN + 1, 1, FM_WATER_BROOK + 1}, {0, 100, 1, 40}, {0, 100, 1, 0},
                                                                              /* the wind's kind, the water's (off or
                                                                               * a bed: a brook down the hill), Echo,
                                                                               * Warmth */
    {0, 100, 1, 50}, {0, 100, 1, 50}, {0, 1, 1, 0}, {0, 100, 1, 50},          /* Rain, Mist, Phrase, Tide */
};
/* the moods: Natural (the day going round), then four that hold their time and their rain */
#define RN_NMOOD 5
static const char *const RN_MOOD_NAME[RN_NMOOD] = {"Natural", "Drizzle", "Shower", "Dusk Rain", "Night Rain"};
static const float RN_MOOD_DAY[RN_NMOOD] = {-1.0f, 0.30f, 0.36f, 0.54f, 0.74f};
static const int8_t RN_MOOD_SCALE[RN_NMOOD] = {-1, SC_YO, SC_MINYO, SC_MINYO, SC_MINYO};
static const sc_set_t RN_MOODS[RN_NMOOD][5] = {
    {{RN_K_ACT, 30}, {RN_K_NOTES, 55}, {RN_K_DRONE, 30}, {RN_K_RAIN, 50}, {RN_K_ECHO, 40}},
    {{RN_K_ACT, 25}, {RN_K_NOTES, 55}, {RN_K_DRONE, 25}, {RN_K_RAIN, 25}, {RN_K_ECHO, 45}},
    {{RN_K_ACT, 35}, {RN_K_NOTES, 60}, {RN_K_DRONE, 30}, {RN_K_RAIN, 90}, {RN_K_ECHO, 30}},
    {{RN_K_ACT, 25}, {RN_K_NOTES, 50}, {RN_K_DRONE, 40}, {RN_K_RAIN, 50}, {RN_K_ECHO, 50}},
    {{RN_K_ACT, 20}, {RN_K_NOTES, 45}, {RN_K_DRONE, 35}, {RN_K_RAIN, 40}, {RN_K_ECHO, 55}},
};

/* the palette's places (the open sky lowest) */
enum {
    RN_C_SKY = 0,      /* RN_NB bands (overhead .. the horizon) x 2: the paper under the clouds' wash, a fibre */
    RN_C_CLOUD = 32,   /* RN_NB x 2: rain clouds, a wash light and darker */
    RN_C_INK = 64,     /* RN_NI: the paper at the horizon .. the darkest ink: the hills, the rocks, the pavilion */
    RN_C_WATER = 128,  /* RN_NW: the same paper .. the pond's darkest */
    RN_C_RAIN = 160,   /* 4: the rain, near .. far */
    RN_C_RIP = 164,    /* 4: a ring on the pond, fresh .. fading */
    RN_C_LAMP = 168,   /* 6: the lamp, its flame .. its last light */
    RN_C_REFL = 174,   /* 4: the lamp on the pond */
};
#define RN_NB 16
#define RN_NI 64
#define RN_NW 32
#define RN_WMAX 0.62f                                 /* the pond's darkest, of the darkest ink */
#define RN_W 240
#define RN_H R8_VIEW_H
#define RN_DARK 80                                    /* the panel's dark curve (render8.c r8_dark), as every scene */
#define RN_NSTREAK 200                                /* rain streaks at the heaviest */
#define RN_NR 20                                      /* rings on the pond at once */
#define RN_ND 3                                       /* drops falling from the eaves at once */
#define RN_NBL 6                                      /* blots of ink at once */
#define RN_KLO 6                                      /* the drops' notes: white keys 6..14 (as the Sunset Sea's) */
#define RN_KN 9
#define RN_MOOD_S 5.0f                                /* a mood's Rain: s to come on */

/* the light through the day under the rain: keyframes, mixed. A grey wash over the paper by day, deeper at dusk;
 * indigo over it all at night */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink;                    /* the paper; the wash overhead, at the horizon; the ink */
    uint8_t top_amt, hor_amt, night;                  /* how much wash overhead, at the horizon; the night (0..255) */
} rn_key_t;
static const rn_key_t RN_KEYS[] = {
    {0.00f, 0xD8D4CCu, 0x4A5470u, 0xA8A4A8u, 0x1E2028u, 140, 80, 150},
    {0.10f, 0xE2DED4u, 0x7A808Eu, 0xC8C6C0u, 0x1C1E24u, 90, 50, 0},
    {0.25f, 0xE6E2D8u, 0x8A8E98u, 0xD6D2C8u, 0x1C1C22u, 70, 40, 0},
    {0.42f, 0xE2DCCEu, 0x868694u, 0xCFC6B8u, 0x1E1C22u, 80, 45, 0},
    {0.52f, 0xD6CCBEu, 0x4E5272u, 0x9A8C8Eu, 0x1A1A26u, 140, 90, 60},
    {0.60f, 0xC8C6C4u, 0x202A4Cu, 0x3E4668u, 0x0E1222u, 200, 170, 200},
    {0.75f, 0xC4C4C2u, 0x141C36u, 0x2A3252u, 0x080C18u, 220, 200, 255},
    {0.92f, 0xC8C6C2u, 0x1C2440u, 0x485070u, 0x0C1020u, 200, 160, 200},
};
#define RN_NKEY ((int)(sizeof RN_KEYS / sizeof RN_KEYS[0]))

typedef struct {
    float x, y, age, life, r;                         /* a ring: where, how old of its life (life 0: none), its reach */
} rn_ring_t;
static rn_ring_t rn_r[RN_NR] OM_POOL;
typedef struct {
    float x, y, r, amt, t, life;                      /* a blot: where, how far it spreads and its ink; t s old (< 0: none) */
    uint32_t salt;
} rn_blot_t;
typedef struct {
    float x, y, vy, to;                               /* a drop off the eaves: where, falling, the row it lands on
                                                       * (vy < 0: none) */
} rn_drip_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t;                               /* the time of day; a mood's (< 0: Natural); the clock, seconds */
    sc_clock_t clk;
    sc_glide_t glide;
    float night, rain, slant, lamp;                   /* the night (0..1); the rain now (0..1); its slant (px across a
                                                       * px down); the lamp lit (0..1) */
    float wander_was;                                 /* (the rain's wander last step: a shower comes as it rises) */
    float knob_was, knob_off, knob_t;                 /* the Rain last step; a mood's change of it still to come, s left */
    float veil;                                       /* how deep the rain's curtains (0..1: a shower's the deepest) */
    int16_t px, pw, py;                               /* the pond: its middle column, half its width, its far edge's row */
    int16_t side;                                     /* the pavilion's side (1 right, -1 left; the pines the other) */
    int16_t vx, vy;                                   /* the pavilion: its middle column, its floor's row */
    int16_t ex0, ex1, ey;                             /* its eaves' corners (columns), their row */
    uint8_t gtop[RN_W];                               /* the near ground's top row in each column (the pond cut out
                                                       * of it below py) */
    float ring_acc, drip_next, big_next, swell_gap, swell_want;   /* (swell_gap: s before another shower's swell may
                                                                  * come; swell_want: s left to ask for one) */
    int16_t mist_drawn;                               /* the Mist the hills were last drawn in (a mood changing it) */
    rn_drip_t dr[RN_ND];
    rn_blot_t bl[RN_NBL];
    int16_t bed_sent;                                 /* the rain bed's level last sent */
    uint32_t rings, heard, drips, drops, showers, swells, keys;   /* (counted, for the tests) */
} rn;

/* ---------------------------------------------------------------- picture --- */
static uint32_t rn_hash(int32_t a, int32_t b, int32_t c) { return sc_hash(a, b, c, rn.seed); }
#define RN_PRY 22.0f                                  /* the pond's half-height (seen aslant: an ellipse, its near
                                                       * part below the picture) */
static int rn_in_pond(int32_t x, int32_t y)
{
    float ex = ((float)x + 0.5f - (float)rn.px) / (float)rn.pw, ey = ((float)y + 0.5f - (float)rn.py - RN_PRY) / RN_PRY;
    return ex * ex + ey * ey < 1.0f;
}
static int rn_wet(uint8_t c) { return c >= RN_C_WATER && c < RN_C_WATER + RN_NW; }

static void rn_palette(void)
{
    const rn_key_t *a = &RN_KEYS[RN_NKEY - 1], *b = &RN_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, ng;
    uint32_t paper, top, hor, ink, lit, base, c, flame = 0xE0703Cu;
    int i, j;
    for (i = 0; i + 1 < RN_NKEY; i++)
        if (rn.day >= RN_KEYS[i].day && rn.day < RN_KEYS[i + 1].day) {
            a = &RN_KEYS[i];
            b = &RN_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (rn.day >= RN_KEYS[RN_NKEY - 1].day) {
        a = &RN_KEYS[RN_NKEY - 1];
        b = &RN_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((rn.day < da ? rn.day + 1.0f : rn.day) - da) / (db - da));
    paper = r8_mix(a->paper, b->paper, u);
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
#define RN_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = RN_LERP(top_amt);
    ha = RN_LERP(hor_amt);
    ng = RN_LERP(night);
#undef RN_LERP
    rn.night = ng;
    ta = fm_minf(1.0f, ta + 0.15f * rn.rain);         /* (a heavy rain darkens the sky) */
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);
    base = 0;
    for (i = 0; i < RN_NB; i++) {
        float v = (float)i / (float)(RN_NB - 1);
        c = r8_mix(paper, r8_mix(top, hor, v), ta + (ha - ta) * v);
        if (i == RN_NB - 1)
            base = c;
        r8_pal_set(RN_C_SKY + i * 2, c);
        r8_pal_set(RN_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.05f));
        r8_pal_set(RN_C_CLOUD + i * 2, r8_mix(c, ink, 0.1f + 0.06f * ng));
        r8_pal_set(RN_C_CLOUD + i * 2 + 1, r8_mix(c, ink, 0.2f + 0.08f * ng));
    }
    r8_pal_ramp(RN_C_INK, RN_NI, base, ink);
    r8_pal_ramp(RN_C_WATER, RN_NW, base, r8_mix(base, ink, RN_WMAX));
    for (j = 0; j < 4; j++) {                         /* the rain: grey ink by day, the paper's light by night */
        float f = (float)j / 3.0f;
        r8_pal_set(RN_C_RAIN + j, r8_mix(r8_mix(base, ink, 0.5f - 0.2f * f), r8_mix(base, lit, 0.42f - 0.14f * f), ng));
        r8_pal_set(RN_C_RIP + j, r8_mix(r8_mix(base, ink, 0.42f - 0.3f * f), r8_mix(base, lit, 0.4f - 0.28f * f), ng));   /* (its last near the water's own) */
    }
    for (j = 0; j < 6; j++) {                         /* the lamp: its flame, its glow falling off into the night */
        float f = (float)j / 5.0f;
        r8_pal_set(RN_C_LAMP + j, r8_mix(base, j == 0 ? r8_mix(flame, 0xFFE8C0u, 0.45f) : flame, rn.lamp * (0.95f - 0.75f * f)));
    }
    for (j = 0; j < 4; j++)
        r8_pal_set(RN_C_REFL + j, r8_mix(base, flame, rn.lamp * (0.55f - 0.12f * (float)j)));
    r8_pal_commit(0xFFFFFFu, 0, 0);
}

/* the picture's own places, from its seed: the pond, the pavilion's side and its place on the bank, the ground */
SC_SMALL static void rn_place(void)
{
    uint32_t h = rn.seed * 2654435761u;
    int32_t x;
    float rk = 18.0f + (float)(h >> 3 & 7u) * 1.4f;          /* (the pines' rock: how high over the bank) */
    rn.side = (h >> 27 & 1u) ? 1 : -1;
    rn.px = (int16_t)(104 + (int)(h >> 8 & 31u));
    rn.pw = (int16_t)(58 + (int)(h >> 14 & 15u));
    rn.py = (int16_t)(112 + (int)(h >> 19 & 3u));
    rn.vx = (int16_t)(rn.px + rn.side * (rn.pw * 3 / 4));   /* the pavilion at the pond's edge, over the water */
    rn.vx = (int16_t)(rn.vx < 22 ? 22 : rn.vx > RN_W - 22 ? RN_W - 22 : rn.vx);
    rn.vy = (int16_t)(rn.py + 5);
    for (x = 0; x < RN_W; x++) {
        float d = (float)(x - rn.px) * (float)rn.side, g = (float)rn.py - 3.0f;   /* d < 0: toward the pines */
        g -= 2.0f * sc_noise2((float)x * 0.08f, 1.0f, 140, rn.seed);
        if (d < -(float)rn.pw * 0.7f)                 /* the pines' rock rising off the bank */
            g -= rk * sc_smooth((-d - (float)rn.pw * 0.7f) * 0.05f) *
                 (0.75f + 0.25f * sc_noise2((float)x * 0.12f, 2.0f, 141, rn.seed));
        rn.gtop[x] = (uint8_t)g;
    }
}

/* the sky: the paper under a grey wash in bands, long low rain clouds */
SC_SMALL static void rn_sky(void)
{
    int32_t x, y, i, hy = 96;
    uint8_t *px = r8_bg.px;
    for (y = 0; y < RN_H; y++) {
        int32_t f = (y > hy ? hy : y) * (RN_NB - 1) * 16 / hy;
        for (x = 0; x < RN_W; x++) {
            int32_t b = (f >> 4) + sc_mott(x, y, f & 15, rn.seed);
            px[y * RN_W + x] = (uint8_t)(RN_C_SKY + (b > RN_NB - 1 ? RN_NB - 1 : b) * 2 + sc_fibre(x, y, rn.seed));
        }
    }
    for (i = 0; i < 7; i++) {                         /* the clouds: long washes, the brush wet, darker at the top */
        float cy = 4.0f + 40.0f * sc_frand(), len = 90.0f + 160.0f * sc_frand(), x0 = -60.0f + 300.0f * sc_frand() - len * 0.5f,
              th = 3.0f + 5.0f * sc_frand(), ph = sc_frand();
        for (x = (int32_t)x0; x < (int32_t)(x0 + len); x++) {
            float u = ((float)x - x0) / len, tp = fm_powf(fm_maxf(0.0f, fm_sin_turns(u * 0.5f)), 0.6f), t = th * tp,
                  yc = cy + 3.0f * fm_sin_turns(u * 0.6f + ph);
            if (x < 0 || x >= RN_W)
                continue;
            for (y = (int32_t)(yc - t - 1.0f); y <= (int32_t)(yc + t + 1.0f); y++) {
                float e = ((float)y + 0.5f - yc) / (t + 0.01f),
                      dn = (1.0f - e * e) * (0.4f + sc_noise2((float)x * 0.04f, (float)y * 0.3f, 142 + (uint32_t)i, rn.seed)) * tp;
                int32_t lv = (int32_t)(dn * (e < 0.0f ? 2.2f : 1.4f) * 16.0f), c;
                if (e * e >= 1.0f || y < 0 || y >= RN_H)
                    continue;
                lv = (lv >> 4) + sc_mott(x, y, lv & 15, rn.seed);
                c = px[y * RN_W + x];
                if (lv > 0 && c < RN_C_CLOUD)
                    px[y * RN_W + x] = (uint8_t)(RN_C_CLOUD + (c - RN_C_SKY) / 2 * 2 + (lv > 1));
            }
        }
    }
}

/* the hills: three ridges one behind another, each a wash dark at its brow fading down into a band of mist (Mist:
 * more of it, the far ridges paler); grain down the nearest (준), dots of trees along the two nearer brows (미점) */
SC_SMALL static void rn_hills(void)
{
    static const float BASE[3] = {50.0f, 68.0f, 86.0f}, AMP[3] = {26.0f, 20.0f, 13.0f}, D0[3] = {0.22f, 0.36f, 0.52f};
    float mist = rn.kv ? (float)rn.kv[RN_K_MIST] * 0.01f : 0.5f, top[RN_W];
    int32_t l, x, i;
    rn.mist_drawn = (int16_t)(rn.kv ? rn.kv[RN_K_MIST] : -1);
    for (l = 0; l < 3; l++) {
        float d0 = D0[l] * (1.0f - (0.55f - 0.2f * (float)l) * mist), sc = 1.0f / (55.0f - 12.0f * (float)l);
        int32_t bot = (int32_t)(BASE[l] + 20.0f - 10.0f * mist + 4.0f * (float)l);
        for (x = 0; x < RN_W; x++) {
            float r = 1.0f - fm_fabsf(2.0f * sc_noise2((float)x * sc, (float)l * 5.0f, 143, rn.seed) - 1.0f),
                  n = sc_noise2((float)x * sc * 3.0f, (float)l * 5.0f + 2.0f, 144, rn.seed);
            top[x] = BASE[l] - AMP[l] * (0.25f + 0.75f * r) + 4.0f * (n - 0.5f);
            sc_wash(x, top[x], bot, d0, 30.0f + 10.0f * (float)l, 0.45f, RN_C_INK, RN_NI, rn.seed);
        }
        if (l == 0)
            continue;
        for (i = 0; i < 70 + 40 * l; i++) {           /* trees on the brow, a dot each */
            float xx = sc_frand() * (float)RN_W, yy = top[(int32_t)xx] + 0.5f + 2.5f * sc_frand();
            sc_stroke(&r8_bg, xx - 1.1f, yy, xx + 1.1f, yy + 0.2f, 0.6f, 0.45f, d0 * 0.9f, 0.0f, RN_C_INK, RN_NI, rn.seed);
        }
        if (l < 2)
            continue;
        for (i = 0; i < 30; i++) {                    /* the nearest's grain: short strokes down its slopes */
            float xx = sc_frand() * (float)RN_W, y0 = top[(int32_t)xx] + 2.0f + 6.0f * sc_frand(), len = 2.5f + 3.5f * sc_frand();
            sc_stroke(&r8_bg, xx, y0, xx - 2.0f + 1.5f * sc_frand(), y0 + len, 0.55f, 0.3f, 0.16f, 0.5f, RN_C_INK, RN_NI, rn.seed);
        }
    }
}

/* the near ground: a wash from its brow, a dry brush down it, its brow pressed, grass; the pond cut out of it, its
 * water a light wash deeper near, a fine line at its far edge, a few lines across it */
SC_SMALL static void rn_ground(void)
{
    int32_t x, y, i;
    uint8_t *px = r8_bg.px;
    for (x = 0; x < RN_W; x++)
        sc_wash(x, (float)rn.gtop[x], RN_H + 10, 0.55f, (float)(RN_H - rn.gtop[x]) * 1.6f + 14.0f, 0.5f, RN_C_INK, RN_NI, rn.seed);
    for (i = 0; i < 18; i++) {                        /* a dry brush along the rock, slanting down */
        int32_t x0 = (int32_t)(sc_frand() * (float)RN_W);
        float y0 = (float)rn.gtop[x0] + 2.0f + 5.0f * sc_frand(), len = 5.0f + 9.0f * sc_frand(), sl = sc_frand() < 0.5f ? 1.0f : -1.0f;
        sc_stroke(&r8_bg, (float)x0, y0, (float)x0 + sl * len, y0 + len * 0.45f, 1.1f, 0.6f, 0.45f, 0.6f,
                  RN_C_INK, RN_NI, rn.seed);
    }
    for (x = 0; x < RN_W; x++) {
        float d = 0.6f + 0.25f * sc_noise2((float)x * 0.2f, 9.0f, 145, rn.seed);
        sc_ink(px + rn.gtop[x] * RN_W + x, x, rn.gtop[x], d, RN_C_INK, RN_NI, rn.seed);
    }
    for (y = rn.py; y < RN_H; y++) {                  /* the pond */
        float d = (float)(y - rn.py) / (float)(RN_H - rn.py);
        int32_t f = (int32_t)((0.6f + 2.4f * d) * 16.0f);
        for (x = 0; x < RN_W; x++)
            if (rn_in_pond(x, y))
                px[y * RN_W + x] = (uint8_t)(RN_C_WATER + (f >> 4) + sc_mott(x, y, f & 15, rn.seed) + sc_fibre(x, y, rn.seed));
    }
    for (x = 0; x < RN_W; x++)                        /* its edge: a pressed line where the bank meets it */
        for (y = rn.py; y < RN_H; y++)
            if (rn_in_pond(x, y)) {
                sc_ink(px + y * RN_W + x, x, y, 0.55f / RN_WMAX, RN_C_WATER, RN_NW, rn.seed);
                break;
            }
    for (i = 0; i < 14; i++) {                        /* lines across it, short far, longer near */
        float d = sc_frand(), yl = (float)rn.py + 3.0f + d * (float)(RN_H - rn.py - 4), len = 8.0f + 30.0f * d,
              x0 = (float)rn.px + (sc_frand() - 0.5f) * 2.0f * (float)rn.pw;
        for (x = (int32_t)(x0 - len * 0.5f); x < (int32_t)(x0 + len * 0.5f); x++)
            if (x >= 0 && x < RN_W && rn_in_pond(x, (int32_t)yl) && sc_noise2((float)x * 0.3f, (float)i, 146, rn.seed) > 0.25f)
                sc_ink(px + (int32_t)yl * RN_W + x, x, (int32_t)yl, (0.12f + 0.12f * d) / RN_WMAX, RN_C_WATER, RN_NW, rn.seed);
    }
    for (i = 0; i < 6; i++) {                         /* tufts of grass along the bank */
        int32_t x0 = (int32_t)(sc_frand() * (float)RN_W), k;
        float y0 = (float)rn.gtop[x0] + 1.0f;
        if (rn_in_pond(x0, (int32_t)y0 + 1) || fm_fabsf((float)(x0 - rn.vx)) < 16.0f)
            continue;
        for (k = 0; k < 4; k++)
            sc_stroke(&r8_bg, (float)x0, y0, (float)x0 + (sc_frand() - 0.5f) * 6.0f, y0 - 3.0f - 4.0f * sc_frand(), 0.5f, 0.3f,
                      0.7f, 0.2f, RN_C_INK, RN_NI, rn.seed);
    }
}

/* the pavilion (정자): a roof of dark ink, its ridge short, its eaves sweeping up at the corners; posts, a floor, a
 * railing. Its eaves' corners and their row kept for the drops */
SC_SMALL static void rn_pavilion(void)
{
    float cx = (float)rn.vx + 0.5f, fy = (float)rn.vy, ry = fy - 17.0f, hw = 15.0f, k;
    int32_t x, y;
    for (y = (int32_t)ry; y <= (int32_t)(ry + 6.0f); y++) {   /* the roof: wider down, its eaves curving up */
        float t = ((float)y - ry) / 6.0f, w = 5.0f + (hw - 5.0f) * fm_sqrtf(t);
        for (x = (int32_t)(cx - w - 1.0f); x <= (int32_t)(cx + w + 1.0f); x++) {
            float e = fm_fabsf((float)x + 0.5f - cx) / w;
            if (e > 1.0f || (float)y > ry + 6.0f - 2.2f * e * e * e * e)
                continue;
            sc_put(x, y, 0.72f + 0.2f * (1.0f - t), RN_C_INK, RN_NI, rn.seed);
        }
    }
    for (k = -1.0f; k <= 1.0f; k += 2.0f)             /* the corners: a flick up */
        sc_stroke(&r8_bg, cx + k * (hw - 2.0f), ry + 5.0f, cx + k * (hw + 1.5f), ry + 2.5f, 0.7f, 0.4f, 0.85f, 0.0f, RN_C_INK,
                  RN_NI, rn.seed);
    for (k = -1.0f; k <= 1.0f; k += 1.0f)             /* the posts */
        sc_stroke(&r8_bg, cx + k * 9.0f, ry + 6.5f, cx + k * 9.0f, fy, 0.6f, 0.6f, 0.7f, 0.1f, RN_C_INK, RN_NI, rn.seed);
    sc_stroke(&r8_bg, cx - 13.0f, fy, cx + 13.0f, fy, 0.8f, 0.8f, 0.8f, 0.1f, RN_C_INK, RN_NI, rn.seed);   /* the floor */
    sc_stroke(&r8_bg, cx - 10.0f, fy - 4.0f, cx + 10.0f, fy - 4.0f, 0.4f, 0.4f, 0.45f, 0.3f, RN_C_INK, RN_NI, rn.seed);
    sc_stroke(&r8_bg, cx - 1.0f, ry - 1.5f, cx + 1.0f, ry - 1.5f, 0.6f, 0.6f, 0.8f, 0.0f, RN_C_INK, RN_NI, rn.seed);
    rn.ex0 = (int16_t)(cx - hw - 1.0f);
    rn.ex1 = (int16_t)(cx + hw + 1.0f);
    rn.ey = (int16_t)(ry + 4.0f);
}

/* the pines on the rock across the pond from the pavilion, leaning out over the water */
SC_SMALL static void rn_pines(void)
{
    int32_t i, n = 2 + (int32_t)(sc_rnd() % 2u);
    for (i = 0; i < n; i++) {
        float x0 = rn.side > 0 ? 10.0f + 30.0f * sc_frand() + 8.0f * (float)i : 230.0f - 30.0f * sc_frand() - 8.0f * (float)i;
        sc_pine(x0, (float)rn.gtop[(int32_t)x0] + 1.5f, 24.0f + 12.0f * sc_frand(), (float)rn.side * (3.0f + 6.0f * sc_frand()),
                RN_C_INK, RN_NI, rn.seed);
    }
}

SC_SMALL static void rn_background(void)
{
    uint32_t keep = sc_rnd_state;
    sc_seed(rn.seed * 2246822519u + 5u);
    rn_sky();
    rn_hills();
    rn_ground();
    rn_pines();
    rn_pavilion();
    sc_rnd_state = keep;
}

/* ink over what is on the frame (sc_blot): the land's own, the pond's own */
static uint8_t rn_inked(uint8_t c, float d, int32_t x, int32_t y)
{
    uint8_t p = c;
    if (c >= RN_C_INK && c < RN_C_INK + RN_NI)
        sc_ink(&p, x, y, d, RN_C_INK, RN_NI, rn.seed);
    else if (rn_wet(c))
        sc_ink(&p, x, y, d * (1.0f / RN_WMAX), RN_C_WATER, RN_NW, rn.seed);
    return p;
}

static void rn_ring_draw(const rn_ring_t *g)          /* a ring spreading on the pond, seen aslant: two after a while */
{
    float k = g->age / g->life, r = g->r * fm_sqrtf(k), r2;
    int32_t j, n, tone = (int32_t)(k * 3.99f);
    for (r2 = r; r2 > 1.0f; r2 = r2 < r ? 0.0f : r * 0.55f) {
        n = 6 + (int32_t)(r2 * 5.0f);
        for (j = 0; j < n; j++) {
            float a = (float)j / (float)n;
            int32_t x = (int32_t)(g->x + r2 * fm_sin_turns(a + 0.25f)), y = (int32_t)(g->y + r2 * 0.32f * fm_sin_turns(a));
            if (k > 0.8f && (float)(sc_hash(j, (int32_t)(g->x * 16.0f), r2 < r, rn.seed) >> 24) < (k - 0.8f) * 1280.0f)
                continue;                             /* (dying: it breaks up, not out at once) */
            if (x >= 0 && x < RN_W && y >= 0 && y < RN_H && rn_wet(r8_bg.px[y * RN_W + x]))
                r8_fb.px[y * RN_W + x] = (uint8_t)(RN_C_RIP + tone);
        }
        if (k < 0.35f)
            break;
        if (k < 0.5f)
            tone = 3;                                 /* (the second ring comes up faint) */
    }
}

static void rn_draw(void)
{
    int32_t i, x, y, n = (int32_t)((float)RN_NSTREAK * rn.rain), nmax = (int32_t)((float)n * (1.0f + rn.veil));
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px, dc;
    r8_copy(&r8_fb, &r8_bg);
    if (nmax > RN_NSTREAK)
        nmax = RN_NSTREAK;                            /* (never more streaks than the heaviest rain's) */
    if (rn.lamp > 0.02f) {                            /* the lamp in the pavilion, its light on the pond */
        float lx = (float)rn.vx + 0.5f, ly = (float)rn.vy - 8.0f,
              fl = 0.85f + 0.15f * sc_noise2(rn.t * 3.0f, 0.0f, 150, rn.seed);
        for (y = (int32_t)ly - 6; y <= (int32_t)ly + 6; y++)
            for (x = (int32_t)lx - 7; x <= (int32_t)lx + 7; x++) {
                float dx = ((float)x + 0.5f - lx) / 7.0f, dy = ((float)y + 0.5f - ly) / 6.0f, e = (dx * dx + dy * dy) / fl;
                int32_t lv = (int32_t)(e * 5.0f * 16.0f);
                uint8_t c;
                if (e >= 1.0f || x < 0 || x >= RN_W || y < 0)
                    continue;
                lv = (lv >> 4) + sc_mott(x, y, lv & 15, rn.seed);
                c = bg[y * RN_W + x];
                if (lv < 1 && fm_fabsf(dx) < 0.2f && fm_fabsf(dy) < 0.3f)
                    fb[y * RN_W + x] = RN_C_LAMP;     /* the flame */
                else if (lv < 6 && (c < RN_C_INK + 40 || lv < 2))
                    fb[y * RN_W + x] = (uint8_t)(RN_C_LAMP + (lv < 1 ? 1 : lv > 5 ? 5 : lv));
            }
        for (y = rn.py + 1; y < RN_H; y++) {          /* its light on the water: broken strokes, wider near */
            float d = (float)(y - rn.py) / (float)(RN_H - rn.py), w = 1.5f + 6.0f * d,
                  on = sc_noise2((float)y * 0.8f, rn.t * 0.4f, 151, rn.seed);
            if (on < 0.45f)
                continue;
            for (x = (int32_t)(lx - w); x <= (int32_t)(lx + w); x++)
                if (x >= 0 && x < RN_W && rn_wet(bg[y * RN_W + x]) &&
                    sc_noise2((float)x * 0.4f, (float)y + rn.t * 0.6f, 152, rn.seed) < 0.7f - fm_fabsf((float)x - lx) / (w + 1.0f) * 0.6f)
                    fb[y * RN_W + x] = (uint8_t)(RN_C_REFL + (int32_t)(d * 3.99f));
        }
    }
    for (i = 0; i < RN_NR; i++)                       /* the rings on the pond */
        if (rn_r[i].life > 0.0f)
            rn_ring_draw(&rn_r[i]);
    dc = (uint8_t)(rn.night > 0.5f ? RN_C_RAIN : RN_C_INK + 50);   /* the eaves' drops: dark ink (night: the light) */
    for (i = 0; i < RN_ND; i++)                       /* the drops off the eaves */
        if (rn.dr[i].vy >= 0.0f) {
            x = (int32_t)rn.dr[i].x;
            y = (int32_t)rn.dr[i].y;
            if (x >= 0 && x < RN_W && y >= 1 && y + 2 < RN_H) {
                if (rn.dr[i].vy > 60.0f)
                    fb[(y - 1) * RN_W + x] = dc;      /* (longer as it falls faster) */
                fb[y * RN_W + x] = dc;
                fb[(y + 1) * RN_W + x] = dc;
                fb[(y + 2) * RN_W + x] = dc;
            }
        }
    /* shortcut: the next drop's corner is not known till it falls (the scene's random numbers, the note's place), so
     * one gathers at both for 0.3 s; a single bead needs the corner drawn ahead, which moves the notes */
    if (rn.rain >= 0.08f && rn.drip_next < 0.3f * (0.3f + rn.rain) && rn.ey >= 0 && rn.ey + 1 < RN_H)
        for (i = 0; i < 2; i++) {
            x = i ? rn.ex1 : rn.ex0;
            if (x >= 0 && x < RN_W)
                fb[rn.ey * RN_W + x] = fb[(rn.ey + 1) * RN_W + x] = dc;
        }
    for (i = 0; i < nmax; i++) {                      /* the rain: streaks falling, slanted with the wind, the brush
                                                       * dry along them; far ones paler, slower, shorter */
        uint32_t h = rn_hash(i, 7, 0);
        float far = (float)(h >> 24) * (1.0f / 256.0f), sp = 1.6f - 0.7f * far,
              ph = rn.t * sp + (float)(h & 1023u) * (1.0f / 1024.0f), u = ph - fm_floorf(ph);
        int32_t gen = (int32_t)fm_floorf(ph), k, len = 5 + (int32_t)((1.0f - far) * (3.0f + 5.0f * rn.rain));
        uint32_t hg = rn_hash(i, gen, 1);
        float y0 = -12.0f + u * (float)(RN_H + 12), x0 = (float)(hg % 300u) - 30.0f + rn.slant * y0;
        uint8_t c = (uint8_t)(RN_C_RAIN + (int32_t)(far * 3.99f));
        /* the rain in curtains: more streaks here, fewer there, a slow wave drifting across (as many in all); each
         * streak's lot cast as it starts down, so none comes or goes in the air */
        if ((float)i >= (float)n * (1.0f + rn.veil * fm_sin_turns((float)(hg % 300u) * (1.0f / 170.0f) -
                                                                  (rn.t - u / sp) * 0.07f)))
            continue;
        for (k = 0; k < len; k++) {
            x = (int32_t)(x0 + rn.slant * (float)k);
            y = (int32_t)y0 + k;
            if (x < 0 || x >= RN_W || y < 0 || y >= RN_H || ((hg >> (k & 15)) & 3u) == 0)
                continue;
            fb[y * RN_W + x] = c;
        }
    }
    for (i = 0; i < RN_NBL; i++) {                    /* blots of ink: spreading, drying */
        const rn_blot_t *b = &rn.bl[i];
        float k;
        if (b->t < 0.0f)
            continue;
        k = b->t / b->life;
        sc_blot(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.36f, b->amt * (1.0f - k) * (1.0f - k),
                b->salt, rn_inked);
    }
}

/* ------------------------------------------------------------------ world --- */
static void rn_blot(float x, float y, float r, float amt, float life)   /* (the oldest gives way) */
{
    int i, k = 0;
    rn_blot_t *b;
    for (i = 0; i < RN_NBL; i++) {
        if (rn.bl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (rn.bl[i].t > rn.bl[k].t)
            k = i;
    }
    b = &rn.bl[k];
    b->x = x;
    b->y = y;
    b->r = r;
    b->amt = amt;
    b->t = 0.0f;
    b->life = life;
    b->salt = rn_hash((int32_t)rn.rings, (int32_t)rn.drips, (int32_t)rn.keys);
}

static rn_ring_t *rn_ring(float x, float y, float r, float life)   /* a ring on the pond (none free: 0) */
{
    int i;
    for (i = 0; i < RN_NR; i++)
        if (rn_r[i].life <= 0.0f) {
            rn_r[i].x = x;
            rn_r[i].y = y;
            rn_r[i].r = r;
            rn_r[i].age = 0.0f;
            rn_r[i].life = life;
            return &rn_r[i];
        }
    return 0;
}
static void rn_pond_at(float u, float v, float *x, float *y)   /* a place on the pond: u -1..1 across, v 0 far .. 1 near */
{
    float yy = (float)rn.py + 3.0f + v * (float)(RN_H - rn.py - 4), ey = (yy - (float)rn.py - RN_PRY) / RN_PRY;
    *y = yy;
    *x = (float)rn.px + u * (float)rn.pw * 0.9f * fm_sqrtf(fm_maxf(0.0f, 1.0f - ey * ey));
}

/* the rain's drops on the pond: rings, more as it rains harder; a few heard (fewer the harder it rains: the conductor's
 * notes stay sparse under a downpour), a small blot where one is */
static void rn_rings(float dt)
{
    int i;
    for (i = 0; i < RN_NR; i++)
        if (rn_r[i].life > 0.0f && (rn_r[i].age += dt) >= rn_r[i].life)
            rn_r[i].life = 0.0f;
    rn.ring_acc += dt * (1.0f + 14.0f * rn.rain) * rn.rain * (0.4f + 0.012f * (float)rn.kv[RN_K_ACT]);
    while (rn.ring_acc >= 1.0f) {
        float x, y, v = sc_frand();
        rn_ring_t *g;
        rn.ring_acc -= 1.0f;
        rn_pond_at(sc_frand() * 2.0f - 1.0f, v, &x, &y);
        if (!(g = rn_ring(x, y, 4.0f + 7.0f * v, 1.0f + 0.8f * sc_frand()))) {
            rn.ring_acc = 0.0f;                       /* (the pond full of rings: these drops unseen) */
            break;
        }
        rn.rings++;
        if (sc_frand() < 0.08f + 0.3f * (1.0f - rn.rain) && cd_pluck(x * (1.0f / 240.0f), 0.3f + 0.5f * v, 1400)) {
            g->r *= 1.5f;
            g->life += 0.6f;
            rn_blot(x, y, 3.0f + 5.0f * v, 0.5f, 2.5f);
            rn.heard++;
        }
    }
}

/* the eaves: drops gather and fall from the pavilion's corners, more often as it rains harder (and for a while after);
 * one landing is a note on the accent track, a ring if it falls in the pond */
static void rn_drip_go(int k)
{
    int i;
    for (i = 0; i < RN_ND; i++)
        if (rn.dr[i].vy < 0.0f) {
            float x = (float)(k ? rn.ex1 : rn.ex0);
            int32_t xi = (int32_t)x;
            xi = xi < 0 ? 0 : xi >= RN_W ? RN_W - 1 : xi;
            rn.dr[i].x = x;
            rn.dr[i].y = (float)rn.ey;
            rn.dr[i].vy = 0.0f;
            rn.dr[i].to = rn_in_pond(xi, rn.vy + 3) ? (float)rn.vy + 3.0f : (float)rn.vy + 1.0f;
            return;
        }
}
static void rn_drips(float dt)
{
    int i;
    for (i = 0; i < RN_ND; i++) {
        rn_drip_t *d = &rn.dr[i];
        if (d->vy < 0.0f)
            continue;
        d->vy += 260.0f * dt;
        d->y += d->vy * dt;
        if (d->y < d->to)
            continue;
        d->vy = -1.0f;
        rn.drips++;
        if (rn_in_pond((int32_t)d->x, (int32_t)d->to + 1))
            rn_ring(d->x, d->to + 1.0f, 6.0f, 1.4f);
        if (cd_note(d->x * (1.0f / 240.0f), 0.35f + 0.3f * rn.rain, 1800, 3))
            rn_blot(d->x, d->to, 4.0f, 0.5f, 2.5f);
    }
    if (rn.rain < 0.08f || (rn.drip_next -= dt * (0.3f + rn.rain)) > 0.0f)
        return;
    rn.drip_next = 2.0f + 2.5f * sc_frand();
    rn_drip_go((int)(sc_rnd() & 1u));
}

/* the rain itself: the knob's, heavier and lighter by turns over minutes; a shower coming on (its rise) a swell, now
 * and then a big drop off the pines (a heavy note, a large ring, a large blot) */
static void rn_weather(float dt)
{
    float w = sc_noise2(rn.t * (1.0f / 80.0f), 3.0f, 153, rn.seed), knob = (float)rn.kv[RN_K_RAIN] * 0.01f,
          g = sc_noise2(rn.t * 0.15f, 4.0f, 154, rn.seed);
    float kn = knob;
    if (rn.knob_t > 0.0f) {                           /* (a mood's Rain comes on over a few seconds, not in a frame) */
        rn.knob_t -= dt;
        kn = knob + rn.knob_off * sc_smooth(rn.knob_t * (1.0f / RN_MOOD_S));
    }
    rn.knob_was = kn;
    rn.veil = 0.3f + 0.5f * sc_smooth((w - 0.5f) * 5.0f);
    rn.rain = kn * (0.55f + 0.45f * sc_smooth(w * 1.4f - 0.2f));
    rn.slant = (float)rn.side * -0.08f + (0.1f + 0.35f * g) * (0.3f + 0.012f * (float)rn.kv[RN_K_WIND]);
    if (w > 0.62f && rn.wander_was <= 0.62f && knob > 0.15f && rn.swell_gap <= 0.0f) {
        rn.swell_gap = 40.0f;                         /* (counted down, not from the clock: it folds every 22 h) */
        rn.showers++;
        rn.swell_want = 10.0f;
    }
    if (rn.swell_gap > 0.0f)
        rn.swell_gap -= dt;
    if (rn.swell_want > 0.0f) {                       /* (the conductor busy with the drops: asked again, a while) */
        rn.swell_want -= dt;
        if (cd_swell(0.5f, 0.4f + 0.5f * knob, 6000)) {
            rn.swell_want = 0.0f;
            rn.swells++;
        }
    }
    rn.wander_was = w;
    if ((rn.big_next -= dt * (0.4f + rn.rain)) <= 0.0f) {
        rn.big_next = 18.0f + 22.0f * sc_frand();
        if (rn.rain > 0.15f) {
            float x, y;
            rn_pond_at(-(float)rn.side * (0.5f + 0.4f * sc_frand()), 0.2f + 0.5f * sc_frand(), &x, &y);
            if (cd_heavy(x * (1.0f / 240.0f), 0.4f + 0.5f * rn.rain)) {
                rn_ring(x, y, 16.0f, 2.6f);
                rn_blot(x, y, 18.0f, 0.6f, 4.5f);
                rn.drops++;
            }
        }
    }
}

/* the rain's own sound (the rain bed), as heavy as the rain */
static void rn_bed(void)
{
    int lv = (int)(rn.rain * 70.0f);
    if (lv - rn.bed_sent > 1 || rn.bed_sent - lv > 1 || (lv == 0 && rn.bed_sent)) {
        fm_bed(FM_BED_RAIN, lv);
        rn.bed_sent = (int16_t)lv;
    }
}

static void rn_mix(void)
{
    fm_part_level(1, rn.kv[RN_K_NOTES]);
    fm_part_level(3, rn.kv[RN_K_NOTES]);
    fm_part_level(4, sc_bass_level(0, rn.kv[RN_K_NOTES]));
    fm_part_level(5, rn.kv[RN_K_NOTES]);
    cd_drone_level(rn.kv[RN_K_DRONE]);
    fm_bed(FM_BED_WIND, rn.kv[RN_K_WIND]);
    fm_bed(FM_BED_STREAM, rn.kv[RN_K_WATERIS] > 0 ? rn.kv[RN_K_WATER] : 0);
    if (rn.kv[RN_K_WATERIS] > 0)
        fm_bed_style(FM_BED_STREAM, rn.kv[RN_K_WATERIS] - 1);
}

static void rn_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    int i;
    rn.t = sc_clock(&rn.clk, dt);
    for (i = 0; i < RN_NBL; i++)
        if (rn.bl[i].t >= 0.0f && (rn.bl[i].t += dt) > rn.bl[i].life)
            rn.bl[i].t = -1.0f;
    if (rn.hold < 0.0f) {
        float was = rn.day;
        rn.day += dt * (1.0f / 1800.0f);
        rn.day -= fm_floorf(rn.day);
        sc_glide_at(&rn.glide, rn.hold);
        if (rn.day < was)
            cd_dawn();
    } else {
        rn.day = sc_glide(&rn.glide, rn.day, rn.hold, dt);
    }
    rn.lamp = sc_smooth((rn.night - 0.25f) * 3.0f);
    cd_step(dt_ms);
    cd_light(rn.day > 0.10f && rn.day < 0.48f ? SC_YO : SC_MINYO);
    rn_weather(dt);
    rn_rings(dt);
    rn_drips(dt);
    rn_bed();
    sc_tone(4, -0.5f + 1.4f * rn.rain);              /* (a shower: the bowed bass opens; the pad a little) */
    sc_tone(2, -0.2f + 0.6f * rn.rain);
    rn_palette();
}

/* the keys: a white one drops a ring on the pond at its place, a blot round it, and plays its note; a black one, a
 * drop off the eaves and a note of its own */
SC_SMALL static void rn_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};
    int b;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            if (sc_key_pic)
                rn_drip_go(b & 1);
            cd_note_key(RN_KLO + BK_W[b], pos, 0.45f, 1400, 1, 0u);
            rn.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            float u = (float)b / (float)(FM_NWHITE - 1), x, y;
            rn_pond_at(u * 2.0f - 1.0f, 0.3f + 0.5f * sc_frand(), &x, &y);
            if (sc_key_pic && rn_ring(x, y, 12.0f, 1.8f))
                rn_blot(x, y, 9.0f, 0.65f, 3.0f);
            cd_note_key(RN_KLO + b, x * (1.0f / 240.0f), 0.6f, 1400, 1, 0u);
            rn.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void rn_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = RN_KNOB[i][3];
}

SC_SMALL static void rn_clear(void)                   /* (the rings, the drops, the blots: none) */
{
    int i;
    for (i = 0; i < RN_NR; i++)
        rn_r[i].life = 0.0f;
    for (i = 0; i < RN_ND; i++)
        rn.dr[i].vy = -1.0f;
    for (i = 0; i < RN_NBL; i++)
        rn.bl[i].t = -1.0f;
}

SC_SMALL static void rn_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&rn, 0, sizeof rn);
    rn.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)
        if (RN_KNOB[i][1] > RN_KNOB[i][0] && (kv[i] < RN_KNOB[i][0] || kv[i] > RN_KNOB[i][1]))
            kv[i] = RN_KNOB[i][3];
    rn.seed = seed | 1u;
    rn_place();
    rn_clear();
    m = sc_mood_base(kv[RN_K_MOOD], RN_NMOOD);
    rn.hold = RN_MOOD_DAY[m];
    rn.day = rn.hold >= 0.0f ? rn.hold : 0.28f + 0.1f * (float)(seed % 100u) * 0.01f;   /* (Natural: a rainy midday) */
    sc_glide_at(&rn.glide, rn.hold);
    sc_seed(rn.seed * 2654435761u + 9u);
    r8_dark(RN_DARK);
    rn.wander_was = 1.0f;                             /* (no shower's swell the moment it starts) */
    rn.drip_next = 1.0f + 2.0f * sc_frand();
    rn.big_next = 8.0f + 8.0f * sc_frand();
    rn.bed_sent = -9;
    rn_weather(0.0f);
    rn.lamp = 0.0f;
    rn_palette();
    cd_init(seed);
    cd_activity((float)kv[RN_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[RN_K_ECHO] * 0.01f);
    cd_change_mode(1);
    if (m > 0)
        cd_tune(RN_MOOD_SCALE[m], 0.0f);
    cd_range(RN_KLO, RN_KN);
    fm_part_patch(1, RN_TONE_SLOT[kv[RN_K_TONE] % RN_NTONE]);   /* the drops on the pond */
    fm_part_patch(2, ZN_SOFT_PAD);                    /* the drone */
    fm_part_patch(3, FM_ENG_SLOT + FM_ES_WOOD);       /* the eaves' drops, a big drop's bowl (the accent track: wood) */
    fm_part_patch(4, FM_ENG_SLOT + FM_ES_STRINGS);    /* the bass, a shower's swell: bowed */
    fm_part_patch(5, ZN_DEEP_PAD);                    /* (MIDI in's alone) */
    fm_part_release(1, 2600);
    fm_part_release(2, 4000);
    fm_part_release(3, 1500);                         /* (the wood: short, the drops come often) */
    fm_part_release(4, 5000);
    fm_part_release(5, 4000);
    rn_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed_mod(FM_BED_RAIN, 30);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 10);
    fm_bed_style(FM_BED_WIND, kv[RN_K_WINDIS]);
    cd_melody(kv[RN_K_PHRASE] == 1);
    cd_arc_amount((float)kv[RN_K_TIDE] * 0.01f);
    cd_depth_send(kv[RN_K_WARMTH]);
}

SC_SMALL static void rn_leave(void)
{
    cd_stop();
    fm_bed(FM_BED_RAIN, 0);
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void rn_knob(int i, int32_t e)
{
    if (i == RN_K_MOOD) {
        int m = sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != RN_K_SPACE)
                rn_knob(j, 0);
        cd_tune(RN_MOOD_SCALE[m], 0.0f);
        rn.hold = RN_MOOD_DAY[m];
        rn.knob_off = rn.knob_was - (float)rn.kv[RN_K_RAIN] * 0.01f;
        rn.knob_t = RN_MOOD_S;
        if (rn.kv && rn.kv[RN_K_MIST] != rn.mist_drawn)
            rn_background();                          /* (the mood's own Mist: the hills again) */
        return;
    }
    if (i == RN_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || RN_KNOB[i][1] <= RN_KNOB[i][0])
        return;
    if (i == RN_K_WINDIS)
        sc_air_wrap(&rn.kv[i], e);
    else if (i == RN_K_TONE || i == RN_K_WATERIS || i == RN_K_PHRASE)
        sc_knob_wrap(&rn.kv[i], e, RN_KNOB[i][0], RN_KNOB[i][1]);
    else
        sc_knob_turn(&rn.kv[i], e, RN_KNOB[i][0], RN_KNOB[i][1], RN_KNOB[i][2]);
    switch (i) {
    case RN_K_ACT: cd_activity((float)rn.kv[RN_K_ACT] * 0.01f); break;
    case RN_K_TONE: fm_part_patch(1, RN_TONE_SLOT[rn.kv[RN_K_TONE] % RN_NTONE]); break;
    case RN_K_NOTES: case RN_K_DRONE: case RN_K_WIND: case RN_K_WATER: case RN_K_WATERIS: rn_mix(); break;
    case RN_K_WINDIS: fm_bed_style(FM_BED_WIND, rn.kv[RN_K_WINDIS]); break;
    case RN_K_ECHO: cd_echo_amount((float)rn.kv[RN_K_ECHO] * 0.01f); break;
    case RN_K_WARMTH: cd_depth_send(rn.kv[RN_K_WARMTH]); break;
    case RN_K_MIST:
        if (e)
            rn_background();                          /* (the hills drawn again in more mist or less) */
        break;
    case RN_K_PHRASE: cd_melody(rn.kv[RN_K_PHRASE] == 1); break;
    case RN_K_TIDE: cd_arc_amount((float)rn.kv[RN_K_TIDE] * 0.01f); break;
    case RN_K_RAIN:
        if (e)
            rn.knob_t = 0.0f;                         /* (turned by hand: at once) */
        break;
    default: break;                                   /* (Rain: the weather reads it each step) */
    }
}

SC_SMALL static void rn_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Rain", "Mist", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != RN_K_SPACE && RN_KNOB[i][1] <= RN_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case RN_K_MOOD: copy_str(val, RN_MOOD_NAME[sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD)], 11); break;
    case RN_K_TONE: copy_str(val, RN_TONE_NAME[rn.kv[RN_K_TONE] % RN_NTONE], 11); break;
    case RN_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case RN_K_WATERIS: copy_str(val, rn.kv[RN_K_WATERIS] ? SC_WATER_NAME[(rn.kv[RN_K_WATERIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case RN_K_WINDIS: copy_str(val, AIR[rn.kv[RN_K_WINDIS] & 3], 11); break;
    case RN_K_PHRASE: copy_str(val, PHRASE[rn.kv[RN_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)rn.kv[i], val); break;
    }
}

SC_SMALL static void rn_regrow(uint32_t seed)         /* a new picture (PLAY): the rain goes on */
{
    rn.seed = seed | 1u;
    rn_place();
    rn_clear();
    rn_background();
}

SC_SMALL static void rn_mood_kv(int m, int16_t *kv)
{
    rn_defaults(kv);
    m = sc_mood_base(m, RN_NMOOD);
    kv[RN_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, RN_MOODS[m], 5);
}
static const char *rn_mood_name(int m) { return RN_MOOD_NAME[sc_mood_base(m, RN_NMOOD)]; }

/* slot 0: the place ZEN-1's own scenes had (free since they went) */
static const scene_t SCENE_RAIN = {"Rain", 0, rn_defaults, rn_enter, rn_leave, rn_background, rn_step, rn_draw,
                                   rn_key, rn_knob, rn_knob_text, rn_regrow, 1, 0, RN_NMOOD, rn_mood_kv, rn_mood_name};
