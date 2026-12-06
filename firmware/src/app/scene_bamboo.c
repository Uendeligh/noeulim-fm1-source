/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* The scene's frame (the knob table, the keys, some small loops) is adapted from ZEN-1's scenes (GPL-3.0-only). */
/* NOEULIM's Bamboo Grove: a bamboo grove in the wind, in ink on grey silk, after the idea of Yi
 * Jeong's "Bamboo in the wind" (풍죽도) and the moving ink of a music video (nothing
 * of either copied but the idea). Three ranks of stalks fade into the mist at their feet; the near ones sway and bend
 * in the gusts and knock together; red maple leaves drift down and land; now and then a stroke of ink draws itself
 * across the silk and spatters at its end; at dusk cranes fly low over the mist, calling; in the snow mood it snows.
 * Each heard, a blot of ink. Included by ui.c.
 *
 *   the day     bb.day: 0 dawn, 0.25 noon, 0.5 dusk, 0.75 midnight (the host's dayat: the same); Natural goes round in
 *               30 minutes, a mood holds its own time (sc_glide) and its own season (bb.leafk, bb.snow, bb.crk)
 *   the knobs   as the Sunset Sea's; its own two Leaves and Gusts (ui.c AMB_AT puts them on the Music page) */

enum { BB_K_MOOD, BB_K_ACT, BB_K_TONE, BB_K_SPACE, BB_K_NOTES, BB_K_DRONE, BB_K_WIND, BB_K_WATER, BB_K_WINDIS,
       BB_K_WATERIS, BB_K_ECHO, BB_K_WARMTH, BB_K_LEAVES, BB_K_GUSTS, BB_K_PHRASE, BB_K_TIDE };
#define BB_NTONE 4
static const uint8_t BB_TONE_SLOT[BB_NTONE] = {ZN_DROP, FM_P_HARP, ZN_MALLET, ZN_BELL};
static const char *const BB_TONE_NAME[BB_NTONE] = {"Drop", "Harp", "Mallet", "Bell"};
static const int16_t BB_KNOB[SC_NKNOB][4] = {   /* lo, hi, step, default; Space is the reverb (P_REVERB) */
    {0, 4, 1, 0}, {0, 100, 1, 30}, {0, BB_NTONE - 1, 1, 0}, {0, 0, 0, 0},     /* Mood (Natural), Activity, Tone, Space */
    {0, 100, 1, 55}, {0, 100, 1, 32}, {0, 100, 1, 38}, {0, 100, 1, 12},       /* Notes, Drone, Wind, Water */
    {0, 3, 1, FM_AIR_BREEZE}, {0, FM_WATER_RAIN + 1, 1, FM_WATER_BROOK + 1}, {0, 100, 1, 45}, {0, 100, 1, 12},
                                                                              /* the wind's kind (the recorded breeze in
                                                                               * the leaves), the water's (a brook in the
                                                                               * grove), Echo, Warmth */
    {0, 100, 1, 50}, {0, 100, 1, 45}, {0, 1, 1, 0}, {0, 100, 1, 50},          /* Leaves, Gusts, Phrase, Tide */
};
/* the moods: Natural (the day going round, autumn), then four that hold their time and their season */
#define BB_NMOOD 5
static const char *const BB_MOOD_NAME[BB_NMOOD] = {"Natural", "Still", "Maple", "Cranes", "Snow"};
static const float BB_MOOD_DAY[BB_NMOOD] = {-1.0f, 0.30f, 0.40f, 0.49f, 0.60f};
#define BB_SCALE SC_YO                                 /* fixed per scene: mood changes hold the scene's key and scale */
static const float BB_MOOD_LEAF[BB_NMOOD] = {1.0f, 0.0f, 2.2f, 0.0f, 0.0f};    /* the maple leaves falling */
static const float BB_MOOD_SNOW[BB_NMOOD] = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
static const float BB_MOOD_CRANE[BB_NMOOD] = {-1.0f, 0.0f, 0.0f, 1.6f, 0.0f};  /* (-1: at dusk only) */
static const sc_set_t BB_MOODS[BB_NMOOD][5] = {
    {{BB_K_ACT, 30}, {BB_K_NOTES, 55}, {BB_K_DRONE, 32}, {BB_K_LEAVES, 50}, {BB_K_ECHO, 45}},
    {{BB_K_ACT, 20}, {BB_K_NOTES, 50}, {BB_K_DRONE, 38}, {BB_K_LEAVES, 30}, {BB_K_ECHO, 55}},
    {{BB_K_ACT, 38}, {BB_K_NOTES, 60}, {BB_K_DRONE, 28}, {BB_K_LEAVES, 75}, {BB_K_ECHO, 40}},
    {{BB_K_ACT, 28}, {BB_K_NOTES, 55}, {BB_K_DRONE, 35}, {BB_K_LEAVES, 45}, {BB_K_ECHO, 50}},
    {{BB_K_ACT, 18}, {BB_K_NOTES, 45}, {BB_K_DRONE, 40}, {BB_K_LEAVES, 30}, {BB_K_ECHO, 60}},
};

/* the palette's places (the open silk lowest: the moon only over it) */
enum {
    BB_C_SKY = 0,      /* BB_NB bands x 2: the silk (the morning's and the evening's wash on it), a thread */
    BB_C_STAR = 32,    /* BB_NB: a point left unpainted in the night's wash */
    BB_C_INK = 48,     /* BB_NI: the silk at the mist .. the darkest ink */
    BB_C_MOON = 112,   /* 2: sc_ink_moon's lit, its night side */
    BB_C_HALO = 114,   /* 4: its light round it */
    BB_C_LEAF = 118,   /* 4: a maple leaf's red: bright, deep, its edge, lying faded */
    BB_C_SNOW = 122,   /* a flake */
    BB_C_LIT = 123,    /* the silk left bare (a crane's wings) */
    BB_C_GONE = 124,   /* a lying leaf going */
    BB_C_ART = 200,    /* SC_ART_NC (48): 200..247, damchae background */
};
#define BB_NB 16
#define BB_NI 64
#define BB_W 240
#define BB_H R8_VIEW_H
#define BB_HY 104                                     /* the mist's line: the silk's bands, the moon's horizon */
#define BB_DARK 80
#define BB_NN 5                                       /* the near stalks (drawn each frame: they sway) */
#define BB_NLF 12                                     /* the maple leaves */
#define BB_NSN 48                                     /* the snowflakes */
#define BB_NCR 3                                      /* the cranes */
#define BB_NST 48                                     /* a stroke's points */
#define BB_NBL 6
#define BB_KLO 6
#define BB_KN 9

typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red;
    uint8_t top_amt, hor_amt, stars;
} bb_key_t;
static const bb_key_t BB_KEYS[] = {   /* silk: cool pale by morning, apricot in the afternoon; blue-grey ink at night */
    {0.00f, 0xD4D2CCu, 0x6A7488u, 0xE0D0C0u, 0x2A3240u, 0xC07058u, 100, 50, 90},
    {0.08f, 0xDCDAD4u, 0xA0A6B0u, 0xE4E0D8u, 0x2C3238u, 0xC07058u, 40, 20, 0},
    {0.25f, 0xE4E2DAu, 0xB0B4B8u, 0xE8E6E0u, 0x2C3238u, 0xB86858u, 26, 10, 0},
    {0.42f, 0xE0D8CEu, 0xA09A96u, 0xE6CEBAu, 0x2A3240u, 0xC07858u, 40, 36, 0},
    {0.50f, 0xD8D0C8u, 0x6E7084u, 0xC8C0C4u, 0x2A3240u, 0xB07868u, 90, 70, 0},
    {0.58f, 0xC8C8CCu, 0x3A4458u, 0x8A94A4u, 0x242C40u, 0xA07068u, 160, 120, 90},
    {0.68f, 0xC4C6CCu, 0x2A3448u, 0x6E8098u, 0x1E2638u, 0x906860u, 210, 170, 220},
    {0.78f, 0xC4C6CCu, 0x283244u, 0x5C6C84u, 0x1E2638u, 0x906860u, 220, 190, 255},
    {0.93f, 0xCCCACEu, 0x3A4458u, 0x7A8494u, 0x242C40u, 0xA07068u, 190, 140, 170},
};
#define BB_NKEY ((int)(sizeof BB_KEYS / sizeof BB_KEYS[0]))

typedef struct {
    float x, y, r, amt, t, life;
    uint32_t salt;
} bb_blot_t;
typedef struct {
    float x, y, z, ph, t;                             /* a leaf: where, its size 0..1, its flutter, t < 0 none; t > 0
                                                       * lying (s on the ground) */
    int8_t down;
} bb_leaf_t;
typedef struct {
    float x, y, z;
} bb_flake_t;

