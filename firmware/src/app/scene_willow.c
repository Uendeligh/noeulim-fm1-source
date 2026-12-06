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
#define WO_SCALE SC_BRIGHT                             /* fixed per scene: mood changes hold the scene's key and scale */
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
    WO_C_ART = 132,    /* SC_ART_NC (48): 132..179, damchae background */
    WO_C_SPR = 180,    /* 7: 180..186, SC_SPR_WO_RIDER */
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
static const wo_key_t WO_KEYS[] = {   /* spring: ivory haze by day, apricot late, indigo ink at night */
    {0.00f, 0xE8E0D4u, 0x5A6478u, 0xE0C4B0u, 0x2A3240u, 0xC87860u, 110, 70, 140, 120},
    {0.08f, 0xF3EBDDu, 0xA0A8B4u, 0xE8E6D4u, 0x2C3238u, 0xC88068u, 30, 30, 90, 0},
    {0.25f, 0xF4F0E6u, 0xA8B0B8u, 0xF2EEE4u, 0x2C3238u, 0xC07058u, 20, 10, 70, 0},
    {0.40f, 0xF0E8D8u, 0x9A9AA8u, 0xE8D4BCu, 0x2A3240u, 0xC07058u, 26, 40, 110, 0},
    {0.48f, 0xEAD8C4u, 0x6E7084u, 0xE6CEBAu, 0x2A3240u, 0xC07860u, 70, 60, 220, 0},
    {0.56f, 0xD4CCC6u, 0x4A5468u, 0xC4A8A8u, 0x242C40u, 0xB07060u, 150, 110, 180, 80},
    {0.66f, 0xD0CECAu, 0x323C54u, 0x6E8098u, 0x1E2638u, 0xA07068u, 205, 175, 40, 220},
    {0.75f, 0xCCC8CCu, 0x2A3448u, 0x5C6C84u, 0x1E2638u, 0x906860u, 220, 195, 0, 255},
    {0.92f, 0xD4D2CEu, 0x3A4458u, 0x7A8498u, 0x242C40u, 0xA87870u, 200, 150, 60, 190},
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
    sc_pic_t pic;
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
        float v = (float)i / (float)(WO_NB - 1), tw = sc_tw4(0.7f + 0.2f * fm_sin_turns(wo.t * 0.23f + (float)i * 0.37f) +
                                                              0.1f * fm_sin_turns(wo.t * 0.61f + (float)i * 0.83f));   /* (4-step quantized) */
        c = r8_mix(paper, r8_mix(top, hor, v), ta + (ha - ta) * v);
        band[i] = c;
        r8_pal_set(WO_C_SKY + i * 2, c);
        r8_pal_set(WO_C_SKY + i * 2 + 1, r8_mix(c, ink, 0.05f));
        r8_pal_set(WO_C_STAR + i, r8_mix(c, lit, st * tw * (v < 0.8f ? 0.85f : 0.35f)));
    }
    base = r8_mix(paper, band[WO_NB - 1], 0.45f + 0.55f * st);   /* (the land's paper: the haze's colour only a little by
                                                       * day, the night's wash at night) */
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
    {
        /* Natural keeps today's wash; a calm morning hazes the far ridge only. Named hours are absolute:
         * ivory morning, milky hanji noon, apricot afternoon, indigo moon. The rider's ink is not the mid bank. */
        static const float SPR_W[4] = {0.16f, 0.28f, 0.22f, 0.08f};
        static const float SPR_N[4] = {0.02f, 0.04f, 0.14f, 0.52f};
        static const sc_bank_t WO_BANK[4] = {
            { 0xF3EBDDu, 0xD8E0D0u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.20f, 0.14f, 0.10f, 0.08f, 0.06f}, {0.02f, 0.02f, 0.01f, 0.0f, 0.0f} },
            { 0xF4F0E6u, 0xF4F0E6u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.28f, 0.32f, 0.18f, 0.12f, 0.04f}, {0.02f, 0.02f, 0.01f, 0.0f, 0.0f} },
            { 0xE6CEBAu, 0xD4C0A4u, 0x2A3246u, 0xE0703Cu, 0x2A3246u,
              {0.28f, 0.22f, 0.16f, 0.10f, 0.08f}, {0.18f, 0.14f, 0.10f, 0.06f, 0.04f} },
            { 0x6E8098u, 0x5C6C84u, 0x1E2638u, 0xE0703Cu, 0x1E2638u,
              {0.14f, 0.10f, 0.08f, 0.06f, 0.0f}, {0.56f, 0.50f, 0.44f, 0.32f, 0.10f} },
        };
        uint32_t wash_rgb = r8_mix(hor, red, 0.16f * glow), far_rgb = r8_mix(hor, paper, 0.4f),
                 night_rgb = r8_mix(top, 0x1E2638u, 0.45f);
        float day_k = 1.0f - st, ng_amt = 0.58f * st, haze = 0.0f, calm, sw, sn;
        sc_bank_t nat, ba, bb, bo;
        calm = wo.kv ? 1.0f - (float)wo.kv[WO_K_WIND] * 0.01f : 0.5f;
        if (st < 0.3f)
            haze = 0.4f + 0.6f * calm;
        nat.wash = wash_rgb;
        nat.far = far_rgb;
        nat.night = night_rgb;
        nat.acc_w = wash_rgb;
        nat.acc_n = night_rgb;
        nat.w[0] = (0.06f + 0.12f * ha + 0.10f * glow) * day_k;
        nat.w[1] = (0.08f + 0.18f * haze) * day_k;
        nat.w[2] = (0.05f + 0.08f * ha + 0.06f * glow) * day_k;
        nat.w[3] = (0.04f + 0.04f * glow) * day_k;
        nat.w[4] = 0.0f;
        nat.n[0] = ng_amt;
        nat.n[1] = ng_amt;
        nat.n[2] = ng_amt * 0.88f;
        nat.n[3] = ng_amt * 0.60f;
        nat.n[4] = ng_amt * 0.35f;
        sc_bank_sel(&ba, (int)wo.pic.a, &nat, WO_BANK);
        sc_bank_sel(&bb, (int)wo.pic.b, &nat, WO_BANK);
        sc_bank_blend(&bo, &wo.pic, &ba, &bb);
        sc_bank_apply(4, WO_C_ART, &bo);
        sc_pic_pair(&wo.pic, (0.05f + 0.08f * ha + 0.08f * glow) * day_k, ng_amt * 0.80f, SPR_W, SPR_N, &sw, &sn);
        sc_spr_pal(SC_SPR_WO_RIDER, WO_C_SPR, bo.wash, sw, bo.night, sn, 0);
    }
    r8_pal_commit(0xFFFFFFu, 0, 0);
    r8_pal_commit_range_ex(WO_C_ART + SC_ART_BANK0[SC_L_ACC], SC_ART_BANKN[SC_L_ACC], 0xFFFFFFu, 0, 0, 0);
}

