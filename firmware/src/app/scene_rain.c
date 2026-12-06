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
#define RN_SCALE SC_YO                                 /* fixed per scene: mood changes hold the scene's key and scale */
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
    RN_C_ART = 180,    /* SC_ART_NC (48): 180..227, damchae background */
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

/* the light through the day under the rain: keyframes, mixed. A pale grey wash over the paper by day, a grey-violet
 * at dusk; indigo ink over it at night, not a black */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink;                    /* the paper; the wash overhead, at the horizon; the ink */
    uint8_t top_amt, hor_amt, night;                  /* how much wash overhead, at the horizon; the night (0..255) */
} rn_key_t;
static const rn_key_t RN_KEYS[] = {
    {0.00f, 0xE4E0D6u, 0x5A6478u, 0xC8C4BCu, 0x2A3240u, 140, 80, 150},
    {0.10f, 0xE8E4DAu, 0x8A9098u, 0xD4D0C8u, 0x2C3238u, 90, 50, 0},
    {0.25f, 0xEDE8DEu, 0x9AA0A6u, 0xDCD8D0u, 0x2C3238u, 70, 40, 0},
    {0.42f, 0xE4E0D6u, 0x8A9098u, 0xD0CCC4u, 0x2A3240u, 80, 45, 0},
    {0.52f, 0xD8D0C8u, 0x6A7080u, 0xB0A8ACu, 0x2A3240u, 140, 90, 60},
    {0.60f, 0xD0CCC8u, 0x4A5468u, 0x9A8E9Eu, 0x242C40u, 200, 170, 200},
    {0.75f, 0xC8C6C8u, 0x2A3448u, 0x5C6C84u, 0x1E2638u, 220, 200, 255},
    {0.92f, 0xD0D0D2u, 0x3A4458u, 0x7A8494u, 0x242C40u, 200, 160, 200},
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
    sc_pic_t pic;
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

static void rn_palette(void)
{
    const rn_key_t *a = &RN_KEYS[RN_NKEY - 1], *b = &RN_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, ng, mist;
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
    mist = rn.kv ? (float)rn.kv[RN_K_MIST] * 0.01f : 0.5f;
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
    {
        /* FAR stays three ridges (k 12..15, 16..18, 19..21). Natural keeps the mist wash.
         * Named hours are absolute: hanji morning, ash-blue day, grey-violet dusk, ink-navy night
         * whose vermilion lamp stays on the ACC layer. */
        typedef struct {
            sc_bank_t b;
            float f0, f1, f2;
            uint32_t near_c;
        } rn_art_t;
        static const rn_art_t RN_ART[4] = {
            { { 0xE6E8DEu, 0xC5D4C8u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
                {0.22f, 0.16f, 0.12f, 0.08f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f} },
              0.10f, 0.18f, 0.26f, 0xEDE8DEu },
            { { 0xB8BEC4u, 0x9AA6B0u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
                {0.28f, 0.22f, 0.16f, 0.10f, 0.0f}, {0.14f, 0.12f, 0.08f, 0.04f, 0.0f} },
              0.16f, 0.22f, 0.30f, 0xC5CDD4u },
            { { 0x9A8E9Eu, 0xA8A4ACu, 0x242C40u, 0xE0703Cu, 0x242C40u,
                {0.24f, 0.18f, 0.14f, 0.10f, 0.08f}, {0.46f, 0.40f, 0.32f, 0.20f, 0.0f} },
              0.14f, 0.20f, 0.26f, 0xC8C0C4u },
            { { 0x6E8098u, 0x5C6C84u, 0x1E2638u, 0xE0703Cu, 0x242C40u,
                {0.12f, 0.10f, 0.08f, 0.10f, 0.30f}, {0.58f, 0.52f, 0.46f, 0.34f, 0.0f} },
              0.08f, 0.12f, 0.16f, 0xE6CEBAu },
        };
        uint32_t mist_rgb = r8_mix(hor, paper, 0.45f * mist), ng_rgb = r8_mix(top, 0x1E2638u, 0.45f);
        float day_k = 1.0f - ng, ng_amt = 0.58f * ng, u;
        rn_art_t nat, na, nb, bo;
        int ia = (int)rn.pic.a, ib = (int)rn.pic.b;
        nat.b.wash = nat.b.far = mist_rgb;
        nat.b.night = ng_rgb;
        nat.b.acc_w = 0xE0703Cu;
        nat.b.acc_n = ng_rgb;
        nat.b.w[0] = (0.08f + 0.14f * mist + 0.06f * rn.rain) * day_k;
        nat.b.w[1] = 0.0f;
        nat.b.w[2] = (0.05f + 0.08f * mist) * day_k;
        nat.b.w[3] = 0.06f * mist * day_k;
        nat.b.w[4] = 0.0f;
        nat.b.n[0] = ng_amt;
        nat.b.n[1] = ng_amt;
        nat.b.n[2] = ng_amt * 0.82f;
        nat.b.n[3] = ng_amt * 0.45f;
        nat.b.n[4] = 0.0f;
        nat.f0 = (0.06f + 0.10f * mist) * day_k;
        nat.f1 = (0.10f + 0.14f * mist) * day_k;
        nat.f2 = (0.14f + 0.16f * mist) * day_k;
        nat.near_c = mist_rgb;
        na = ia >= 1 && ia <= 4 ? RN_ART[ia - 1] : nat;
        nb = ib >= 1 && ib <= 4 ? RN_ART[ib - 1] : nat;
        u = sc_pic_pu(&rn.pic);
        if (ia == ib || u >= 1.0f)
            bo = nb;
        else {
            sc_bank_lerp(&bo.b, &na.b, &nb.b, u);
            bo.f0 = na.f0 + (nb.f0 - na.f0) * u;
            bo.f1 = na.f1 + (nb.f1 - na.f1) * u;
            bo.f2 = na.f2 + (nb.f2 - na.f2) * u;
            bo.near_c = r8_mix(na.near_c, nb.near_c, u);
        }
        sc_art_pal_bank(3, RN_C_ART, SC_L_SKY, bo.b.wash, bo.b.w[0], bo.b.night, bo.b.n[0]);
        /* FAR 10색 3단 분할: k 12..15 앞 능선, 16..18 중간, 19..21 뒤 능선 */
        sc_art_pal_range(3, RN_C_ART, 12, 4, bo.b.far, bo.f0, bo.b.night, bo.b.n[1]);
        sc_art_pal_range(3, RN_C_ART, 16, 3, bo.b.far, bo.f1, bo.b.night, bo.b.n[1]);
        sc_art_pal_range(3, RN_C_ART, 19, 3, bo.b.far, bo.f2, bo.b.night, bo.b.n[1]);
        sc_art_pal_bank(3, RN_C_ART, SC_L_MID, bo.b.wash, bo.b.w[2], bo.b.night, bo.b.n[2]);
        sc_art_pal_bank(3, RN_C_ART, SC_L_NEAR, bo.near_c, bo.b.w[3], bo.b.night, bo.b.n[3]);
        sc_art_pal_bank(3, RN_C_ART, SC_L_ACC, bo.b.acc_w, bo.b.w[4], bo.b.acc_n, bo.b.n[4]);
    }
    r8_pal_commit(0xFFFFFFu, 0, 0);
    r8_pal_commit_range_ex(RN_C_ART + SC_ART_BANK0[SC_L_ACC], SC_ART_BANKN[SC_L_ACC], 0xFFFFFFu, 0, 0, 0);
}

/* the picture's own places, aligned to the damchae pavilion (lower-right, x~172, y~82) and pond */
SC_SMALL static void rn_place(void)
{
    uint32_t h = rn.seed * 2654435761u;
    int32_t x;
    rn.side = 1;
    rn.px = (int16_t)(110 + (int)(h >> 8 & 15u));
    rn.pw = (int16_t)(76 + (int)(h >> 14 & 15u));
    rn.py = (int16_t)(104 + (int)(h >> 19 & 3u));
    rn.vx = (int16_t)(172 + (int)(h >> 11 & 7u) - 3);
    rn.vy = (int16_t)(90 + (int)(h >> 15 & 3u) - 1);
    rn.ex0 = (int16_t)(rn.vx - 14);
    rn.ex1 = (int16_t)(rn.vx + 14);
    rn.ey = (int16_t)(rn.vy - 12);
    for (x = 0; x < RN_W; x++)
        rn.gtop[x] = (uint8_t)((float)rn.py - 3.0f - 2.0f * sc_noise2((float)x * 0.08f, 1.0f, 140, rn.seed));
}

SC_SMALL static void rn_background(void)
{
    sc_art_decode(3, r8_bg.px, RN_C_ART);
}

static void rn_ring_draw(const rn_ring_t *g, int m)   /* 큰 타원 동심원 파문 (무드별 강약 차별화) */
{
    float k = g->age / g->life;
    float rmax = m == 2 ? fm_minf(24.0f, fm_maxf(15.0f, g->r * 1.9f))
               : m == 1 ? fm_minf(14.0f, fm_maxf(8.0f, g->r * 1.15f))
                        : fm_minf(20.0f, fm_maxf(12.0f, g->r * 1.65f));
    float r = rmax * fm_sqrtf(k);
    int32_t j, n, ring, nring = m == 1 ? 2 : 3, tone0 = (int32_t)(k * 3.99f);
    static const float RMUL[3] = {1.0f, 0.64f, 0.34f};
    static const float RKMIN[3] = {0.0f, 0.24f, 0.52f};
    if (m != 1 && k < 0.28f) {                        /* 충격 직후 물방울 튀김 (Drizzle 억제, Shower 강조) */
        float su = k * (1.0f / 0.28f), sh = (m == 2 ? 6.5f : 4.5f) * fm_sin_turns(su * 0.5f);
        int32_t dx, dlim = m == 2 ? 2 : 1;
        for (dx = -dlim; dx <= dlim; dx++) {
            float adx = (float)(dx < 0 ? -dx : dx);
            int32_t sx = (int32_t)(g->x + (float)dx * (1.5f + (m == 2 ? 3.2f : 2.5f) * su));
            int32_t sy = (int32_t)(g->y - sh * (dx == 0 ? 1.0f : adx > 1.5f ? 0.45f : 0.72f));
            if (sx >= 0 && sx < RN_W && sy >= 0 && sy < RN_H &&
                sc_art_layer(r8_bg.px[sy * RN_W + sx], RN_C_ART) < SC_L_NEAR) {
                r8_fb.px[sy * RN_W + sx] = (uint8_t)(RN_C_RIP + (su > 0.6f ? 1 : 0));
                if (m == 2 && sy + 1 < RN_H && sc_art_layer(r8_bg.px[(sy + 1) * RN_W + sx], RN_C_ART) < SC_L_NEAR)
                    r8_fb.px[(sy + 1) * RN_W + sx] = (uint8_t)(RN_C_RIP + 1);
            }
        }
    }
    for (ring = 0; ring < nring; ring++) {
        float r2 = r * RMUL[ring];
        int32_t tone = tone0 + (ring > 0 && k < RKMIN[ring] + 0.14f ? 1 : 0);
        if (k < RKMIN[ring] || r2 <= 1.2f)
            continue;
        if (tone > 3)
            tone = 3;
        n = 8 + (int32_t)(r2 * 5.2f);
        for (j = 0; j < n; j++) {
            float a = (float)j / (float)n;
            int32_t x = (int32_t)(g->x + r2 * fm_sin_turns(a + 0.25f)), y = (int32_t)(g->y + r2 * 0.34f * fm_sin_turns(a));
            if (k > 0.8f && (float)(sc_hash(j, (int32_t)(g->x * 16.0f), ring, rn.seed) >> 24) < (k - 0.8f) * 1280.0f)
                continue;
            if (x >= 0 && x < RN_W && y >= 0 && y < RN_H && rn_in_pond(x, y) &&
                sc_art_layer(r8_bg.px[y * RN_W + x], RN_C_ART) == SC_L_MID)
                r8_fb.px[y * RN_W + x] = (uint8_t)(RN_C_RIP + tone);
        }
    }
}

static void rn_draw(void)
{
    int m = rn.kv ? sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) : 0;
    float w0 = sc_pic_w(&rn.pic, 0), w1 = sc_pic_w(&rn.pic, 1), w2 = sc_pic_w(&rn.pic, 2);
    float w3 = sc_pic_w(&rn.pic, 3), w4 = sc_pic_w(&rn.pic, 4), rest = w0 + w3 + w4;
    int32_t i, x, y, n = (int32_t)((float)RN_NSTREAK * rn.rain), nmax = (int32_t)((float)n * (1.0f + rn.veil));
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px, dc;
    r8_copy(&r8_fb, &r8_bg);
    if (rn.rain > 0.1f || (rn.kv && rn.kv[RN_K_WATER] > 0)) {
        int phase = (int)(rn.t * 10.0f);
        sc_art_shear_mid(fb, bg, rn.py > 8 ? rn.py - 8 : 0, RN_H, phase, 1, RN_C_ART, phase & 1);
    }
    {                                                 /* 산능선 사이를 좌->우로 흐르는 한지빛 반투명 산안개 구름 띠 (Night Rain OFF, Drizzle 3겹 강조, Shower 옅게) */
        static const int16_t MY0[3] = {28, 46, 64};
        static const int16_t MH[3] = {15, 16, 16};
        static const float MSPD[3] = {3.2f, 4.8f, 6.4f};
        static const int16_t MMAXK[3] = {19, 16, 12}; /* 각 겹이 가려지지 않고 통과하는 앞 능선 경계 */
        float mist = rn.kv ? (float)rn.kv[RN_K_MIST] * 0.01f : 0.5f;
        float mstr = (w1 * (0.72f + 0.52f * mist) + w2 * (0.14f + 0.22f * mist) +
                      w3 * (0.24f + 0.36f * mist) + w0 * (0.35f + 0.65f * mist)) * (1.0f - w4);
        float mcut = 0.34f * w1 + 0.54f * w2 + 0.44f * rest;
        int32_t b, tmax = (int32_t)(15.0f * w1 + 7.0f * w2 + 13.0f * rest + 0.5f);
        if (mstr > 0.02f)
        for (b = 0; b < 3; b++) {   /* Night Rain (w4) drives mstr to 0, so the bands stay off */
            float drift = rn.t * MSPD[b] * (1.0f - 0.15f * w1);
            uint8_t mcol = (uint8_t)(RN_C_SKY + 24 + b * 2);
            for (y = MY0[b]; y < MY0[b] + MH[b] && y < rn.py; y++) {
                float vy = (float)(y - MY0[b]) / (float)MH[b];
                float env = fm_sin_turns(vy * 0.5f);
                for (x = 0; x < RN_W; x++) {
                    uint8_t bc = bg[y * RN_W + x];
                    int lay = sc_art_layer(bc, RN_C_ART);
                    int kidx = (int)bc - (int)RN_C_ART;
                    float nv;
                    int32_t thr;
                    if (lay >= SC_L_MID || (lay == SC_L_FAR && kidx < MMAXK[b]))
                        continue;
                    nv = sc_noise2(((float)x - drift) * 0.028f + (float)b * 5.3f, (float)y * 0.14f + (float)b * 3.1f, 157, rn.seed);
                    if (nv < mcut)
                        continue;
                    thr = (int32_t)((nv - mcut) * 2.2f * env * mstr * 16.0f);
                    if (thr > tmax) thr = tmax;
                    if (thr > 0 && sc_mott(x, y, thr, rn.seed + (uint32_t)b))
                        fb[y * RN_W + x] = mcol;
                }
            }
        }
    }
    if (nmax > RN_NSTREAK)
        nmax = RN_NSTREAK;                            /* (never more streaks than the heaviest rain's) */
    if (rn.lamp > 0.02f) {                            /* 정자 등불 숨결 + 연못 수면 아래 크게 흔들리는 주홍 빛줄기 (Night Rain 글로우·빛줄기 확대) */
        int32_t grx = 9 + (int)(4.0f * w4 + 0.5f), gry = 8 + (int)(3.0f * w4 + 0.5f);
        float lx = (float)rn.vx + 0.5f, ly = (float)rn.vy - 8.0f,
              tq = fm_floorf(rn.t * 12.5f) * 0.08f,
              breath = (0.78f - 0.06f * w3) + (0.22f + 0.06f * w3) * (0.5f + 0.5f * fm_sin_turns(rn.t * 0.42f)),
              fl = breath * (0.86f + 0.14f * sc_noise2(tq * 3.0f, 0.0f, 150, rn.seed)),
              cdx = 0.22f + 0.04f * w4, cdy = 0.30f + 0.04f * w4,
              irx = 1.0f / (float)grx, iry = 1.0f / (float)gry;
        for (y = (int32_t)ly - gry; y <= (int32_t)ly + gry; y++)
            for (x = (int32_t)lx - grx; x <= (int32_t)lx + grx; x++) {
                float dx = ((float)x + 0.5f - lx) * irx, dy = ((float)y + 0.5f - ly) * iry, e = (dx * dx + dy * dy) / fl;
                int32_t lv = (int32_t)(e * 5.0f * 16.0f);
                int lay;
                if (e >= 1.0f || x < 0 || x >= RN_W || y < 0 || y >= RN_H)
                    continue;
                lv = (lv >> 4) + sc_mott(x, y, lv & 15, rn.seed);
                lay = sc_art_layer(bg[y * RN_W + x], RN_C_ART);
                if (lv < 1 && fm_fabsf(dx) < cdx && fm_fabsf(dy) < cdy)
                    fb[y * RN_W + x] = RN_C_LAMP;
                else if (lv < 6 && (lay == SC_L_NEAR || lay == SC_L_ACC || (w4 > 0.45f && lv < 4)))
                    fb[y * RN_W + x] = (uint8_t)(RN_C_LAMP + (lv < 1 ? 1 : lv > 5 ? 5 : lv));
            }
        for (y = rn.py + 1; y < RN_H; y++) {          /* 연못 아래 흔들리는 주홍 빛줄기 */
            float d = (float)(y - rn.py) / (float)(RN_H - rn.py),
                  sway = ((2.5f + 0.5f * w4) + (5.5f + 1.3f * w4) * d) * fm_sin_turns(rn.t * 0.50f + d * 2.2f),
                  cx = lx + sway,
                  w = ((2.5f + w4) + (9.0f + 2.5f * w4) * d) * breath,
                  on = sc_noise2((float)y * 0.7f, rn.t * 0.55f, 151, rn.seed);
            if (on < 0.32f - 0.12f * w4)
                continue;
            for (x = (int32_t)(cx - w); x <= (int32_t)(cx + w); x++)
                if (x >= 0 && x < RN_W && rn_in_pond(x, y) &&
                    sc_art_layer(bg[y * RN_W + x], RN_C_ART) == SC_L_MID &&
                    sc_noise2((float)x * 0.35f, (float)y + rn.t * 0.7f, 152, rn.seed) <
                        (0.82f + 0.08f * w4) - fm_fabsf((float)x - cx) / (w + 1.0f) * (0.58f - 0.12f * w4))
                    fb[y * RN_W + x] = (uint8_t)(RN_C_REFL + (int32_t)(d * 3.99f));
        }
    }
    for (i = 0; i < RN_NR; i++)                       /* the rings on the pond */
        if (rn_r[i].life > 0.0f)
            rn_ring_draw(&rn_r[i], m);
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
                if (w3 > 0.5f && x + 1 < RN_W)        /* Dusk Rain: 처마 낙수 강조 */
                    fb[(y + 1) * RN_W + x + 1] = dc;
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
    for (i = 0; i < nmax; i++) {                      /* 굵은 원근 빗줄기: Drizzle 가늘고 잔잔, Shower 2px 굵은 사선 강조 */
        uint32_t h = rn_hash(i, 7, 0);
        float far = (float)(h >> 24) * (1.0f / 256.0f),
              sp = (1.35f * w1 + 2.0f * w2 + 1.7f * rest) - 0.75f * far,
              ph = rn.t * sp + (float)(h & 1023u) * (1.0f / 1024.0f), u = ph - fm_floorf(ph);
        int thick = far < 0.52f * w2 + 0.28f * rest;
        int32_t gen = (int32_t)fm_floorf(ph), k,
                len = thick ? (int32_t)(12.0f + 2.0f * w2 + 0.5f) + (int32_t)(6.0f * rn.rain + (1.0f - far * 1.9f) * 2.0f)
                            : (int32_t)(5.0f - w1 + 0.5f) + (int32_t)((1.0f - far) * (w1 * (3.0f + 3.0f * rn.rain) +
                                                                                     (1.0f - w1) * (4.0f + 5.0f * rn.rain)));
        uint32_t hg = rn_hash(i, gen, 1);
        float y0 = -18.0f + u * (float)(RN_H + 18), x0 = (float)(hg % 300u) - 30.0f + rn.slant * y0;
        uint8_t c = (uint8_t)(RN_C_RAIN + (int32_t)(far * 3.99f));
        if ((float)i >= (float)n * (1.0f + rn.veil * fm_sin_turns((float)(hg % 300u) * (1.0f / 170.0f) -
                                                                  (rn.t - u / sp) * 0.07f)))
            continue;
        for (k = 0; k < len; k++) {
            int lay;
            x = (int32_t)(x0 + rn.slant * (float)k);
            y = (int32_t)y0 + k;
            if (x < 0 || x >= RN_W || y < 0 || y >= RN_H || (!thick && ((hg >> (k & 15)) & 3u) == 0))
                continue;
            lay = sc_art_layer(bg[y * RN_W + x], RN_C_ART);
            if (far > 0.66f && lay >= SC_L_NEAR)
                continue;
            if (far > 0.33f && y < rn.ey && lay >= SC_L_NEAR)
                continue;
            fb[y * RN_W + x] = c;
            if (thick && x + 1 < RN_W && (k > 0 && k < len - 1))
                fb[y * RN_W + x + 1] = (uint8_t)(RN_C_RAIN + 1);
        }
    }
    for (i = 0; i < RN_NBL; i++) {                    /* blots of ink: spreading, drying */
        const rn_blot_t *b = &rn.bl[i];
        float k;
        if (b->t < 0.0f)
            continue;
        k = b->t / b->life;
        sc_blot_art(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.36f, b->amt * (1.0f - k) * (1.0f - k),
                    b->salt, RN_C_ART, rn.seed);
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
    int i, m = rn.kv ? sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) : 0;
    for (i = 0; i < RN_NR; i++)
        if (rn_r[i].life > 0.0f && (rn_r[i].age += dt) >= rn_r[i].life)
            rn_r[i].life = 0.0f;
    rn.ring_acc += dt * (1.0f + 14.0f * rn.rain) * rn.rain * (0.4f + 0.012f * (float)rn.kv[RN_K_ACT]) *
                   (m == 2 ? 1.35f : 1.0f);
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
    if (rn.rain < 0.08f || (rn.drip_next -= dt * (((rn.kv && (sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) == 1 ||
                                                              sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) == 3)) ? 0.55f : 0.3f) + rn.rain)) > 0.0f)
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
    rn.slant = (float)rn.side * -0.08f + (0.1f + 0.35f * g) * (0.3f + 0.012f * (float)rn.kv[RN_K_WIND]) +
               (rn.kv && sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) == 2 ? 0.10f : 0.0f);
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
    if (rn.kv && sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD) == 3 && rn.lamp < 0.45f)
        rn.lamp = 0.45f;
    cd_step(dt_ms);
    rn_weather(dt);
    rn_rings(dt);
    rn_drips(dt);
    rn_bed();
    sc_tone(4, -0.5f + 1.4f * rn.rain);              /* (a shower: the bowed bass opens; the pad a little) */
    sc_tone(2, -0.2f + 0.6f * rn.rain);
    sc_pic_step(&rn.pic, sc_mood_base(rn.kv[RN_K_MOOD], RN_NMOOD), dt);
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
    sc_pic_at(&rn.pic, m);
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
    cd_change_mode(m == 0);
    cd_tune(RN_SCALE, 0.0f);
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
        cd_change_mode(m == 0);
        cd_tune(RN_SCALE, 0.0f);
        rn.hold = RN_MOOD_DAY[m];
        rn.knob_off = rn.knob_was - (float)rn.kv[RN_K_RAIN] * 0.01f;
        rn.knob_t = RN_MOOD_S;
        rn_palette();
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
            rn_palette();                             /* (팔레트만 갱신: 디코드 생략) */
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