static struct {
    int16_t *kv;
    uint32_t seed;
    float day, hold, t;
    sc_clock_t clk;
    sc_glide_t glide;
    sc_pic_t pic;
    sc_moon_t mn;
    float nx[BB_NN], nlean[BB_NN], nw[BB_NN];         /* the near stalks: their feet, their lean, their half-widths */
    uint8_t gtop[BB_W];                               /* the ground's top row in each column */
    float night, moon_up, moon_x, moon_y, moon_seen, tq;   /* (tq: the clock the near leaves flutter by, in fifths of
                                                       * a second: unchanged frames, fewer blocks sent) */
    float leafk, snow, crk;                           /* the season: leaves falling, snow, cranes (-1: at dusk) */
    float gust, bend, swell_want, gust_was, knock_next, lf_acc;
    float nb[BB_NN], nv[BB_NN], kn_t;                 /* each near stalk's own bend and its speed (the gust reaches
                                                       * them in turn); a knocked one's shiver, s left */
    int8_t kn_i;
    uint8_t sn_in[(BB_NSN + 7) / 8];                  /* a flake seen: it has come in from the top */
    uint8_t gh[(BB_NSN + 7) / 8];                     /* a flake out of the count while in the air: falling on to the
                                                       * ground at gx, gy (the picture's alone: bb_snow) */
    float gx[BB_NSN], gy[BB_NSN];
    uint8_t sn_n;                                     /* how many counted at the last step (a new picture: 0) */
    float st_t, st_next, st_x, st_y, st_len, st_amp, st_wav, st_sl;   /* the stroke: t < 0 none */
    int8_t st_dir;
    float cr_x, cr_y, cr_next, call_next;             /* the cranes: where (< -900: away) */
    int8_t cr_dir;
    bb_leaf_t lf[BB_NLF];
    bb_flake_t sn[BB_NSN];
    bb_blot_t bl[BB_NBL];
    uint32_t leaves, heard, knocks, swells, strokes, calls, keys;   /* (counted, for the tests) */
} bb;

/* ---------------------------------------------------------------- picture --- */
static void bb_palette(void)
{
    const bb_key_t *a = &BB_KEYS[BB_NKEY - 1], *b = &BB_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, st;
    uint32_t paper, top, hor, ink, red, lit, band[BB_NB], base, c;
    int i, j;
    for (i = 0; i + 1 < BB_NKEY; i++)
        if (bb.day >= BB_KEYS[i].day && bb.day < BB_KEYS[i + 1].day) {
            a = &BB_KEYS[i];
            b = &BB_KEYS[i + 1];
            da = a->day;
            db = b->day;
        }
    if (bb.day >= BB_KEYS[BB_NKEY - 1].day) {
        a = &BB_KEYS[BB_NKEY - 1];
        b = &BB_KEYS[0];
        da = a->day;
        db = 1.0f + b->day;
    }
    u = sc_smooth(((bb.day < da ? bb.day + 1.0f : bb.day) - da) / (db - da));
    paper = r8_mix(r8_mix(a->paper, b->paper, u), 0xEEEEEAu, 0.3f * bb.snow);   /* (the snow lightens the silk) */
    top = r8_mix(a->top, b->top, u);
    hor = r8_mix(a->hor, b->hor, u);
    ink = r8_mix(a->ink, b->ink, u);
    red = r8_mix(a->red, b->red, u);
#define BB_LERP(f) (((float)a->f + ((float)b->f - (float)a->f) * u) * (1.0f / 255.0f))
    ta = BB_LERP(top_amt);
    ha = BB_LERP(hor_amt);
    st = BB_LERP(stars);
#undef BB_LERP
    bb.night = st;
    lit = r8_mix(paper, 0xFFFFFFu, 0.3f);
    for (i = 0; i < BB_NB; i++) {                     /* (the wash even over the silk, the mist lighter toward the foot:
                                                       * the ink, over all of it, never lighter than it) */
        float v = (float)i / (float)(BB_NB - 1), tw = sc_tw4(0.7f + 0.18f * fm_sin_turns(bb.t * 0.23f + (float)i * 0.37f) +
                                                     0.12f * fm_sin_turns(bb.t * 0.31f + (float)i * 0.61f));   /* (4-step quantized) */
        c = r8_mix(r8_mix(paper, r8_mix(top, hor, 0.6f), (ta + ha) * 0.5f), r8_mix(paper, lit, 0.5f),
                   0.35f * v * v * (1.0f - 0.5f * st));
        band[i] = c;
        r8_pal_set(BB_C_SKY + i * 2, c);
        r8_pal_set(BB_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.04f));
        r8_pal_set(BB_C_STAR + i, r8_mix(c, lit, st * tw * (v < 0.8f ? 0.85f : 0.35f)));
    }
    base = band[0];
    i = (int)(bb.moon_y * (float)(BB_NB - 1) / (float)BB_HY);
    i = i < 0 ? 0 : i > BB_NB - 1 ? BB_NB - 1 : i;
    r8_pal_set(BB_C_MOON, r8_mix(band[i], lit, bb.moon_up));   /* (out of the silk's own tone: it comes and goes slowly) */
    r8_pal_set(BB_C_MOON + 1, r8_mix(band[i], lit, 0.07f * bb.moon_up));
    for (j = 0; j < 4; j++)
        r8_pal_set(BB_C_HALO + j, r8_mix(band[7], paper, (0.3f - 0.07f * (float)j) * st * bb.moon_up));
    r8_pal_ramp(BB_C_INK, BB_NI, base, ink);
    red = r8_mix(red, band[8], 0.45f * st);           /* (dimmer at night) */
    r8_pal_set(BB_C_LEAF, r8_mix(base, red, 0.95f));
    r8_pal_set(BB_C_LEAF + 1, r8_mix(red, ink, 0.3f));
    r8_pal_set(BB_C_LEAF + 2, r8_mix(base, red, 0.6f));
    r8_pal_set(BB_C_LEAF + 3, r8_mix(base, r8_mix(red, ink, 0.2f), 0.45f));
    r8_pal_set(BB_C_GONE, r8_mix(base, r8_mix(red, ink, 0.2f), 0.2f));
    r8_pal_set(BB_C_SNOW, r8_mix(lit, 0xFFFFFFu, 0.5f));
    r8_pal_set(BB_C_LIT, r8_mix(base, lit, 0.85f));
    {
        /* Natural keeps today's silk, snow lightening the far ridge. Named hours are absolute:
         * pale morning silk, apricot maple afternoon, grey-violet dusk, blue-grey snow night
         * whose far ridge stays pale. */
        static const sc_bank_t BB_BANK[4] = {
            { 0xE6E2D8u, 0xC5D0C8u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.22f, 0.16f, 0.10f, 0.08f, 0.04f}, {0.02f, 0.02f, 0.01f, 0.0f, 0.0f} },
            { 0xE6CEBAu, 0xD4C0A4u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.26f, 0.20f, 0.14f, 0.10f, 0.08f}, {0.08f, 0.06f, 0.04f, 0.02f, 0.0f} },
            { 0x9A8E9Eu, 0xB8C0C8u, 0x242C40u, 0xE0703Cu, 0x242C40u,
              {0.24f, 0.18f, 0.12f, 0.08f, 0.06f}, {0.44f, 0.38f, 0.30f, 0.18f, 0.06f} },
            { 0xC5CDD4u, 0xD4D8DCu, 0x1E2638u, 0xE0703Cu, 0x1E2638u,
              {0.16f, 0.22f, 0.10f, 0.08f, 0.0f}, {0.56f, 0.42f, 0.48f, 0.36f, 0.08f} },
        };
        uint32_t wash_rgb = r8_mix(hor, 0xE6E8EAu, 0.32f * bb.snow), night_rgb = r8_mix(top, 0x1E2638u, 0.45f);
        float day_k = 1.0f - st, ng_amt = 0.58f * st;
        sc_bank_t nat, ba, bk, bo;
        nat.wash = nat.far = wash_rgb;
        nat.night = night_rgb;
        nat.acc_w = wash_rgb;
        nat.acc_n = night_rgb;
        nat.w[0] = 0.16f * ha * day_k;
        nat.w[1] = (0.18f * ha + 0.16f * bb.snow) * day_k;
        nat.w[2] = 0.12f * day_k;
        nat.w[3] = 0.06f * day_k;
        nat.w[4] = 0.0f;
        nat.n[0] = ng_amt;
        nat.n[1] = ng_amt;
        nat.n[2] = ng_amt * 0.83f;
        nat.n[3] = ng_amt * 0.60f;
        nat.n[4] = ng_amt * 0.45f;
        sc_bank_sel(&ba, (int)bb.pic.a, &nat, BB_BANK);
        sc_bank_sel(&bk, (int)bb.pic.b, &nat, BB_BANK);
        sc_bank_blend(&bo, &bb.pic, &ba, &bk);
        sc_bank_apply(5, BB_C_ART, &bo);
    }
    r8_pal_commit(0xFFFFFFu, 0, 0);
    r8_pal_commit_range_ex(BB_C_ART + SC_ART_BANK0[SC_L_ACC], SC_ART_BANKN[SC_L_ACC], 0xFFFFFFu, 0, 0, 0);
}