/* the picture's own places, aligned to the damchae right-side willow and path */
SC_SMALL static void wo_place(void)
{
    uint32_t h = wo.seed * 2654435761u;
    int32_t x;
    wo.side = 1;
    wo.path0 = 92.0f + (float)(h >> 3 & 7u);
    wo.path1 = wo.path0 + 22.0f + (float)((h >> 7 & 15u) * 3u / 4u);
    for (x = 0; x < WO_W; x++)
        wo.gtop[x] = (uint8_t)fm_minf(wo_path_at((float)x) - 4.0f - 3.0f * sc_noise2((float)x * 0.05f, 1.0f, 160, wo.seed),
                                      (float)(WO_H - 1));
    wo.tx = (int16_t)(176 + (int)(h >> 12 & 15u));
    wo.ty = (int16_t)(wo.gtop[wo.tx] + 2);
    wo.th = (int16_t)(76 + (int)(h >> 17 & 15u));
}

/* the right-side willow's perches and hanging strands (positions only; the trunk is in the damchae art) */
SC_SMALL static void wo_willow(void)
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
    for (i = 0; i < 6; i++) {
        float a = -0.85f + 1.7f * (float)i / 5.0f, len = h * (0.32f + 0.14f * sc_frand()),
              ex = cx[3] + a * len * 0.9f, ey = cy[3] - len * (0.95f - 0.35f * a * a);
        if (i < WO_NP) {
            wo.px[i] = cx[3] + (ex - cx[3]) * 0.92f;
            wo.py[i] = cy[3] + (ey - cy[3]) * 0.92f - 1.0f;
        }
    }
    for (i = 0; i < WO_NS; i++) {
        float a = -0.95f + 1.9f * sc_frand(), u = 0.35f + 0.65f * sc_frand(), len = h * (0.36f + 0.1f * sc_frand());
        wo.sx[i] = (int16_t)(cx[3] + a * len * 0.9f * u);
        wo.sy[i] = (int16_t)(cy[3] - len * (0.95f - 0.35f * a * a) * u);
        wo.sl[i] = (int16_t)(12.0f + 34.0f * sc_frand() * (1.0f - 0.4f * fm_fabsf(a)));
    }
    sc_rnd_state = keep;
}