/* the picture's own places, from its seed: the near stalks, the ground */
SC_SMALL static void bb_place(void)
{
    uint32_t h = bb.seed * 2654435761u;
    int32_t x, i;
    for (i = 0; i < BB_NN; i++) {                     /* (spread across: one to each fifth, shuffled a little) */
        uint32_t k = sc_hash(i, 0, 201, bb.seed);
        bb.nx[i] = 12.0f + 48.0f * (float)i + (float)(k >> 26) * 0.5f - 8.0f;
        bb.nlean[i] = ((float)(k >> 8 & 255u) * (1.0f / 255.0f) - 0.45f) * 0.12f;
        bb.nw[i] = 1.3f + 0.6f * (float)(k >> 4 & 15u) * (1.0f / 15.0f);
    }
    for (x = 0; x < BB_W; x++)
        bb.gtop[x] = (uint8_t)(124.0f + (float)(h >> 29) + 4.0f * sc_noise2((float)x * 0.04f, 2.0f, 202, bb.seed));
}

SC_SMALL static void bb_background(void)
{
    int i, x, y;
    sc_art_decode(5, r8_bg.px, BB_C_ART);
    /* 디코드 직후 5개 구간별 NEAR 픽셀 무게중심으로 bb.nx[5] 갱신 (RAM 추가 0) */
    for (i = 0; i < BB_NN; i++) {
        int x0 = i * (BB_W / BB_NN), x1 = (i + 1) * (BB_W / BB_NN);
        uint32_t sum_x = 0, cnt = 0;
        for (y = 0; y < BB_H; y++) {
            const uint8_t *row = r8_bg.px + y * BB_W;
            for (x = x0; x < x1; x++)
                if (sc_art_layer(row[x], BB_C_ART) == SC_L_NEAR) {
                    sum_x += (uint32_t)x;
                    cnt++;
                }
        }
        if (cnt > 0u)
            bb.nx[i] = (float)sum_x / (float)cnt;
    }
}

static void bb_put(int32_t x, int32_t y, float d)    /* ink d at (x, y) on the frame (behind NEAR stalks) */
{
    uint8_t *p;
    if (x < 0 || x >= BB_W || y < 0 || y >= BB_H)
        return;
    p = r8_fb.px + y * BB_W + x;
    if (sc_art_layer(*p, BB_C_ART) >= SC_L_NEAR)
        return;
    if (*p >= BB_C_ART && *p < BB_C_ART + SC_ART_NC)
        *p = sc_ink_art(*p, d, x, y, BB_C_ART, bb.seed);
    else if (d > 0.35f)
        sc_ink(p, x, y, d, BB_C_INK, BB_NI, bb.seed);
}

static float bb_moon(void)                            /* moon over SKY openings only */
{
    int32_t ox = (int32_t)bb.moon_x - SC_MST / 2, oy = (int32_t)bb.moon_y - SC_MST / 2, x, y;
    uint32_t on = 0, seen = 0;
    if (sc_mst_r != bb.mn.r || sc_mst_off != bb.mn.off || sc_mst_side != bb.mn.side || sc_mst_seed != bb.seed)
        sc_moon_stamp(&bb.mn, bb.seed);
    for (y = oy < 0 ? 0 : oy; y < oy + SC_MST && y < BB_H; y++) {
        const uint8_t *st = sc_mst + (y - oy) * SC_MST;
        for (x = ox < 0 ? 0 : ox; x < ox + SC_MST && x < BB_W; x++) {
            uint8_t v = st[x - ox];
            if (!v)
                continue;
            on += v < 3;
            if (sc_art_layer(r8_bg.px[y * BB_W + x], BB_C_ART) != SC_L_SKY)
                continue;
            if (v < 3) {
                r8_fb.px[y * BB_W + x] = (uint8_t)(BB_C_MOON + v - 1);
                seen++;
            } else {
                r8_fb.px[y * BB_W + x] = (uint8_t)(BB_C_HALO + v - 3);
            }
        }
    }
    return on ? (float)seen / (float)on : 0.0f;
}

static void bb_brush(float x0, float y0, float x1, float y1, float w, float d, float dry)
{
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, len = fm_sqrtf(l2), il = l2 > 0.0f ? 1.0f / l2 : 0.0f;
    int32_t x, y, xa = (int32_t)(fm_minf(x0, x1) - w - 1.0f), xb = (int32_t)(fm_maxf(x0, x1) + w + 1.0f),
            ya = (int32_t)(fm_minf(y0, y1) - w - 1.0f), yb = (int32_t)(fm_maxf(y0, y1) + w + 1.0f);
    for (y = ya < 0 ? 0 : ya; y <= yb && y < BB_H; y++)
        for (x = xa < 0 ? 0 : xa; x <= xb && x < BB_W; x++) {
            float px = (float)x + 0.5f - x0, py = (float)y + 0.5f - y0, t = fm_clampf((px * dx + py * dy) * il, 0.0f, 1.0f),
                  qx = px - dx * t, qy = py - dy * t, dist = fm_sqrtf(qx * qx + qy * qy), a;
            if (dist > w + 0.5f)
                continue;
            a = d * (1.0f - 0.3f * t);
            if (dist > w - 0.5f)
                a *= w + 0.5f - dist;
            if (dry > 0.0f && len > 0.0f &&
                sc_noise2(t * len * 0.3f, (px * dy - py * dx) / len * 1.3f + 40.0f, 110, bb.seed) < dry * (0.35f + 0.7f * t))
                continue;
            bb_put(x, y, a);
        }
}

static void bb_set(int32_t x, int32_t y, uint8_t c)
{
    if (x >= 0 && x < BB_W && y >= 0 && y < BB_H)
        r8_fb.px[y * BB_W + x] = c;
}
static void bb_set_behind(int32_t x, int32_t y, uint8_t c)
{
    if (x >= 0 && x < BB_W && y >= 0 && y < BB_H && sc_art_layer(r8_fb.px[y * BB_W + x], BB_C_ART) < SC_L_NEAR)
        r8_fb.px[y * BB_W + x] = c;
}

static void bb_line(float x0, float y0, float x1, float y1, float d)
{
    float dx = x1 - x0, dy = y1 - y0, n = fm_maxf(fm_fabsf(dx), fm_fabsf(dy));
    int32_t i, k = (int32_t)n + 1;
    for (i = 0; i <= k; i++) {
        float u = (float)i / (float)k;
        bb_put((int32_t)(x0 + dx * u), (int32_t)(y0 + dy * u), d);
    }
}

static void bb_tri(float ax, float ay, float bx, float by, float cx, float cy, uint8_t c)   /* filled, color c */
{
    int32_t x, y, x0 = (int32_t)fm_minf(ax, fm_minf(bx, cx)), x1 = (int32_t)fm_maxf(ax, fm_maxf(bx, cx)),
                  y0 = (int32_t)fm_minf(ay, fm_minf(by, cy)), y1 = (int32_t)fm_maxf(ay, fm_maxf(by, cy));
    float ar = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (ar == 0.0f)
        return;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float px = (float)x + 0.5f, py = (float)y + 0.5f,
                  w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / ar,
                  w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / ar;
            if (w0 >= 0.0f && w1 >= 0.0f && w0 + w1 <= 1.0f)
                bb_set_behind(x, y, c);
        }
}

/* 날갯짓 두루미(학): 18x10+ px 수묵 학, 4프레임 날갯짓, NEAR 대나무 뒤 · FAR 안개 앞 */
static void bb_crane(float x, float y, float s, int frame, int dir)
{
    static const float WF[4] = { 1.0f, 0.35f, -0.35f, -0.85f }; /* 4프레임: 높이 올림 / 반올림 / 수평 / 아래로 휘저음 */
    float f = WF[frame & 3], dd = (float)dir, d = 0.88f;
    float tx = x - 8.5f * s * dd, ty = y - 13.0f * s * f;
    float bx = x - 14.0f * s * dd, by = y - 4.0f * s * f;
    float ux = x - 13.0f * s * dd, uy = y + (f > 0.0f ? 5.5f : 2.5f) * s;
    float vx = x - 5.0f * s * dd, vy = y + 2.0f * s;
    uint8_t dark = (uint8_t)(BB_C_INK + 54);
    /* 뒷날개 */
    bb_tri(x, y, ux, uy, vx, vy, BB_C_LIT);
    bb_line(x, y, ux, uy, d * 0.85f);
    bb_line(ux, uy, vx, vy, d * 0.85f);
    /* 앞날개 + 검은 깃끝 */
    bb_tri(x, y, tx, ty, bx, by, BB_C_LIT);
    bb_tri(tx, ty, tx + (bx - tx) * 0.42f, ty + (by - ty) * 0.42f, tx + (x - tx) * 0.32f, ty + (y - ty) * 0.32f, dark);
    bb_line(x, y, tx, ty, d);
    bb_line(tx, ty, bx, by, d);
    bb_line(bx, by, x, y, d * 0.75f);
    /* 흰 몸통 + 굵은 먹 윤곽 */
    bb_tri(x - 9.0f * s * dd, y + 1.2f * s, x + 4.5f * s * dd, y - 0.8f * s, x + 3.0f * s * dd, y + 2.0f * s, BB_C_LIT);
    bb_line(x - 9.5f * s * dd, y + 1.0f * s, x + 4.5f * s * dd, y, d);
    bb_line(x - 8.5f * s * dd, y + 2.0f * s, x + 3.5f * s * dd, y + 1.2f * s, d * 0.7f);
    /* 길게 뻗은 목 + 검은 목선 + 주홍 정수리 + 부리 */
    bb_line(x + 4.0f * s * dd, y, x + 13.5f * s * dd, y - 3.2f * s, d);
    bb_line(x + 4.0f * s * dd, y + 1.0f, x + 13.0f * s * dd, y - 2.2f * s, d * 0.85f);
    bb_set_behind((int32_t)(x + 13.5f * s * dd), (int32_t)(y - 3.2f * s) - 1, BB_C_LEAF);
    bb_set_behind((int32_t)(x + 14.0f * s * dd), (int32_t)(y - 3.2f * s) - 1, BB_C_LEAF);
    bb_line(x + 13.5f * s * dd, y - 3.0f * s, x + 17.0f * s * dd, y - 2.4f * s, d);
    /* 뒤로 뻗은 두 다리 */
    bb_line(x - 9.0f * s * dd, y + 1.2f * s, x - 18.5f * s * dd, y + 3.2f * s, d * 0.65f);
    bb_line(x - 8.5f * s * dd, y + 2.0f * s, x - 17.5f * s * dd, y + 4.4f * s, d * 0.55f);
}

static void bb_leaf_draw(const bb_leaf_t *l)          /* 크고 선명한 주홍 단풍잎 (5x5~7x7 px, 4프레임 회전) */
{
    int32_t x = (int32_t)l->x, y = (int32_t)l->y, big = l->z >= 0.45f;
    void (*put)(int32_t, int32_t, uint8_t) = big ? bb_set : bb_set_behind;
    int rot = ((int32_t)(l->ph * 4.0f)) & 3;
    if (l->down) {                                    /* 바닥에 내려앉은 단풍잎 */
        uint8_t c = (uint8_t)(l->t > 5.5f ? BB_C_GONE : BB_C_LEAF + 3);
        put(x, y, c);
        if (l->t < 7.2f) {
            put(x - 1, y, c);
            put(x + 1, y, c);
            if (big) {
                put(x - 2, y, c);
                put(x + 2, y, c);
                put(x, y - 1, c);
            }
        }
        return;
    }
    if (l->t < 3.0f) {
        float u = 1.0f - l->t * (1.0f / 3.0f);
        y -= (int32_t)(36.0f * u * u);
    }
    if (big) {
        /* 7x7 px 5갈래 단풍잎 실루엣 (4방향 회전: 0 정면, 1 우기울임, 2 뒤집힘, 3 좌기울임) */
        static const int8_t M7X[4][19] = {
            { 0,-1, 1, 0, 0,  -2,-1, 0, 1, 2,  -3, 3, -2, 2,  0,-1, 1,  0, 0 },
            { 0, 0, 0,-1, 1,  -1, 1,-2, 2, 0,  -2, 2, -2, 2,  1, 2,-1, -2, 3 },
            { 0,-1, 1, 0, 0,  -2,-1, 0, 1, 2,  -3, 3, -2, 2,  0,-1, 1,  0, 0 },
            { 0, 0, 0,-1, 1,  -1, 1,-2, 2, 0,  -2, 2, -2, 2, -1,-2, 1,  2,-3 },
        };
        static const int8_t M7Y[4][19] = {
            { 0, 0, 0,-1, 1,  -1,-2,-2,-2,-1,   0, 0,  1, 1, -3, 1, 1,  2, 3 },
            { 0,-1, 1, 0, 0,  -2,-2,-1,-1, 2,  -2, 0,  1, 2, -3,-1, 2,  2, 0 },
            { 0, 0, 0, 1,-1,   1, 2, 2, 2, 1,   0, 0, -1,-1,  3,-1,-1, -2,-3 },
            { 0,-1, 1, 0, 0,  -2,-2,-1,-1, 2,   0,-2,  2, 1, -3,-1, 2,  2, 0 },
        };
        int32_t k;
        for (k = 0; k < 19; k++)
            put(x + M7X[rot][k], y + M7Y[rot][k], (uint8_t)(k < 5 ? BB_C_LEAF + 1 : k < 10 ? BB_C_LEAF : BB_C_LEAF + 2));
    } else {
        /* 5x5 px 원경 단풍잎 (4프레임 회전, NEAR 대나무 뒤) */
        static const int8_t M5X[4][11] = {
            { 0,-1, 1, 0, 0, -2, 2, -1, 1, 0, 0 },
            { 0, 0, 0,-1, 1, -1, 1, -2, 2, 1,-1 },
            { 0,-1, 1, 0, 0, -2, 2, -1, 1, 0, 0 },
            { 0, 0, 0,-1, 1, -1, 1, -2, 2,-1, 1 },
        };
        static const int8_t M5Y[4][11] = {
            { 0, 0, 0,-1, 1,  0, 0, -1,-1,-2, 2 },
            { 0,-1, 1, 0, 0, -2, 2, -1, 1,-1, 1 },
            { 0, 0, 0, 1,-1,  0, 0,  1, 1, 2,-2 },
            { 0,-1, 1, 0, 0,  2,-2, -1, 1,-1, 1 },
        };
        int32_t k;
        for (k = 0; k < 11; k++)
            put(x + M5X[rot][k], y + M5Y[rot][k], (uint8_t)(k < 3 ? BB_C_LEAF + 1 : k < 7 ? BB_C_LEAF : BB_C_LEAF + 2));
    }
}

/* the stroke: its point j of BB_NST (from its start, a wave across, falling a little) */
static void bb_st_at(int j, float *x, float *y)
{
    float u = (float)j / (float)(BB_NST - 1);
    *x = bb.st_x + (float)bb.st_dir * bb.st_len * u;
    *y = bb.st_y + bb.st_amp * fm_sin_turns(u * bb.st_wav) + bb.st_sl * bb.st_len * u;
}

#define BB_ST_DRAW 2.6f                               /* (s to draw itself; it lies, then dries away by BB_ST_LIFE) */
#define BB_ST_LIFE 10.0f
static void bb_stroke_draw(void)
{
    float fade = bb.st_t < 4.5f ? 1.0f : 1.0f - sc_smooth((bb.st_t - 4.5f) * (1.0f / (BB_ST_LIFE - 4.5f))), d = 0.88f * fade,
          px, py, x, y;
    int j, n = (int)((float)BB_NST * fm_minf(bb.st_t * (1.0f / BB_ST_DRAW), 1.0f));
    if (d <= 0.02f)
        return;
    bb_st_at(0, &px, &py);
    for (j = 1; j < n; j++) {
        float u = (float)j / (float)(BB_NST - 1), w = 0.5f + 2.6f * fm_sqrtf(fm_sin_turns(u * 0.5f));
        bb_st_at(j, &x, &y);
        bb_brush(px, py, x, y, w, d * (1.0f - 0.25f * u), 0.25f * u);
        px = x;
        py = y;
    }
    if (bb.st_t >= BB_ST_DRAW) {                      /* its end: a drop, and spatters round it */
        bb_st_at(BB_NST - 1, &x, &y);
        bb_brush(x, y, x + (float)bb.st_dir, y, 3.2f, d, 0.0f);
        for (j = 0; j < 14; j++) {
            uint32_t h = sc_hash(j, (int32_t)bb.strokes, 208, bb.seed);
            float a = (float)(h >> 8 & 255u) * (1.0f / 256.0f), r = 5.0f + (float)(h >> 16 & 15u) * 0.7f;
            int32_t sx = (int32_t)(x + r * fm_sin_turns(a + 0.25f)), sy = (int32_t)(y + r * fm_sin_turns(a));
            bb_put(sx, sy, d * 0.9f);
            if (h >> 31)
                bb_put(sx + 1, sy, d * 0.7f);
        }
    }
}