SC_SMALL static void wo_background(void)
{
    sc_art_decode(4, r8_bg.px, WO_C_ART);
    wo_willow();
}

static void wo_put(int32_t x, int32_t y, float d)    /* ink d at (x, y) on the frame */
{
    uint8_t *p;
    if (x < 0 || x >= WO_W || y < 0 || y >= WO_H)
        return;
    p = r8_fb.px + y * WO_W + x;
    if (*p >= WO_C_ART && *p < WO_C_ART + SC_ART_NC)
        *p = sc_ink_art(*p, d, x, y, WO_C_ART, wo.seed);
    else if (d > 0.35f)
        sc_ink(p, x, y, d, WO_C_INK, WO_NI, wo.seed);
}

/* sun and moon over the upper open-sky paper (r8_bg.px >= WO_C_ART + 30) */
static void wo_sun(float cx, float cy, float r, float fl, int32_t ymax)
{
    float ry = r * fl;
    int32_t x, y, ix = (int32_t)cx, iy = (int32_t)cy;
    for (y = (int32_t)(cy - ry) - 1; y <= (int32_t)(cy + ry) + 1 && y < ymax && y < WO_H; y++)
        for (x = ix - (int32_t)r - 1; x <= ix + (int32_t)r + 1; x++) {
            float dx = ((float)x + 0.5f - cx) / r, dy = ((float)y + 0.5f - cy) / ry, e = dx * dx + dy * dy;
            int32_t t;
            if (y < 0 || x < 0 || x >= WO_W || e >= 1.08f || sc_art_layer(r8_bg.px[y * WO_W + x], WO_C_ART) != SC_L_SKY)
                continue;
            e += 0.14f * (sc_noise2((float)(x - ix) * 0.45f, (float)(y - iy) * 0.45f, 106, wo.seed) - 0.5f);
            if (e >= 1.0f)
                continue;
            t = (int32_t)(sc_noise2((float)(x - ix) * 0.3f, (float)(y - iy) * 0.3f, 107, wo.seed) * 4.0f * 16.0f);
            t = (t >> 4) + sc_mott(x - ix, y - iy, t & 15, wo.seed);
            r8_fb.px[y * WO_W + x] = (uint8_t)(e > 0.82f ? WO_C_SUN : WO_C_SUN + 1 + (t > 4 ? 4 : t));
        }
}