static void bb_shear_stalks(void)
{
    /* 무드별 대나무 흔들림: Still 아주 느린 ±2px 숨결, Maple ±10~12px 돌풍, Snow 겨울바람 */
    float w0 = sc_pic_w(&bb.pic, 0), w1 = sc_pic_w(&bb.pic, 1), w2 = sc_pic_w(&bb.pic, 2);
    float w3 = sc_pic_w(&bb.pic, 3), w4 = sc_pic_w(&bb.pic, 4);
    int slim = w1 > 0.5f ? 2 : 12;
    uint8_t owner[BB_W];
    float sway[BB_NN];
    int x, y, i;
    for (i = 0; i < BB_NN; i++) {
        float ph = (float)i * 0.19f;
        float s1 = 2.0f * fm_sin_turns(bb.t * 0.10f + ph);
        float s2 = bb.nb[i] * 13.5f + (5.0f + 4.5f * bb.gust) * fm_sin_turns(bb.t * 0.34f + ph);
        float s4 = bb.nb[i] * 11.5f + (3.8f + 2.2f * bb.gust) * fm_sin_turns(bb.t * 0.28f + ph);
        float s0 = bb.nb[i] * 11.5f + (3.4f + 1.4f * bb.gust) * fm_sin_turns(bb.t * 0.28f + ph);
        sway[i] = s1 * w1 + s2 * w2 + s4 * w4 + s0 * (w0 + w3);
    }
    for (x = 0; x < BB_W; x++) {
        int best = 0;
        float bd = fm_fabsf((float)x - bb.nx[0]);
        for (i = 1; i < BB_NN; i++) {
            float d = fm_fabsf((float)x - bb.nx[i]);
            if (d < bd) {
                bd = d;
                best = i;
            }
        }
        owner[x] = (uint8_t)best;
    }
    for (y = 0; y < BB_H; y++) {
        int8_t sh_n[BB_NN], sh_f[BB_NN];
        int any = 0;
        float hfac = 1.0f - (float)y * (1.0f / (float)BB_H);
        const uint8_t *brow;
        uint8_t *frow;
        for (i = 0; i < BB_NN; i++) {
            int s = (int)(sway[i] * hfac);
            if (s < -slim) s = -slim;
            if (s > slim) s = slim;
            sh_n[i] = (int8_t)s;
            sh_f[i] = (int8_t)(s / 3);
            any |= s;
        }
        if (!any)
            continue;
        brow = r8_bg.px + y * BB_W;
        frow = r8_fb.px + y * BB_W;
        for (x = 0; x < BB_W; x++) {
            int o = owner[x], sn = sh_n[o], sf = sh_f[o];
            int lay = sc_art_layer(brow[x], BB_C_ART);
            if (sn) {
                int sx = x - sn;
                if ((unsigned)sx < (unsigned)BB_W) {
                    int slay = sc_art_layer(brow[sx], BB_C_ART);
                    if (slay == SC_L_NEAR) {
                        frow[x] = brow[sx];
                        continue;
                    }
                    if (lay == SC_L_NEAR && slay >= 0 && slay < SC_L_NEAR) {
                        frow[x] = brow[sx];
                        continue;
                    }
                }
            }
            if (sf && lay == SC_L_FAR) {
                int sx = x - sf;
                if ((unsigned)sx < (unsigned)BB_W && sc_art_layer(brow[sx], BB_C_ART) == SC_L_FAR)
                    frow[x] = brow[sx];
            }
        }
    }
}

static void bb_flake_draw(int32_t x, int32_t y, float z, int front)   /* 원근 눈송이 2~3px (대나무 뒤/앞 2패스) */
{
    if (!front) {
        if (z >= 0.48f)
            return;
        bb_set_behind(x, y, BB_C_SNOW);
        bb_set_behind(x + 1, y, BB_C_SNOW);
        if (z >= 0.24f)
            bb_set_behind(x, y + 1, BB_C_SNOW);
        return;
    }
    if (z < 0.48f)
        return;
    bb_set(x, y, BB_C_SNOW);
    bb_set(x + 1, y, BB_C_SNOW);
    bb_set(x, y + 1, BB_C_SNOW);
    if (z >= 0.78f) {
        bb_set(x - 1, y, BB_C_SNOW);
        bb_set(x, y - 1, BB_C_SNOW);
    } else {
        bb_set(x + 1, y + 1, BB_C_SNOW);
    }
}

static void bb_draw(void)
{
    float w0 = sc_pic_w(&bb.pic, 0), w2 = sc_pic_w(&bb.pic, 2), w3 = sc_pic_w(&bb.pic, 3);
    float dusk_win = (bb.day > 0.40f && bb.day < 0.56f) ? 1.0f : 0.0f;
    float mstr = 0.85f * w3 + 0.45f * w0 * dusk_win;
    float crane_w = w3 + w0, leaf_w = w0 + w2;
    int32_t i, nsn = (int32_t)((float)BB_NSN * bb.snow);
    r8_copy(&r8_fb, &r8_bg);
    bb_shear_stalks();
    bb.tq = fm_floorf(bb.t * 5.0f) * 0.2f;
    if (bb.moon_up > 0.0f)
        bb.moon_seen = bb_moon();
    if (mstr > 0.04f) {                               /* 저녁 안개 띠 (대나무 뒤 · 학 뒤) */
        int32_t x, y;
        float drift = bb.t * 3.4f;
        uint8_t mcol = (uint8_t)(BB_C_SKY + 26);
        for (y = 76; y < 108 && y < BB_H; y++) {
            float vy = (float)(y - 76) * (1.0f / 32.0f), env = fm_sin_turns(vy * 0.5f);
            for (x = 0; x < BB_W; x++) {
                float nv;
                int32_t thr;
                if (sc_art_layer(r8_fb.px[y * BB_W + x], BB_C_ART) >= SC_L_NEAR)
                    continue;
                nv = sc_noise2(((float)x - drift) * 0.025f, (float)y * 0.12f, 211, bb.seed);
                if (nv < 0.40f)
                    continue;
                thr = (int32_t)((nv - 0.40f) * 2.0f * env * mstr * 16.0f);
                if (thr > 11) thr = 11;
                if (thr > 0 && sc_mott(x, y, thr, bb.seed + 7u))
                    r8_fb.px[y * BB_W + x] = mcol;
            }
        }
    }
    for (i = 0; i < nsn; i++)                         /* 원경 눈송이 패스 1 (대나무 뒤) */
        if (bb.sn_in[i >> 3] >> (i & 7) & 1)
            bb_flake_draw((int32_t)bb.sn[i].x, (int32_t)bb.sn[i].y, bb.sn[i].z, 0);
    for (i = 0; i < BB_NSN; i++)
        if (bb.gh[i >> 3] >> (i & 7) & 1)
            bb_flake_draw((int32_t)bb.gx[i], (int32_t)bb.gy[i], bb.sn[i].z, 0);
    if (bb.cr_x > -900.0f && crane_w > 0.08f) {       /* 4프레임 날갯짓 두루미(학) 3마리, NEAR 뒤·안개 앞 */
        static const float CO[BB_NCR][3] = {{0.0f, 0.0f, 1.35f}, {-36.0f, -12.0f, 1.15f}, {-64.0f, 8.0f, 1.25f}};
        for (i = 0; i < BB_NCR; i++) {
            float ph = bb.t * 0.65f + (float)i * 0.31f;
            int fr = (int)(ph * 4.0f) & 3;
            bb_crane(bb.cr_x + CO[i][0] * (float)bb.cr_dir, bb.cr_y + CO[i][1] + 2.0f * fm_sin_turns(ph + 0.25f) +
                         2.5f * fm_sin_turns(bb.t * 0.07f + (float)i * 0.4f), CO[i][2], fr, bb.cr_dir);
        }
    }
    if (leaf_w > 0.04f)
        for (i = 0; i < BB_NLF; i++)
            if (bb.lf[i].t > -0.5f)
                bb_leaf_draw(&bb.lf[i]);
    if (bb.st_t >= 0.0f)
        bb_stroke_draw();
    for (i = 0; i < nsn; i++)                         /* 근경 눈송이 패스 2 (대나무 앞) */
        if (bb.sn_in[i >> 3] >> (i & 7) & 1)
            bb_flake_draw((int32_t)bb.sn[i].x, (int32_t)bb.sn[i].y, bb.sn[i].z, 1);
    for (i = 0; i < BB_NSN; i++)                      /* (the last of a snow that has stopped) */
        if (bb.gh[i >> 3] >> (i & 7) & 1)
            bb_flake_draw((int32_t)bb.gx[i], (int32_t)bb.gy[i], bb.sn[i].z, 1);
    for (i = 0; i < BB_NBL; i++) {
        const bb_blot_t *b = &bb.bl[i];
        float k2;
        if (b->t < 0.0f)
            continue;
        k2 = b->t / b->life;
        sc_blot_art(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k2) * 1.4f)), 0.5f, b->amt * (1.0f - k2) * (1.0f - k2),
                    b->salt, BB_C_ART, bb.seed);
    }
}

/* ------------------------------------------------------------------ world --- */
static void bb_blot(float x, float y, float r, float amt, float life)
{
    int i, k = 0;
    bb_blot_t *b;
    for (i = 0; i < BB_NBL; i++) {
        if (bb.bl[i].t < 0.0f) {
            k = i;
            break;
        }
        if (bb.bl[i].t > bb.bl[k].t)
            k = i;
    }
    b = &bb.bl[k];
    b->x = x;
    b->y = y;
    b->r = r;
    b->amt = amt;
    b->t = 0.0f;
    b->life = life;
    b->salt = sc_hash((int32_t)bb.leaves, (int32_t)bb.knocks, (int32_t)bb.keys, bb.seed);
}

static void bb_light(void)
{
    float n = (bb.day - 0.53f) * (1.0f / 0.44f);
    bb.moon_up = n > 0.0f && n < 1.0f ? sc_smooth(n * 8.0f) * sc_smooth((1.0f - n) * 8.0f) : 0.0f;
    bb.moon_x = 40.0f + 160.0f * n;
    bb.moon_y = 72.0f - fm_sin_turns(n * 0.5f) * 32.0f;
}

static float bb_ground_at(float x) { return (float)bb.gtop[(int32_t)fm_clampf(x, 0.0f, (float)(BB_W - 1))]; }
/* where a leaf comes to rest, d under the ground's line: in the picture (a high ground: never under its last rows) */
static float bb_land_at(float x, float d) { return fm_minf(bb_ground_at(x) + d, (float)BB_H - 2.0f); }