static float wo_moon(void)
{
    int32_t ox = (int32_t)wo.moon_x - SC_MST / 2, oy = (int32_t)wo.moon_y - SC_MST / 2, x, y;
    uint32_t on = 0, seen = 0;
    if (sc_mst_r != wo.mn.r || sc_mst_off != wo.mn.off || sc_mst_side != wo.mn.side || sc_mst_seed != wo.seed)
        sc_moon_stamp(&wo.mn, wo.seed);
    for (y = oy < 0 ? 0 : oy; y < oy + SC_MST && y < WO_H; y++) {
        const uint8_t *st = sc_mst + (y - oy) * SC_MST;
        for (x = ox < 0 ? 0 : ox; x < ox + SC_MST && x < WO_W; x++) {
            uint8_t v = st[x - ox];
            if (!v)
                continue;
            on += v < 3;
            if (sc_art_layer(r8_bg.px[y * WO_W + x], WO_C_ART) != SC_L_SKY)
                continue;
            if (v < 3) {
                r8_fb.px[y * WO_W + x] = (uint8_t)(WO_C_MOON + v - 1);
                seen++;
            } else {
                r8_fb.px[y * WO_W + x] = (uint8_t)(WO_C_HALO + v - 3);
            }
        }
    }
    return on ? (float)seen / (float)on : 0.0f;
}

static void wo_bird_draw(const wo_bird_t *b, int sing)   /* 뚜렷한 주홍·금빛 꾀꼬리 (8x6 px, 3프레임 날갯짓) */
{
    int32_t x = (int32_t)b->x, y = (int32_t)b->y, k, f = b->fly >= 0.0f ? (b->tx > b->fx ? 1 : -1) : (x < wo.tx ? 1 : -1);
    uint8_t acc = (uint8_t)(WO_C_ART + SC_ART_BANK0[SC_L_ACC] + 1);
    uint8_t acc2 = (uint8_t)(WO_C_ART + SC_ART_BANK0[SC_L_ACC] + 2);
    if (b->fly >= 0.0f) {                             /* 비행: 3프레임 날갯짓 (위/중간/아래) + 8x6 실루엣 */
        static const int8_t WY[3][5] = {
            { 0, -1, -2, -3, -3 },                    /* 날개 위로 */
            { 0,  0, -1, -1,  0 },                    /* 수평 활공 */
            { 0,  1,  2,  3,  2 },                    /* 날개 아래로 */
        };
        int wf = (int)(wo.t * 10.0f) % 3;
        if (wf < 0)
            wf += 3;
        for (k = -4; k <= 4; k++) {
            int32_t ak = k < 0 ? -k : k;
            int32_t wy = y + (int32_t)WY[wf][ak];
            wo_put(x + k, wy, ak <= 2 ? 0.95f : 0.78f);
            if (ak <= 2)
                wo_put(x + k, wy + 1, 0.7f);
        }
        r8_pset(&r8_fb, x - f, y, acc);
        r8_pset(&r8_fb, x, y, acc2);
        r8_pset(&r8_fb, x + f, y, acc);
        r8_pset(&r8_fb, x, y + 1, acc);
        r8_pset(&r8_fb, x + 2 * f, y - 1, acc2);      /* 머리 */
        wo_put(x + 3 * f, y - 1, 0.95f);              /* 부리 */
        wo_put(x - 2 * f, y + 1, 0.85f);              /* 꼬리 */
        wo_put(x - 3 * f, y + 2, 0.7f);
        return;
    }
    y -= sing && ((int32_t)(wo.t * 7.0f) & 1);        /* 노래할 때 까딱임 */
    for (k = -2; k <= 2; k++) {                       /* 금빛·주홍 몸통 (8x6 px) */
        r8_pset(&r8_fb, x + k, y, k == 0 ? acc2 : acc);
        if (k >= -1 && k <= 2)
            r8_pset(&r8_fb, x + k, y - 1, k == 1 ? acc2 : acc);
        if (k >= -2 && k <= 1)
            r8_pset(&r8_fb, x + k, y + 1, acc);
    }
    /* 검은 날개 깃 & 등선 */
    wo_put(x - 2 * f, y, 0.95f);
    wo_put(x - f, y, 0.95f);
    wo_put(x - 2 * f, y + 1, 0.9f);
    /* 머리·눈·부리 */
    r8_pset(&r8_fb, x + 2 * f, y - 2, acc2);
    r8_pset(&r8_fb, x + f, y - 2, acc);
    wo_put(x + 2 * f, y - 2, 0.35f);
    wo_put(x + 3 * f, y - 2, 0.95f);
    if (sing)
        wo_put(x + 4 * f, y - 3, 0.85f);
    /* 긴 꼬리 */
    wo_put(x - 3 * f, y + 1, 0.9f);
    wo_put(x - 4 * f, y + 2, 0.8f);
    wo_put(x - 5 * f, y + 3, 0.6f);
}