/* the maple leaves: one comes loose now and then (the more in a gust), drifts down with the wind, turning, and lands;
 * a few of those landing are heard (the fewer the more are falling), each a small blot; it lies a while */
static void bb_leaves(float dt)
{
    int i, n = 0, m = bb.kv ? sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD) : 0;
    float rate = (m == 1 || m == 3 || m == 4) ? 0.0f
                 : (0.08f + 0.01f * (float)bb.kv[BB_K_LEAVES]) * bb.leafk * (0.5f + 2.0f * bb.gust) *
                   (0.4f + 0.012f * (float)bb.kv[BB_K_ACT]) * (1.0f - 0.6f * bb.night) * (m == 2 ? 1.6f : 1.0f);
    for (i = 0; i < BB_NLF; i++)
        n += bb.lf[i].t > -0.5f && !bb.lf[i].down;
    bb.lf_acc += rate * dt;
    if (bb.lf_acc >= 1.0f) {
        bb.lf_acc -= 1.0f;
        for (i = 0; i < BB_NLF; i++)
            if (bb.lf[i].t < -0.5f) {
                bb_leaf_t *l = &bb.lf[i];
                l->x = -10.0f + 230.0f * sc_frand();
                l->y = -4.0f + 30.0f * sc_frand();
                l->z = 0.3f + 0.7f * sc_frand();
                l->ph = sc_frand();
                l->t = 0.0f;
                l->down = 0;
                break;
            }
    }
    for (i = 0; i < BB_NLF; i++) {
        bb_leaf_t *l = &bb.lf[i];
        if (l->t < -0.5f)
            continue;
        if (l->down) {
            if ((l->t += dt) > 8.0f)
                l->t = -1.0f;
            continue;
        }
        l->t += dt;                                   /* (its age in the air: bb_leaf_draw) */
        l->ph += dt * (0.5f + 0.8f * l->z);
        l->y += dt * (7.0f + 6.0f * l->z) * (0.8f + 0.3f * fm_sin_turns(l->ph * 0.5f));
        l->x += dt * (3.0f + 26.0f * bb.gust + 6.0f * fm_sin_turns(l->ph * 0.5f + 0.25f));
        if (l->x > 250.0f) {                          /* (blown away out of the picture) */
            l->t = -1.0f;
            continue;
        }
        if (l->y >= bb_land_at(l->x, 3.0f + 8.0f * l->z)) {
            l->y = bb_land_at(l->x, 3.0f + 8.0f * l->z);
            l->down = 1;
            l->t = 0.0f;
            bb.leaves++;
            if (l->x >= 0.0f && l->x < 240.0f && sc_frand() * (float)(n + 6) < 6.0f &&
                cd_pluck(l->x * (1.0f / 240.0f), 0.25f + 0.5f * l->z, 1500)) {
                bb.heard++;
                bb_blot(l->x, l->y, 3.0f + 4.0f * l->z, 0.35f, 2.5f);
            }
        }
    }
}

/* the stroke: now and then a stroke of ink draws itself across the silk high up, a long note as it goes, a drop at its
 * end; it dries away */
static void bb_stroke(float dt)
{
    int m = bb.kv ? sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD) : 0;
    if (bb.st_t >= 0.0f) {
        float was = bb.st_t;
        bb.st_t += dt;
        if (was < BB_ST_DRAW && bb.st_t >= BB_ST_DRAW) {   /* its end: a drip of a note, a blot */
            float x, y;
            bb_st_at(BB_NST - 1, &x, &y);
            if (cd_note(x * (1.0f / 240.0f), 0.3f, 1200, 3))   /* (the drop of ink with its note) */
                bb_blot(x, y, 7.0f, 0.45f, 3.0f);
        }
        if (bb.st_t > BB_ST_LIFE)
            bb.st_t = -1.0f;
        return;
    }
    if ((bb.st_next -= dt * (0.4f + 0.012f * (float)bb.kv[BB_K_ACT]) * (m == 1 ? 1.4f : 1.0f)) > 0.0f)
        return;
    bb.st_next = m == 1 ? (4.5f + 6.5f * sc_frand())
                        : (20.0f + 30.0f * sc_frand()) * (1.0f + 0.6f * bb.night);
    bb.st_dir = (int8_t)((sc_rnd() & 1u) ? 1 : -1);
    bb.st_len = 60.0f + 40.0f * sc_frand();
    bb.st_x = bb.st_dir > 0 ? 12.0f + 90.0f * sc_frand() : 228.0f - 90.0f * sc_frand();
    bb.st_y = 16.0f + 30.0f * sc_frand();
    bb.st_amp = 6.0f + 12.0f * sc_frand();
    bb.st_wav = 0.8f + 0.7f * sc_frand();
    bb.st_sl = 0.15f + 0.3f * sc_frand();
    bb.st_t = 0.0f;
    bb.strokes++;
    cd_note(bb.st_x * (1.0f / 240.0f), 0.45f, 5000, 2);   /* (a long note on the drone's swell) */
}

/* the cranes: at dusk (or as the mood has it) three come low over the mist, slowly across, calling (two notes down on
 * the accent track) */
static void bb_cranes(float dt)
{
    float cf = bb.crk < 0.0f ? (bb.day > 0.40f && bb.day < 0.56f ? 0.8f : 0.0f) : bb.crk;
    if (bb.cr_x < -900.0f) {
        if (cf <= 0.0f || bb.night > 0.5f || (bb.cr_next -= dt * cf) > 0.0f)
            return;
        bb.cr_dir = (int8_t)((sc_rnd() & 1u) ? 1 : -1);
        bb.cr_x = bb.cr_dir > 0 ? -24.0f : (float)BB_W + 24.0f;
        bb.cr_y = 78.0f + 18.0f * sc_frand();
        bb.call_next = 2.0f;
        return;
    }
    bb.cr_x += (float)bb.cr_dir * dt * 6.0f;
    if ((bb.call_next -= dt) <= 0.0f) {
        float x = fm_clampf(bb.cr_x, 0.0f, 239.0f);
        bb.call_next = 3.5f + 3.5f * sc_frand();
        cd_run(x * (1.0f / 240.0f), -1, 2, 360, 0.4f);
        bb_blot(x + 12.0f * (float)bb.cr_dir, bb.cr_y - 4.0f, 5.0f, 0.25f, 2.5f);
        bb.calls++;
    }
    if (bb.cr_x < -90.0f || bb.cr_x > (float)BB_W + 90.0f) {   /* gone (the last of the three and its legs too) */
        int m = bb.kv ? sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD) : 0;
        bb.cr_x = -1000.0f;
        bb.cr_next = m == 3 ? (8.0f + 10.0f * sc_frand()) : (40.0f + 40.0f * sc_frand());
    }
}

/* the gusts: the near stalks bend and their leaves turn; one coming on, a swell (asked again a while if the conductor
 * is busy); while it blows, the stalks knock together now and then (a note on the accent track, a blot at the joint) */
static void bb_weather(float dt)
{
    float g = sc_noise2(bb.t * (1.0f / 22.0f), 5.0f, 209, bb.seed), k = (float)bb.kv[BB_K_GUSTS] * 0.01f;
    int i;
    bb.gust = k * sc_smooth(g * 1.6f - 0.4f);
    bb.bend += (bb.gust * (0.6f + 0.008f * (float)bb.kv[BB_K_WIND]) - bb.bend) * fm_minf(dt * 1.5f, 1.0f);
    for (i = 0; i < BB_NN; i++) {                     /* (the picture's: each stalk a spring after the one to its left,
                                                       * so a gust crosses them and they swing back a little past) */
        bb.nv[i] += ((i ? bb.nb[i - 1] : bb.bend) - bb.nb[i]) * 9.0f * dt - bb.nv[i] * fm_minf(2.6f * dt, 1.0f);
        bb.nb[i] += bb.nv[i] * dt;
    }
    if (bb.kn_t > 0.0f)
        bb.kn_t -= dt;
    if (g > 0.66f && bb.gust_was <= 0.66f && k > 0.1f)
        bb.swell_want = 8.0f;
    bb.gust_was = g;
    if (bb.swell_want > 0.0f) {
        bb.swell_want -= dt;
        if (cd_swell(0.5f, 0.3f + 0.5f * k, 5000)) {
            bb.swell_want = 0.0f;
            bb.swells++;
        }
    }
    if (bb.gust > 0.3f && (bb.knock_next -= dt * bb.gust) <= 0.0f) {
        float y = 40.0f + 50.0f * sc_frand(), x;
        bb.knock_next = 1.2f + 2.0f * sc_frand();
        i = (int)(sc_rnd() % (uint32_t)BB_NN);
        x = bb.nx[i] + bb.nlean[i] * ((float)BB_H - y) + bb.bend * 12.0f * (1.0f - y / (float)BB_H);
        if (cd_note(x * (1.0f / 240.0f), 0.3f + 0.4f * bb.gust, 900, 3)) {
            bb.knocks++;
            bb_blot(x, y, 5.0f, 0.4f, 2.0f);
            bb.kn_i = (int8_t)i;
            bb.kn_t = 0.8f;
        }
    }
}