static void wo_draw(void)
{
    float w0 = sc_pic_w(&wo.pic, 0), w1 = sc_pic_w(&wo.pic, 1), w2 = sc_pic_w(&wo.pic, 2);
    float w3 = sc_pic_w(&wo.pic, 3), w4 = sc_pic_w(&wo.pic, 4);
    float nat_haze = (wo.night < 0.25f && wo.day >= 0.22f && wo.day <= 0.42f) ? 1.0f : 0.0f;
    float nat_night = wo.night > 0.5f ? 1.0f : 0.0f;
    float night_w = w4 + w0 * nat_night;
    float hstr = 0.95f * w2 + 0.55f * nat_haze * w0;
    int32_t i, k;
    r8_copy(&r8_fb, &r8_bg);
    if (wo.night > 0.25f) {                           /* 밤하늘 반짝이는 별 (SKY 영역, 달 원판 바깥) */
        for (i = 0; i < 28; i++) {
            uint32_t h = sc_hash(i, 19, 167, wo.seed);
            int32_t sx = (int32_t)(h % (uint32_t)WO_W);
            int32_t sy = (int32_t)((h >> 8) % (uint32_t)(WO_HY - 4));
            float mdx = (float)sx - wo.moon_x, mdy = (float)sy - wo.moon_y;
            int32_t band;
            if (sc_art_layer(r8_bg.px[sy * WO_W + sx], WO_C_ART) != SC_L_SKY)
                continue;
            if (wo.moon_up > 0.05f && mdx * mdx + mdy * mdy < 225.0f)
                continue;
            band = (sy * (WO_NB - 1)) / WO_HY;
            if (band < 0) band = 0;
            if (band >= WO_NB) band = WO_NB - 1;
            r8_fb.px[sy * WO_W + sx] = (uint8_t)(WO_C_STAR + band);
            if ((h >> 28) == 0u && sx + 1 < WO_W && sc_art_layer(r8_bg.px[sy * WO_W + sx + 1], WO_C_ART) == SC_L_SKY)
                r8_fb.px[sy * WO_W + sx + 1] = (uint8_t)(WO_C_STAR + band);
        }
    }
    if (wo.sun_e > -0.25f)
        wo_sun((float)(wo.side > 0 ? 64 : 176), (float)WO_HY - 6.0f - wo.sun_e * 50.0f, 10.0f,
               0.82f + 0.18f * sc_smooth(wo.sun_e * 6.0f), 64);
    if (wo.moon_up > 0.0f)
        wo.moon_seen = wo_moon();
    if (hstr > 0.04f) {                               /* 원경 아지랑이 안개 띠 (2겹, SKY/FAR 위 · MID/NEAR 뒤) */
        static const int16_t HY0[2] = {34, 56};
        static const int16_t HH[2] = {14, 15};
        static const float HSPD[2] = {2.4f, 3.8f};
        int32_t b, x, y;
        for (b = 0; b < 2; b++) {
            float drift = wo.t * HSPD[b];
            uint8_t hcol = (uint8_t)(WO_C_SKY + 24 + b * 2);
            for (y = HY0[b]; y < HY0[b] + HH[b] && y < WO_HY; y++) {
                float vy = (float)(y - HY0[b]) / (float)HH[b];
                float env = fm_sin_turns(vy * 0.5f);
                for (x = 0; x < WO_W; x++) {
                    int lay = sc_art_layer(r8_bg.px[y * WO_W + x], WO_C_ART);
                    float nv;
                    int32_t thr;
                    if (lay >= SC_L_MID)
                        continue;
                    nv = sc_noise2(((float)x - drift) * 0.026f + (float)b * 4.7f, (float)y * 0.14f + (float)b * 2.9f, 168, wo.seed);
                    if (nv < 0.38f)
                        continue;
                    thr = (int32_t)((nv - 0.38f) * 2.1f * env * hstr * 16.0f);
                    if (thr > 13) thr = 13;
                    if (thr > 0 && sc_mott(x, y, thr, wo.seed + (uint32_t)b))
                        r8_fb.px[y * WO_W + x] = hcol;
                }
            }
        }
    }
    {                                                 /* 나귀 탄 선비 (Haze·Night 숨김, Dusk 좌측 귀가) */
        float rider_w = 1.0f - w2 - night_w;
        int rstep, rfr, ry;
        if (rider_w < 0.0f)
            rider_w = 0.0f;
        rstep = (int)(wo.step * 2.5f);
        rfr = wo.stop > 0.0f ? 4 : (rstep & 3);
        ry = (int)wo_path_at(wo.rx) - 30 + (wo.stop > 0.0f ? 0 : ((rstep & 1) ? -1 : 0));
        ry += (int)((1.0f - rider_w) * 8.0f);
        if (rider_w > 0.12f && wo.rx > -36.0f && wo.rx < 245.0f)
            sc_spr_draw(SC_SPR_WO_RIDER, rfr, (int)wo.rx, ry, WO_C_SPR, wo.rdir < 0, SC_L_MID, WO_C_ART);
    }
    {                                                 /* 버들 실가지 (무드별 진폭·속도 차별화) */
        float nsw = nat_haze > 0.5f ? 1.25f : nat_night > 0.5f ? 0.55f : 1.0f;
        float sw_mul = 0.55f * w1 + 1.65f * w2 + 0.72f * w3 + 0.45f * w4 + nsw * w0;
        float tf = 1.22f * w2 + 0.55f * w3 + 0.45f * w4 + w0 + w1;
        for (i = 0; i < WO_NS; i++) {
            float ph = (float)(i & 3) * 0.05f - (float)wo.sx[i] * 0.011f,
                  sw = (wo.sway * (0.65f + 0.45f * fm_sin_turns(wo.t * 0.16f * tf + ph)) +
                        1.2f * fm_sin_turns(wo.t * 0.24f * tf + ph * 1.7f)) * sw_mul;
            int32_t n = wo.sl[i];
            float out = wo.sx[i] < wo.tx ? -1.0f : 1.0f;
            for (k = 0; k < n; k++) {
                float u = (float)k / (float)n;
                int32_t x = wo.sx[i] + (int32_t)(sw * u * u * 11.5f + out * 4.5f * fm_sqrtf(u)), y = wo.sy[i] + k;
                if (((sc_hash(i, k, 162, wo.seed) >> 29) == 0) && k > 2)
                    continue;
                wo_put(x, y, 0.28f + 0.18f * (1.0f - u));
                if ((k % 3) == 1) {
                    int32_t ld = (i & 1) ? 1 : -1;
                    wo_put(x + ld, y + 1, 0.26f);
                    wo_put(x + 2 * ld, y + 1, 0.18f);
                }
            }
        }
    }
    {                                                 /* 화면을 가로질러 흩날리는 버들잎 (Haze 12장, Morning/Dusk 소수, Night 0) */
        float leaf_n = 12.0f * w2 + 3.0f * w1 + 3.0f * w3 +
                       w0 * (nat_night > 0.5f ? 0.0f : nat_haze > 0.5f ? 10.0f : wo.sway > 1.5f ? 12.0f : 6.0f);
        int32_t nl = (int32_t)(leaf_n + 0.5f);
        uint8_t lcol = (uint8_t)(WO_C_ART + SC_ART_BANK0[SC_L_NEAR] + 7);
        for (i = 0; i < nl; i++) {
            float spd = (0.11f * w2 + 0.09f * (1.0f - w2)) + 0.015f * (float)(i % 4) + 0.03f * wo.gust;
            float c = wo.t * spd + (float)i * 0.19f, u = c - fm_floorf(c);
            uint32_t h = sc_hash(i, (int32_t)fm_floorf(c), 164, wo.seed);
            int32_t s = (int32_t)(h % (uint32_t)WO_NS);
            int32_t x = wo.sx[s] - (int32_t)(u * (140.0f + (float)(h >> 8 & 63u)));
            int32_t y = wo.sy[s] + wo.sl[s] / 3 + (int32_t)(u * (36.0f + (float)(h >> 14 & 31u)) +
                        6.0f * fm_sin_turns(u * 2.5f + (float)i * 0.31f));
            int32_t tilt = ((int32_t)(wo.t * 4.0f) + i) & 1 ? 1 : -1;
            if (x >= 1 && x < WO_W - 2 && y >= 1 && y < WO_H - 2) {
                r8_fb.px[y * WO_W + x] = lcol;
                r8_fb.px[(y + tilt) * WO_W + x + 1] = lcol;
                wo_put(x - 1, y - tilt, 0.55f);
            }
        }
    }
    if (night_w <= 0.65f) {                           /* Night hides the birds and their rings as it settles */
        for (i = 0; i < WO_NRING; i++)                /* 노래할 때 2겹 주홍 동심원 음파 고리 */
            if (wo.rg[i].t >= 0.0f) {
                float u = 1.0f - wo.rg[i].t * (1.0f / 1.5f), r0 = 4.0f + 26.0f * (1.0f - u * u);
                int32_t tone = (int32_t)(wo.rg[i].t * 2.66f), ring;
                for (ring = 0; ring < 2; ring++) {
                    float r = ring == 0 ? r0 : r0 * 0.58f;
                    float n = 14.0f + r * 6.5f;
                    int32_t rt = tone + ring;
                    if (ring == 1 && wo.rg[i].t < 0.25f)
                        continue;
                    if (rt > 3) rt = 3;
                    for (k = 0; k < (int32_t)n; k++) {
                        float a = (float)k / n;
                        int32_t x = (int32_t)(wo.rg[i].x + r * fm_sin_turns(a + 0.25f)),
                                y = (int32_t)(wo.rg[i].y + r * 0.8f * fm_sin_turns(a));
                        if (x >= 0 && x < WO_W && y >= 0 && y < WO_H && (ring == 0 || (k & 1)))
                            r8_fb.px[y * WO_W + x] = (uint8_t)(WO_C_SONG + rt);
                    }
                }
            }
        for (i = 0; i < 2; i++)
            wo_bird_draw(&wo.b[i], wo.rg[i].t >= 0.0f && wo.rg[i].t < 0.5f);
    }
    for (i = 0; i < WO_NBL; i++) {
        const wo_blot_t *b = &wo.bl[i];
        float k2;
        if (b->t < 0.0f)
            continue;
        k2 = b->t / b->life;
        sc_blot_art(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k2) * 1.4f)), 0.5f, b->amt * (1.0f - k2) * (1.0f - k2),
                    b->salt, WO_C_ART, wo.seed);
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
    int i, m = wo.kv ? sc_mood_base(wo.kv[WO_K_MOOD], WO_NMOOD) : 0;
    float rate = (0.3f + 0.014f * (float)wo.kv[WO_K_BIRDS]) * (0.4f + 0.012f * (float)wo.kv[WO_K_ACT]) *
                 (m == 1 ? 1.35f : 1.0f);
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
        if (m == 3 || m == 4 || wo.night > 0.5f || wo.kv[WO_K_BIRDS] == 0)
            continue;                                 /* (Dusk: perched resting; Night: asleep) */
        if ((b->sing_next -= dt * rate) > 0.0f)
            continue;
        b->sing_next = 6.0f + 8.0f * sc_frand();
        if (sc_frand() < (m == 1 ? 0.35f : 0.2f)) {   /* now and then it flies to another perch instead */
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
    int m = wo.kv ? sc_mood_base(wo.kv[WO_K_MOOD], WO_NMOOD) : 0;
    if (m == 2 || m == 4)                             /* Haze: 선비 휴식, Night: 잠듦 */
        return;
    if (wo.rx < -40.0f) {
        if ((wo.ride_next -= dt) > 0.0f || wo.night > 0.4f)
            return;
        wo.rdir = m == 3 ? -1 : m == 1 ? 1 : (int8_t)((sc_rnd() & 1u) ? 1 : -1);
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
    wo.rx += (float)wo.rdir * dt * (m == 3 ? 2.4f : 4.0f);
    wo.step += dt;
    if ((wo.bell_next -= dt) <= 0.0f) {
        wo.bell_next = 2.2f + 1.6f * sc_frand();
        if (cd_note(wo.rx * (1.0f / 240.0f), 0.3f, 1600, 3))
            wo.bells++;
    }
    if (wo.rx < -30.0f || wo.rx > (float)WO_W + 30.0f) {   /* gone on his way */
        wo.rx = -100.0f;
        wo.ride_next = (m == 1 || m == 3) ? (12.0f + 16.0f * sc_frand()) : (40.0f + 50.0f * sc_frand());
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
    sc_pic_step(&wo.pic, sc_mood_base(wo.kv[WO_K_MOOD], WO_NMOOD), dt);
    wo_light();
    cd_step(dt_ms);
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
    wo_willow();                                      /* (the perches, before its first picture) */
    wo_clear();
    m = sc_mood_base(kv[WO_K_MOOD], WO_NMOOD);
    wo.hold = WO_MOOD_DAY[m];
    wo.day = wo.hold >= 0.0f ? wo.hold : 0.12f + 0.1f * (float)(seed % 100u) * 0.01f;   /* (Natural: a spring morning) */
    sc_glide_at(&wo.glide, wo.hold);
    sc_pic_at(&wo.pic, m);
    sc_seed(wo.seed * 2654435761u + 11u);
    r8_dark(WO_DARK);
    wo.rdir = 1;
    wo.rx = 26.0f;
    wo.bell_next = 1.5f;
    wo.pace = 1.0f;
    wo.rest = 0.0f;
    wo.ride_next = 4.0f + 6.0f * sc_frand();
    wo.owl_next = 6.0f;
    wo.gust_was = 1.0f;
    wo_light();
    wo_palette();
    cd_init(seed);
    cd_activity((float)kv[WO_K_ACT] * 0.01f);
    cd_echo_amount((float)kv[WO_K_ECHO] * 0.01f);
    cd_change_mode(m == 0);
    cd_tune(WO_SCALE, 0.0f);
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
        cd_change_mode(m == 0);
        cd_tune(WO_SCALE, 0.0f);
        wo.hold = WO_MOOD_DAY[m];
        if (m == 2 || m == 4) {
            wo.rx = -100.0f;
            wo.stop = 0.0f;
        } else if (m == 3) {
            wo.rdir = -1;
            if (wo.rx < -40.0f) {
                wo.rx = (float)WO_W - 12.0f;
                wo.pace = 1.0f;
                wo.stop = 0.0f;
                wo.bell_next = 1.5f;
            }
        } else if (m == 1 && wo.rx < -40.0f) {
            wo.ride_next = fm_minf(wo.ride_next, 2.0f);
        }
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