static void bb_snow(float dt)
{
    int i, n = (int)((float)BB_NSN * bb.snow);
    for (i = 0; i < n; i++) {
        bb_flake_t *f = &bb.sn[i];
        f->y += dt * (6.0f + 10.0f * f->z);
        f->x += dt * (2.0f + 14.0f * bb.gust) * (0.4f + f->z) + dt * 6.0f * fm_sin_turns(bb.t * 0.2f + (float)i * 0.13f);
        if (f->y > bb_ground_at(f->x) + 12.0f * f->z || f->x > 245.0f) {
            bb.sn_in[i >> 3] |= (uint8_t)(1u << (i & 7));
            f->y = -2.0f;
            f->x = -10.0f + 240.0f * sc_frand();
        }
    }
    for (; i < BB_NSN; i++) {                         /* (one not falling: unseen till it next comes in from the top) */
        if (i < (int)bb.sn_n && (bb.sn_in[i >> 3] >> (i & 7) & 1)) {   /* the snow thinning: a flake in the air (one
                                                       * that was drawn: not a new picture's scattering) is not put out,
                                                       * it falls the rest of its way in a place of its own (the flake's
                                                       * own stays where it was for when it counts again: the same
                                                       * random numbers at the same times, the music's too) */
            bb.gx[i] = bb.sn[i].x;
            bb.gy[i] = bb.sn[i].y;
            bb.gh[i >> 3] |= (uint8_t)(1u << (i & 7));
        }
        bb.sn_in[i >> 3] &= (uint8_t)~(1u << (i & 7));
    }
    for (i = 0; i < BB_NSN; i++)
        if (bb.gh[i >> 3] >> (i & 7) & 1) {
            float z = bb.sn[i].z;
            bb.gy[i] += dt * (6.0f + 10.0f * z);
            bb.gx[i] += dt * (2.0f + 14.0f * bb.gust) * (0.4f + z) + dt * 6.0f * fm_sin_turns(bb.t * 0.2f + (float)i * 0.13f);
            if (bb.gy[i] > bb_ground_at(bb.gx[i]) + 12.0f * z || bb.gx[i] > 245.0f)
                bb.gh[i >> 3] &= (uint8_t)~(1u << (i & 7));   /* (landed, or blown out: gone, none comes in for it) */
        }
    bb.sn_n = (uint8_t)n;
}

static void bb_mix(void)
{
    fm_part_level(1, bb.kv[BB_K_NOTES]);
    fm_part_level(3, bb.kv[BB_K_NOTES]);
    fm_part_level(4, sc_bass_level(5, bb.kv[BB_K_NOTES]));
    fm_part_level(5, bb.kv[BB_K_NOTES]);
    cd_drone_level(bb.kv[BB_K_DRONE]);
    fm_bed(FM_BED_WIND, bb.kv[BB_K_WIND]);
    fm_bed(FM_BED_STREAM, bb.kv[BB_K_WATERIS] > 0 ? bb.kv[BB_K_WATER] : 0);
    if (bb.kv[BB_K_WATERIS] > 0)
        fm_bed_style(FM_BED_STREAM, bb.kv[BB_K_WATERIS] - 1);
}

static void bb_season(int m, int at_once)            /* the mood's season: there now, or gliding there (bb_step) */
{
    int i;
    bb.crk = BB_MOOD_CRANE[m];
    if (at_once) {
        bb.leafk = BB_MOOD_LEAF[m];
        bb.snow = BB_MOOD_SNOW[m];
        /* a scene starting is already this mood; a knob waits until the object fade has settled (bb_step) */
        if (m == 1 || m == 3 || m == 4)
            for (i = 0; i < BB_NLF; i++)
                bb.lf[i].t = -1.0f;
        if (m == 1 || m == 2 || m == 4)
            bb.cr_x = -1000.0f;
    }
    if (m == 1 && bb.st_next > 2.5f)
        bb.st_next = 2.5f;
    if (m == 2 && bb.lf_acc < 1.0f)
        bb.lf_acc = 1.0f;
    if (m == 3 && bb.cr_next > 2.0f)
        bb.cr_next = 2.0f;
}

static void bb_step(uint32_t dt_ms)
{
    float dt = (float)dt_ms * 0.001f, g = fm_minf(dt * (1.0f / 20.0f), 1.0f), gs = g;
    int i, m = sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD);
    bb.t = sc_clock(&bb.clk, dt);
    for (i = 0; i < BB_NBL; i++)
        if (bb.bl[i].t >= 0.0f && (bb.bl[i].t += dt) > bb.bl[i].life)
            bb.bl[i].t = -1.0f;
    bb.leafk += (BB_MOOD_LEAF[m] - bb.leafk) * g;
    /* The 20 s ease leaves the last flake in the air near 75 s, and it is still a ghost at 78 s.
     * Once fewer than eight remain and the snow is stopping, ease those off in about 4 s so each
     * one still has time to reach the ground. The leaves keep the 20 s ease. */
    if (BB_MOOD_SNOW[m] == 0.0f && bb.snow < 8.0f / (float)BB_NSN)
        gs = fm_minf(dt * (1.0f / 4.0f), 1.0f);
    bb.snow += (BB_MOOD_SNOW[m] - bb.snow) * gs;
    if (bb.hold < 0.0f) {
        float was = bb.day;
        bb.day += dt * (1.0f / 1800.0f);
        bb.day -= fm_floorf(bb.day);
        sc_glide_at(&bb.glide, bb.hold);
        if (bb.day < was) {
            sc_moon_repick(&bb.mn, 1.0f, bb.seed * 2654435761u + (uint32_t)(bb.t * 10.0f));
            cd_dawn();
        }
    } else {
        bb.day = sc_glide(&bb.glide, bb.day, bb.hold, dt);
    }
    sc_pic_step(&bb.pic, m, dt);
    bb_light();
    cd_step(dt_ms);
    bb_weather(dt);
    bb_leaves(dt);
    bb_stroke(dt);
    bb_cranes(dt);
    if (sc_pic_ease(bb.pic.u) >= 1.0f) {             /* leaves and cranes leave with the object fade, then stay gone */
        int b = (int)bb.pic.b;
        if (b == 1 || b == 3 || b == 4)
            for (i = 0; i < BB_NLF; i++)
                bb.lf[i].t = -1.0f;
        if (b == 1 || b == 2 || b == 4)
            bb.cr_x = -1000.0f;
    }
    bb_snow(dt);
    sc_tone(2, -0.3f + 1.3f * bb.gust + (bb.st_t >= 0.0f && bb.st_t < BB_ST_DRAW ? 0.4f : 0.0f));   /* (a gust, a stroke
                                                       * being drawn: the swell opens) */
    sc_tone(4, -0.3f + 0.8f * bb.gust - 0.4f * bb.snow);
    bb_palette();
}

/* the keys: a white one, a maple leaf lands there (its note, played); a black one, a stalk knocks (its note) */
SC_SMALL static void bb_key(int key, int on)
{
    static const uint8_t BK_W[FM_NBLACK] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 15};
    int b, i;
    if (!on)
        return;
    for (b = 0; b < FM_NBLACK; b++)
        if (BLACK_K[b] == key) {
            float pos = (float)b / (float)(FM_NBLACK - 1);
            if (sc_key_pic) {
                i = (int)(pos * (float)(BB_NN - 1) + 0.5f);
                bb_blot(bb.nx[i] + bb.nlean[i] * 70.0f + bb.bend * 6.0f, 70.0f, 6.0f, 0.5f, 2.5f);
                bb.kn_i = (int8_t)i;
                bb.kn_t = 0.8f;
            }
            cd_note_key(BB_KLO + BK_W[b], pos, 0.45f, 1400, 1, 0u);
            bb.keys++;
            return;
        }
    for (b = 0; b < FM_NWHITE; b++)
        if (WHITE_K[b] == key) {
            float x = 12.0f + 216.0f * (float)b / (float)(FM_NWHITE - 1);
            if (sc_key_pic) {
                for (i = 0; i < BB_NLF; i++)
                    if (bb.lf[i].t < -0.5f) {         /* (a leaf there on the ground) */
                        bb.lf[i].x = x;
                        bb.lf[i].y = bb_land_at(x, 6.0f);
                        bb.lf[i].z = 0.8f;
                        bb.lf[i].down = 1;
                        bb.lf[i].t = 0.0f;
                        break;
                    }
                bb_blot(x, bb_land_at(x, 6.0f), 7.0f, 0.55f, 2.5f);
            }
            cd_note_key(BB_KLO + b, x * (1.0f / 240.0f), 0.6f, 1400, 1, 0u);
            bb.keys++;
            return;
        }
}

/* ---------------------------------------------------------------- scene --- */
SC_SMALL static void bb_defaults(int16_t *kv)
{
    int i;
    for (i = 0; i < SC_NKNOB; i++)
        kv[i] = BB_KNOB[i][3];
}

SC_SMALL static void bb_clear(void)                   /* (the blots, the leaves, the stroke, the cranes: none) */
{
    int i;
    for (i = 0; i < BB_NBL; i++)
        bb.bl[i].t = -1.0f;
    for (i = 0; i < BB_NLF; i++)
        bb.lf[i].t = -1.0f;
    for (i = 0; i < BB_NSN; i++) {
        bb.sn[i].x = -10.0f + 250.0f * sc_frand();
        bb.sn[i].y = 130.0f * sc_frand();
        bb.sn[i].z = sc_frand();
    }
    memset(bb.sn_in, 255, sizeof bb.sn_in);           /* (the first scattering: seen where it is) */
    memset(bb.gh, 0, sizeof bb.gh);
    bb.sn_n = 0;
    bb.st_t = -1.0f;
    bb.cr_x = -1000.0f;
    bb.cr_next = 40.0f;                               /* (a new picture: the cranes not back at once) */
}

SC_SMALL static void bb_enter(uint32_t seed, int16_t *kv)
{
    int i, m;
    memset(&bb, 0, sizeof bb);
    bb.kv = kv;
    for (i = 0; i < SC_NKNOB; i++)
        if (BB_KNOB[i][1] > BB_KNOB[i][0] && (kv[i] < BB_KNOB[i][0] || kv[i] > BB_KNOB[i][1]))
            kv[i] = BB_KNOB[i][3];
    bb.seed = seed | 1u;
    bb_place();
    sc_moon_repick(&bb.mn, 1.0f, bb.seed * 2654435761u + 13u);
    sc_seed(bb.seed * 2654435761u + 11u);
    bb_clear();
    m = sc_mood_base(kv[BB_K_MOOD], BB_NMOOD);
    bb_season(m, 1);
    bb.hold = BB_MOOD_DAY[m];
    bb.day = bb.hold >= 0.0f ? bb.hold : 0.14f + 0.1f * (float)(seed % 100u) * 0.01f;   /* (Natural: an autumn morning) */
    sc_glide_at(&bb.glide, bb.hold);
    sc_pic_at(&bb.pic, m);
    r8_dark(BB_DARK);
    bb.st_next = 6.0f + 8.0f * sc_frand();
    bb.cr_next = 10.0f;
    bb.knock_next = 1.0f;
    bb.gust_was = 1.0f;
    bb_light();
    bb_palette();
    cd_init(seed);
    cd_activity((float)kv[BB_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[BB_K_ECHO] * 0.01f);
    cd_change_mode(m == 0);
    cd_tune(BB_SCALE, 0.0f);
    cd_range(BB_KLO, BB_KN);
    fm_part_patch(1, BB_TONE_SLOT[kv[BB_K_TONE] % BB_NTONE]);   /* the leaves landing */
    fm_part_patch(2, ZN_SOFT_SWELL);                  /* the drone, a stroke's long note: a swelling pad */
    fm_part_patch(3, FM_ENG_SLOT + FM_ES_STONE);      /* the stalks knocking, the cranes, a stroke's drip */
    fm_part_patch(4, FM_ENG_SLOT + FM_ES_ANALOG);     /* the bass, a gust's swell */
    fm_part_patch(5, ZN_DEEP_PAD);
    fm_part_release(1, 2000);
    fm_part_release(2, 4500);
    fm_part_release(3, 1500);
    fm_part_release(4, 5000);
    fm_part_release(5, 4000);
    bb_mix();
    cd_drone(1);
    fm_tape(0);
    fm_bed(FM_BED_RAIN, 0);
    fm_bed_mod(FM_BED_STREAM, 10);
    fm_bed_mod(FM_BED_WIND, 18);
    fm_bed_style(FM_BED_WIND, kv[BB_K_WINDIS]);
    cd_melody(kv[BB_K_PHRASE] == 1);
    cd_arc_amount((float)kv[BB_K_TIDE] * 0.01f);
    cd_depth_send(kv[BB_K_WARMTH]);
}

SC_SMALL static void bb_leave(void)
{
    cd_stop();
    fm_tape(0);
    fm_depth(0);
    r8_dark(0);
}

SC_SMALL static void bb_knob(int i, int32_t e)
{
    if (i == BB_K_MOOD) {
        int m = sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD), j;
        (void)e;
        for (j = 1; j < SC_NUSED; j++)
            if (j != BB_K_SPACE)
                bb_knob(j, 0);
        cd_change_mode(m == 0);
        cd_tune(BB_SCALE, 0.0f);
        bb.hold = BB_MOOD_DAY[m];
        bb_season(m, 0);
        return;
    }
    if (i == BB_K_SPACE) {
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)(e * sc_knob_mul));
        return;
    }
    if (i < 0 || i >= SC_NKNOB || BB_KNOB[i][1] <= BB_KNOB[i][0])
        return;
    if (i == BB_K_WINDIS)
        sc_air_wrap(&bb.kv[i], e);
    else if (i == BB_K_TONE || i == BB_K_WATERIS || i == BB_K_PHRASE)
        sc_knob_wrap(&bb.kv[i], e, BB_KNOB[i][0], BB_KNOB[i][1]);
    else
        sc_knob_turn(&bb.kv[i], e, BB_KNOB[i][0], BB_KNOB[i][1], BB_KNOB[i][2]);
    switch (i) {
    case BB_K_ACT: cd_activity((float)bb.kv[BB_K_ACT] * 0.01f); break;
    case BB_K_TONE: fm_part_patch(1, BB_TONE_SLOT[bb.kv[BB_K_TONE] % BB_NTONE]); break;
    case BB_K_NOTES: case BB_K_DRONE: case BB_K_WIND: case BB_K_WATER: case BB_K_WATERIS: bb_mix(); break;
    case BB_K_WINDIS: fm_bed_style(FM_BED_WIND, bb.kv[BB_K_WINDIS]); break;
    case BB_K_ECHO: cd_echo_amount((float)bb.kv[BB_K_ECHO] * 0.01f); break;
    case BB_K_WARMTH: cd_depth_send(bb.kv[BB_K_WARMTH]); break;
    case BB_K_PHRASE: cd_melody(bb.kv[BB_K_PHRASE] == 1); break;
    case BB_K_TIDE: cd_arc_amount((float)bb.kv[BB_K_TIDE] * 0.01f); break;
    default: break;                                   /* (Leaves, Gusts: read as the world goes) */
    }
}

SC_SMALL static void bb_knob_text(int i, char *name, char *val)
{
    static const char *const N[SC_NUSED] = {"Mood", "Activity", "Tone", "Space", "Notes", "Drone", "Wind", "Water",
                                            "Type", "Type", "Echo", "Warmth", "Leaves", "Gusts", "Phrase", "Tide"};
    static const char *const AIR[4] = {"Soft", "Breeze", "Breeze", "Insects"};
    static const char *const PHRASE[2] = {"Free", "Loops"};
    if (i < 0 || i >= SC_NUSED || (i != BB_K_SPACE && BB_KNOB[i][1] <= BB_KNOB[i][0])) {
        name[0] = val[0] = 0;
        return;
    }
    copy_str(name, N[i], 11);
    switch (i) {
    case BB_K_MOOD: copy_str(val, BB_MOOD_NAME[sc_mood_base(bb.kv[BB_K_MOOD], BB_NMOOD)], 11); break;
    case BB_K_TONE: copy_str(val, BB_TONE_NAME[bb.kv[BB_K_TONE] % BB_NTONE], 11); break;
    case BB_K_SPACE: itoa_u((uint32_t)proj.par[P_REVERB], val); break;
    case BB_K_WATERIS: copy_str(val, bb.kv[BB_K_WATERIS] ? SC_WATER_NAME[(bb.kv[BB_K_WATERIS] - 1) % FM_NWATER] : "Off", 11);
        break;
    case BB_K_WINDIS: copy_str(val, AIR[bb.kv[BB_K_WINDIS] & 3], 11); break;
    case BB_K_PHRASE: copy_str(val, PHRASE[bb.kv[BB_K_PHRASE] & 1], 11); break;
    default: itoa_u((uint32_t)bb.kv[i], val); break;
    }
}

SC_SMALL static void bb_regrow(uint32_t seed)         /* a new picture (PLAY): the day and the season go on */
{
    bb.seed = seed | 1u;
    bb_place();
    sc_moon_repick(&bb.mn, 1.0f, bb.seed * 2654435761u + 13u);
    bb_background();
    bb_clear();
}

SC_SMALL static void bb_mood_kv(int m, int16_t *kv)
{
    bb_defaults(kv);
    m = sc_mood_base(m, BB_NMOOD);
    kv[BB_K_MOOD] = (int16_t)m;
    sc_mood_set(kv, BB_MOODS[m], 5);
}
static const char *bb_mood_name(int m) { return BB_MOOD_NAME[sc_mood_base(m, BB_NMOOD)]; }

static const scene_t SCENE_BAMBOO = {"Grove", 5, bb_defaults, bb_enter, bb_leave, bb_background, bb_step, bb_draw,
                                     bb_key, bb_knob, bb_knob_text, bb_regrow, 1, 0, BB_NMOOD, bb_mood_kv, bb_mood_name};
