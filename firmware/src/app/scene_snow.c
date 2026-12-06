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
#define SN_SCALE SC_BRIGHT                             /* fixed per scene: mood changes hold the scene's key and scale */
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
    SN_C_ART = 200,    /* SC_ART_NC (48): 200..247, 수묵담채 배경 */
    SN_C_SPR = 248,    /* 7: 248..254, SC_SPR_SNOW_BERRY */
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
 * painting: the sky washed in pale grey and indigo, the snow left as the paper; a low sun; at night a blue-grey
 * ink lies over the sky and, more lightly, over the snow (the moon lights it again) */
typedef struct {
    float day;
    uint32_t paper, top, hor, ink, red, grey;         /* the paper; the wash overhead, its color at the horizon; the
                                                       * ink; the sun's red; a snow sky's grey */
    uint8_t top_amt, hor_amt, sun, stars, land;       /* how much wash overhead, at the horizon; how strong the sun's
                                                       * red; the stars (the night); the night's wash on the snow */
} sn_key_t;
static const sn_key_t SN_KEYS[] = {
    {0.00f, 0xE8E4DCu, 0x5A6880u, 0xE0C4B4u, 0x2A3240u, 0xC87860u, 0xA0A6AEu, 110, 80, 150, 60, 70},
    {0.08f, 0xF0EEE8u, 0x8A98A8u, 0xE6E2DCu, 0x2A3038u, 0xC88068u, 0xB4B8C0u, 50, 20, 90, 0, 0},
    {0.25f, 0xF3F2ECu, 0x96A4B4u, 0xEAEAE6u, 0x2C3238u, 0xC47058u, 0xC5CDD4u, 45, 12, 80, 0, 0},
    {0.40f, 0xE8E6E2u, 0x8A909Au, 0xD8D4CCu, 0x2C3238u, 0xC07058u, 0xB8BEC4u, 50, 30, 130, 0, 5},
    {0.46f, 0xE4E0D8u, 0x7A8494u, 0xD4C8B8u, 0x2A3240u, 0xB86858u, 0xA8B0B8u, 60, 60, 200, 0, 15},
    {0.50f, 0xDCD8D4u, 0x6A7488u, 0xC8B8A8u, 0x2A3240u, 0xB06058u, 0x9AA4B0u, 85, 85, 240, 0, 35},
    {0.545f, 0xD4D8E0u, 0x4A5A74u, 0x6E8098u, 0x242C40u, 0xA07068u, 0x8A96A8u, 170, 120, 60, 40, 110},
    {0.64f, 0xD0D4DCu, 0x323C52u, 0x5C6C84u, 0x1E2638u, 0x906860u, 0x6A7484u, 215, 175, 0, 230, 150},
    {0.75f, 0xCCC8D0u, 0x2A3448u, 0x5A6A80u, 0x1E2638u, 0x906860u, 0x5C6878u, 225, 190, 0, 255, 160},
    {0.92f, 0xD4D4D8u, 0x3A4458u, 0x6A7084u, 0x242C40u, 0xA07068u, 0x707888u, 200, 150, 40, 190, 130},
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
    sc_pic_t pic;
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
    float berry_t;                                    /* ACC berry pulse after chime (s left) */
    float clump_next;
    sn_clump_t cl[SN_NCLUMP];
    sn_blot_t bl[SN_NBL];
    int16_t bed_sent;                                 /* the wind's level last sent */
    uint32_t flakes, clumps, keys;                    /* (counted, for the tests) */
} sn;

/* ---------------------------------------------------------------- picture --- */

static int sn_eff_mood(void)
{
    int m = sc_mood_base(sn.kv[SN_K_MOOD], SN_NMOOD);
    if (m != 0)
        return m;
    if (sn.gust > 0.52f && sn.veil > 0.50f)
        return 3;
    if (sn.night > 0.55f && sn.veil < 0.35f)
        return 4;
    if (sn.day >= 0.49f && sn.day <= 0.62f)
        return 2;
    return 1;
}

/* the colors now: the keyframes either side of the day, mixed, then the weather over them */
static void sn_palette(void)
{
    const sn_key_t *a = &SN_KEYS[SN_NKEY - 1], *b = &SN_KEYS[0];
    float da = a->day - 1.0f, db = b->day, u, ta, ha, sa, st, la, v = sn.veil, mo = sn.moon_up, hz, wash_amt, night_amt;
    uint32_t paper, top, hor, ink, red, grey, lit, land, inkv, band[SN_NB], c, wash_rgb, night_rgb, art_sky;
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
        float w = (float)i / (float)(SN_NB - 1), tw = sc_tw4(0.7f + 0.2f * fm_sin_turns(sn.t * 0.21f + (float)i * 0.41f) +
                                                             0.1f * fm_sin_turns(sn.t * 0.37f + (float)i * 0.73f));   /* (4-step quantized) */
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
    wash_rgb = grey;                                  /* 흐림/눈안개 바림 */
    wash_amt = v * 0.30f;
    night_rgb = r8_mix(top, hor, 0.35f);              /* 푸른 저녁/밤 색조 */
    night_amt = la * (0.56f - 0.14f * mo);
    art_sky = r8_mix(r8_mix(0xEDE6DCu, wash_rgb, wash_amt), night_rgb, night_amt);
    r8_pal_set(SN_C_SUN, r8_mix(r8_mix(art_sky, red, sa), 0x902418u, 0.2f * sa));
    for (j = 0; j < 5; j++)
        r8_pal_set(SN_C_SUN + 1 + j, r8_mix(art_sky, r8_mix(red, paper, 0.07f * (float)j), sa));
    r8_pal_set(SN_C_MOON, r8_mix(lit, art_sky, 0.8f * v));
    r8_pal_set(SN_C_MOON + 1, r8_mix(art_sky, lit, 0.07f * (1.0f - v)));
    for (j = 0; j < 4; j++)
        r8_pal_set(SN_C_HALO + j, r8_mix(art_sky, paper, (0.3f - 0.07f * (float)j) * st));
    hz = 0.2f + 0.75f * v;
    r8_pal_ramp(SN_C_FAR, SN_NFAR, r8_mix(land, band[13], hz), r8_mix(r8_mix(land, inkv, 0.6f), band[13], hz));
    r8_pal_ramp(SN_C_INK, SN_NI, land, inkv);
    for (j = 0; j < 4; j++) {
        r8_pal_set(SN_C_FLAKE + j, r8_mix(r8_mix(0xFFFFFFu, land, 0.15f), art_sky, 0.2f * (float)j));
        r8_pal_set(SN_C_FLINK + j, r8_mix(land, inkv, 0.3f - 0.06f * (float)j));
    }
    r8_pal_set(SN_C_SPARK, 0xFFFFFFu);
    r8_pal_set(SN_C_SPARK + 1, r8_mix(0xFFFFFFu, land, 0.5f));
    {
        /* Natural keeps the veil greys. Named hours paint the art itself: hanji snow day, pale indigo evening,
         * ash storm, blue-grey ink night. Berry ACC night stays 0. Sprite amounts are not the NEAR bank. */
        static const sc_bank_t SN_BANK[4] = {
            { 0xEDE8E0u, 0xC5CDD4u, 0x2A3246u, 0xE8D0C4u, 0x2A3246u,
              {0.22f, 0.16f, 0.10f, 0.08f, 0.08f}, {0.02f, 0.02f, 0.01f, 0.0f, 0.0f} },
            { 0x6E8098u, 0x7A8CA0u, 0x242C40u, 0xE8D0C4u, 0x242C40u,
              {0.28f, 0.22f, 0.14f, 0.10f, 0.12f}, {0.46f, 0.40f, 0.28f, 0.16f, 0.0f} },
            { 0xB8BEC4u, 0xB8BEC4u, 0x2A3246u, 0xE8D0C4u, 0x2A3246u,
              {0.30f, 0.26f, 0.18f, 0.12f, 0.06f}, {0.12f, 0.10f, 0.08f, 0.04f, 0.0f} },
            { 0x6E8098u, 0x5C6C84u, 0x1E2638u, 0xE8D0C4u, 0x1E2638u,
              {0.14f, 0.10f, 0.08f, 0.06f, 0.0f}, {0.56f, 0.50f, 0.44f, 0.34f, 0.0f} },
        };
        static const float SN_SPR_W[4] = {0.10f, 0.18f, 0.26f, 0.08f};
        static const float SN_SPR_N[4] = {0.04f, 0.42f, 0.12f, 0.54f};
        float wave = 0.5f + 0.5f * fm_sin_turns(sn.t * 0.35f);
        float blue_nat = sc_smooth((sn.day - 0.48f) * 20.0f) * (1.0f - sc_smooth((sn.day - 0.60f) * 20.0f));
        float nat_share = sc_pic_w(&sn.pic, 0) * blue_nat;
        float pulse_w = sc_pic_w(&sn.pic, 2) + nat_share;
        float bh_pulse = pulse_w * wave;
        float acc_glow = sn.berry_t > 0.0f ? 0.18f : nat_share * wave * 0.26f;
        float spr_w, spr_n;
        sc_bank_t nat, ba, bb, bo;
        nat.wash = nat.far = wash_rgb;
        nat.night = nat.acc_n = night_rgb;
        nat.acc_w = 0xE8D0C4u;
        nat.w[0] = 0.28f * v;
        nat.w[1] = 0.22f * v;
        nat.w[2] = 0.14f * v;
        nat.w[3] = 0.08f * v;
        nat.w[4] = acc_glow;
        nat.n[0] = nat.n[1] = night_amt;
        nat.n[2] = night_amt * 0.75f;
        nat.n[3] = 0.40f * la;
        nat.n[4] = 0.0f;
        sc_bank_sel(&ba, (int)sn.pic.a, &nat, SN_BANK);
        sc_bank_sel(&bb, (int)sn.pic.b, &nat, SN_BANK);
        sc_bank_blend(&bo, &sn.pic, &ba, &bb);
        sc_bank_apply(1, SN_C_ART, &bo);
        sc_pic_pair(&sn.pic, 0.10f * v, 0.45f * la, SN_SPR_W, SN_SPR_N, &spr_w, &spr_n);
        sc_spr_pal(SC_SPR_SNOW_BERRY, SN_C_SPR, bo.wash, spr_w, bo.night, spr_n, 1);
        if (sn.berry_t > 0.0f || bh_pulse > 0.02f) {
            const uint8_t *brgb = SC_SPR[SC_SPR_SNOW_BERRY].pal + 6 * 3;
            uint32_t bc = ((uint32_t)brgb[0] << 16) | ((uint32_t)brgb[1] << 8) | (uint32_t)brgb[2];
            float bp = sn.berry_t > 0.0f
                           ? sc_q16(0.25f + 0.35f * fm_sin_turns(sn.berry_t * 2.5f))
                           : sc_q16(0.12f + 0.42f * bh_pulse);
            r8_pal_set(SN_C_SPR + 6, r8_mix(bc, 0xE8D4C8u, bp));
        }
    }
    r8_pal_commit(0xFFFFFFu, 0, 0);
    r8_pal_commit_range_ex(SN_C_ART + SC_ART_BANK0[SC_L_ACC], SC_ART_BANKN[SC_L_ACC], 0xFFFFFFu, 0, 0, 0);
    r8_pal_commit_range_ex(SN_C_SPR + 6, 1, 0xFFFFFFu, 0, 0, 0);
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

SC_SMALL static void sn_background(void)
{
    sc_art_decode(1, r8_bg.px, SN_C_ART);
}

static float sn_land_y(float z) { return (float)sn.hy + 2.0f + (float)(SN_H - 3 - sn.hy) * z; }   /* where a flake
                                                       * of depth z settles */

/* a flake's color over what is behind it: white over SKY/NEAR/night, light ink over daytime MID/FAR snow */
static uint8_t sn_flake_c(int32_t x, int32_t y, int k)
{
    int lay = sc_art_layer(r8_fb.px[y * SN_W + x], SN_C_ART);
    return (uint8_t)((sn.night < 0.45f && (lay == SC_L_MID || lay == SC_L_FAR) ? SN_C_FLINK : SN_C_FLAKE) + k);
}
static int sn_near(uint8_t c)
{
    int lay = sc_art_layer(c, SN_C_ART);
    return lay == SC_L_NEAR || lay == SC_L_ACC;
}

static void sn_draw_sun(float cx, float cy, float r, float fl, int32_t ymax)
{
    float ry = r * fl;
    int32_t x, y, ix = (int32_t)cx, iy = (int32_t)cy;
    for (y = (int32_t)(cy - ry) - 1; y <= (int32_t)(cy + ry) + 1 && y < ymax && y < R8_H; y++)
        for (x = ix - (int32_t)r - 1; x <= ix + (int32_t)r + 1; x++) {
            float dx = ((float)x + 0.5f - cx) / r, dy = ((float)y + 0.5f - cy) / ry, e = dx * dx + dy * dy;
            int32_t t;
            if (y < 0 || x < 0 || x >= R8_W || e >= 1.08f || sc_art_layer(r8_bg.px[y * R8_W + x], SN_C_ART) != SC_L_SKY)
                continue;
            e += 0.14f * (sc_noise2((float)(x - ix) * 0.45f, (float)(y - iy) * 0.45f, 106, sn.seed) - 0.5f);
            if (e >= 1.0f)
                continue;
            t = (int32_t)(sc_noise2((float)(x - ix) * 0.3f, (float)(y - iy) * 0.3f, 107, sn.seed) * 4.0f * 16.0f);
            t = (t >> 4) + sc_mott(x - ix, y - iy, t & 15, sn.seed);
            r8_fb.px[y * R8_W + x] = (uint8_t)(e > 0.82f ? SN_C_SUN : SN_C_SUN + 1 + (t > 4 ? 4 : t));
        }
}

static float sn_draw_moon(const sc_moon_t *m, float cx, float cy, int32_t ymax)
{
    int32_t ox = (int32_t)cx - SC_MST / 2, oy = (int32_t)cy - SC_MST / 2, x, y;
    uint32_t on = 0, seen = 0;
    if (sc_mst_r != m->r || sc_mst_off != m->off || sc_mst_side != m->side || sc_mst_seed != sn.seed)
        sc_moon_stamp(m, sn.seed);
    for (y = oy < 0 ? 0 : oy; y < oy + SC_MST && y < R8_H; y++) {
        const uint8_t *st = sc_mst + (y - oy) * SC_MST;
        for (x = ox < 0 ? 0 : ox; x < ox + SC_MST && x < R8_W; x++) {
            uint8_t v = st[x - ox];
            if (!v)
                continue;
            on += v < 3;
            if (y >= ymax || sc_art_layer(r8_bg.px[y * R8_W + x], SN_C_ART) != SC_L_SKY)
                continue;
            if (v < 3) {
                r8_fb.px[y * R8_W + x] = (uint8_t)(SN_C_MOON + v - 1);
                seen++;
            } else {
                r8_fb.px[y * R8_W + x] = (uint8_t)(SN_C_HALO + v - 3);
            }
        }
    }
    return on ? (float)seen / (float)on : 0.0f;
}

static void sn_draw(void)
{
    int32_t x, y, i, hy = sn.hy, tick = (int32_t)(sn.t * 2.5f);
    uint8_t *fb = r8_fb.px, *bg = r8_bg.px;
    float wn = sc_pic_w(&sn.pic, 0), w1 = sc_pic_w(&sn.pic, 1), w2 = sc_pic_w(&sn.pic, 2);
    float w3 = sc_pic_w(&sn.pic, 3), w4 = sc_pic_w(&sn.pic, 4);
    float nat_bliz = (sn.gust > 0.52f && sn.veil > 0.50f) ? 1.0f : 0.0f;
    float nat_star = (sn.night > 0.55f && sn.veil < 0.35f) ? 1.0f : 0.0f;
    float nat_blue = sc_smooth((sn.day - 0.48f) * 20.0f) * (1.0f - sc_smooth((sn.day - 0.60f) * 20.0f));
    float hard_blue = (sn.day >= 0.49f && sn.day <= 0.62f) ? 1.0f : 0.0f;
    float blue_w = w2 + wn * nat_blue;
    float star_w = w4 + wn * nat_star * (1.0f - nat_bliz);
    float bliz_w = w3 + wn * nat_bliz;
    float fall_w = w1 + wn * (1.0f - nat_bliz) * (1.0f - nat_star) * (1.0f - hard_blue);
    float blue_on = w2 + wn * (1.0f - nat_bliz) * (1.0f - nat_star) * hard_blue;
    float bh_w = blue_w;
    r8_copy(&r8_fb, &r8_bg);
    if (sn.night > 0.15f && sn.veil < 0.7f) {         /* 밤하늘 별: SKY 레이어에만 (Starlit 강조) */
        int32_t nstar = 40 + (int32_t)(32.0f * star_w);
        for (i = 0; i < nstar; i++) {
            uint32_t h = sc_hash(i, 29, 7, sn.seed);
            float v = (float)(h >> 16 & 255u) * (1.0f / 256.0f);
            x = (int32_t)(h % SN_W);
            y = (int32_t)((float)hy * 0.85f * v * v);
            if (y >= 0 && y < hy && sc_art_layer(bg[y * SN_W + x], SN_C_ART) == SC_L_SKY) {
                uint8_t sc = (uint8_t)(SN_C_STAR + y * (SN_NB - 1) / hy);
                fb[y * SN_W + x] = sc;
                if (star_w > 0.5f && i < 16 && (tick + i) % 5 != 0) {
                    if (x + 1 < SN_W && sc_art_layer(bg[y * SN_W + x + 1], SN_C_ART) == SC_L_SKY)
                        fb[y * SN_W + x + 1] = sc;
                    if (y + 1 < hy && sc_art_layer(bg[(y + 1) * SN_W + x], SN_C_ART) == SC_L_SKY)
                        fb[(y + 1) * SN_W + x] = (uint8_t)(SN_C_HALO + 1);
                }
            }
        }
    }
    if (sn.sun_e > -0.12f)                            /* the sun, low, flattened a little near the hills */
        sn_draw_sun((float)sn.sx, (float)hy - sn.sun_e * SN_SUN_A, 10.0f, 0.84f + 0.16f * sc_smooth(sn.sun_e * 6.0f), hy);
    if (sn.moon_up > 0.0f)
        sn.moon_seen = sn_draw_moon(&sn.mn, sn.moon_x, sn.moon_y, hy);
    if (bh_w > 0.1f) {                                /* Blue Hour: 설산 사이를 흐르는 푸른 저녁 안개 띠 (2겹) */
        int32_t band;
        for (band = 0; band < 2; band++) {
            float spd = band == 0 ? 4.8f : -3.4f;
            int32_t y_mid = hy - 10 + band * 9;
            int32_t hh = 5 + band * 2;
            uint8_t mcol = (uint8_t)(SN_C_FAR + (band == 0 ? 1 : 3));
            for (y = y_mid - hh; y <= y_mid + hh; y++) {
                float dy = fm_fabsf((float)(y - y_mid)) / (float)(hh + 1);
                if (y < 4 || y >= SN_H - 12)
                    continue;
                for (x = 0; x < SN_W; x++) {
                    int lay = sc_art_layer(bg[y * SN_W + x], SN_C_ART);
                    float n;
                    int32_t dens;
                    if (lay == SC_L_NEAR || lay == SC_L_ACC)
                        continue;
                    n = sc_noise2(((float)x + sn.t * spd) * 0.024f, (float)y * 0.17f + (float)band * 5.0f,
                                  150u + (uint32_t)band, sn.seed);
                    dens = (int32_t)((1.0f - dy) * bh_w * (n - 0.24f) * 16.0f);
                    if (dens > 0 && sc_mott(x, y, dens > 11 ? 11 : dens, sn.seed + 31u + (uint32_t)band))
                        fb[y * SN_W + x] = mcol;
                }
            }
        }
    }
    {
        int32_t nsp = (int32_t)((1.0f - star_w) * sn.spark * 30.0f + star_w * fm_maxf(sn.spark, 0.55f) * 68.0f);
        for (i = 0; i < nsp; i++) {                   /* 설원 눈결정 스파클 (Starlit에서 2~3px 십자 반짝임 강조) */
            uint32_t h = sc_hash(i, (int32_t)(sn.t * 2.5f + (float)i * 0.37f), 7, sn.seed);
            x = (int32_t)(h % SN_W);
            y = hy + 2 + (int32_t)((h >> 9) % (uint32_t)(SN_H - hy - 2));
            if (sc_art_layer(bg[y * SN_W + x], SN_C_ART) == SC_L_MID) {
                fb[y * SN_W + x] = (uint8_t)(SN_C_SPARK + (star_w > 0.5f ? 0 : (int32_t)(h >> 31)));
                if (star_w > 0.5f && (i % 3) == 0) {
                    if (x > 0 && sc_art_layer(bg[y * SN_W + x - 1], SN_C_ART) == SC_L_MID)
                        fb[y * SN_W + x - 1] = SN_C_SPARK + 1;
                    if (x + 1 < SN_W && sc_art_layer(bg[y * SN_W + x + 1], SN_C_ART) == SC_L_MID)
                        fb[y * SN_W + x + 1] = SN_C_SPARK + 1;
                    if (y > hy && sc_art_layer(bg[(y - 1) * SN_W + x], SN_C_ART) == SC_L_MID)
                        fb[(y - 1) * SN_W + x] = SN_C_SPARK + 1;
                    if (y + 1 < SN_H && sc_art_layer(bg[(y + 1) * SN_W + x], SN_C_ART) == SC_L_MID)
                        fb[(y + 1) * SN_W + x] = SN_C_SPARK + 1;
                }
            }
        }
    }
    if (bliz_w > 0.08f || (blue_on > 0.08f && sn.gust > 0.45f)) {   /* 사선 눈보라: Blizzard 강조, Blue Hour는 약하게 */
        float streak = fm_maxf(bliz_w, blue_on * (sn.gust > 0.45f ? 1.0f : 0.0f));
        float bz = bliz_w / (bliz_w + blue_on * (sn.gust > 0.45f ? 1.0f : 0.0f) + 0.001f);
        int32_t nb = 2 + (int32_t)(4.0f * bz + 0.5f), s;
        float gstr = bz * fm_maxf(0.68f, fm_clampf((sn.gust - 0.12f) * 1.4f, 0.0f, 1.0f))
                   + (1.0f - bz) * fm_clampf((sn.gust - 0.45f) * 1.4f, 0.0f, 0.6f);
        gstr *= streak;
        for (i = 0; i < nb; i++) {
            uint32_t h = sc_hash(i, 19, 23, sn.seed);
            int32_t len = (int32_t)(30.0f + 16.0f * bz) + (int32_t)((28.0f + (float)(h & 15u)) * gstr);
            float spd = (90.0f + 40.0f * bz) + (float)(h >> 8 & 63u);
            float u = ((float)(h >> 16 & 255u) + (sn.t * (0.25f + 0.20f * bz) + sn.drift) * spd * (float)sn.wdir) * (1.0f / 320.0f);
            int32_t x0 = (int32_t)((u - fm_floorf(u)) * 320.0f) - 40;
            int32_t y0 = 14 + (int32_t)((h >> 24) * (uint32_t)(SN_H - 36) / 256u);
            int32_t dens = (int32_t)(5.0f + 4.0f * bz) + (int32_t)(6.0f * gstr);
            for (s = 0; s < len; s++) {
                int32_t xx = x0 - (int32_t)sn.wdir * s;
                int32_t yy = y0 - (s * 3) / 10 + (int32_t)(1.6f * fm_sin_turns((float)(xx + i * 29) * 0.015f));
                int32_t edge = s < 8 ? s * dens / 8 : s > len - 10 ? (len - s) * dens / 10 : dens;
                if (xx >= 0 && xx < SN_W && yy >= 0 && yy < SN_H && sc_mott(xx, yy, edge, sn.seed + 5u))
                    fb[yy * SN_W + xx] = sn_flake_c(xx, yy, bz > 0.5f ? (s > len * 2 / 3) : (1 + (s > len / 2)));
                if (xx >= 0 && xx < SN_W && yy + 1 >= 0 && yy + 1 < SN_H && sc_mott(xx, yy + 1, edge * 3 / 4, sn.seed + 9u))
                    fb[(yy + 1) * SN_W + xx] = sn_flake_c(xx, yy + 1, bz > 0.5f ? 1 : 2);
                if (bz > 0.5f && xx >= 0 && xx < SN_W && yy + 2 >= 0 && yy + 2 < SN_H && sc_mott(xx, yy + 2, edge / 2, sn.seed + 13u))
                    fb[(yy + 2) * SN_W + xx] = sn_flake_c(xx, yy + 2, 2);
            }
        }
    }
    if (bliz_w > 0.20f && sn.gust > 0.20f) {          /* Blizzard: 설원 위로 낮게 휘날리는 눈보라 */
        int32_t n = (int32_t)(fm_maxf(0.25f, sn.gust - 0.20f) * 90.0f * fm_maxf(0.6f, sn.gk) * bliz_w), s;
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
    if ((bliz_w + blue_on) > 0.15f && sn.gust > 0.25f)   /* a gust seen: powder blown off the spruces' tops */
        for (i = 0; i < sn.ntree; i++) {
            const sc_tree_t *t = &sn.tree[i];
            int32_t n = (int32_t)((sn.gust - 0.25f) * 40.0f * (0.3f + sn.gk) * (bliz_w + blue_on)), k;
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
        sc_blot_art(b->x, b->y, b->r * (0.3f + 0.7f * sc_smooth(fm_sqrtf(k) * 1.4f)), 0.4f,
                    b->amt * (1.0f - k) * (1.0f - k) * sc_smooth(b->t * 4.0f), b->salt, SN_C_ART, sn.seed);   /* (soaking in over a quarter second, not there at once) */
    }
    {   /* 2-pass 원근 눈송이 + 무드별 열매 가지 & 눈송이 크기/밀도 차별화 */
        int pass;
        float z_front = 0.48f * fall_w + 0.62f * (1.0f - fall_w);
        float z_big = 0.70f * fall_w + 0.80f * (1.0f - fall_w);
        for (pass = 0; pass < 2; pass++) {
            if (pass == 1) {                          /* 우하단 붉은 열매 가지 (48x28, 3프레임) */
                float bw = 0.5f + 0.5f * fm_sin_turns(sn.t * 0.16f);
                float sway = fall_w * fm_sin_turns(sn.t * 0.20f) * 0.28f
                           + blue_on * fm_sin_turns(sn.t * 0.52f) * (0.85f + 1.45f * bw)
                           + bliz_w * (fm_sin_turns(sn.t * 0.85f) * (1.7f + 1.1f * sn.gust) + 0.65f * fm_sin_turns(sn.t * 1.9f));
                float sy_f = blue_on * fm_sin_turns(sn.t * 0.26f + 0.25f) * (0.6f + 0.8f * bw)
                           + bliz_w * fm_sin_turns(sn.t * 0.55f + 0.25f) * (1.1f + 0.9f * sn.gust);
                float lim = 2.0f + bliz_w;
                int bdx, bdy, bfr;
                if (sn.berry_t > 0.0f)
                    sway += 0.9f * fm_sin_turns(sn.berry_t * 3.5f);
                bdx = (int)(fm_clampf(sway, -lim, lim) + (sway >= 0.0f ? 0.5f : -0.5f));
                bdy = (int)(fm_clampf(sy_f, -2.0f, 2.0f) + (sy_f >= 0.0f ? 0.5f : -0.5f));
                bfr = sway > 0.45f ? 2 : sway < -0.45f ? 0 : 1;
                sc_spr_draw(SC_SPR_SNOW_BERRY, bfr, 192 + bdx, 112 + bdy, SN_C_SPR, 0, -1, SN_C_ART);
            }
            for (i = 0; i < SN_NF; i++) {
                const sn_flake_t *f = &sn_f[i];
                if (!f->on || (pass == 0 ? f->z >= z_front : f->z < z_front))
                    continue;
                if (blue_on > 0.55f && (i & 3) != 0)
                    continue;
                if (star_w > 0.55f && (i & 7) != 0)
                    continue;
                x = (int32_t)f->x;
                y = (int32_t)f->y;
                if (x < 0 || x >= SN_W || y < 0 || y >= SN_H)
                    continue;
                if (f->land >= 0.0f) {                /* settled: a moment's dot of it on the snow */
                    if (f->z > 0.3f && f->land < 0.5f && (pass || !sn_near(bg[y * SN_W + x])))
                        fb[y * SN_W + x] = sn_flake_c(x, y, 1 + (f->land > 0.25f));
                    continue;
                }
                if (pass) {
                    if (f->z >= z_big) {              /* 4x4 원형/십자 큰 흰 눈송이 (전나무 앞) */
                        static const int8_t DX4[12] = {0, 1, 0, 1, 0, 1, 0, 1, -1, -1, 2, 2};
                        static const int8_t DY4[12] = {0, 0, 1, 1, -1, -1, 2, 2, 0, 1, 0, 1};
                        int32_t m;
                        for (m = 0; m < 12; m++) {
                            int32_t px = x + DX4[m], py = y + DY4[m];
                            if ((unsigned)px < (unsigned)SN_W && (unsigned)py < (unsigned)SN_H)
                                fb[py * SN_W + px] = sn_flake_c(px, py, m < 4 ? 0 : 1);
                        }
                    } else {                          /* 3x3 십자 흰 눈송이 (전나무 앞) */
                        static const int8_t DX3[5] = {0, -1, 1, 0, 0};
                        static const int8_t DY3[5] = {0, 0, 0, -1, 1};
                        int32_t m;
                        for (m = 0; m < 5; m++) {
                            int32_t px = x + DX3[m], py = y + DY3[m];
                            if ((unsigned)px < (unsigned)SN_W && (unsigned)py < (unsigned)SN_H)
                                fb[py * SN_W + px] = sn_flake_c(px, py, m == 0 ? 0 : 1);
                        }
                    }
                } else if (f->z >= 0.35f) {           /* 2x2 중간 눈송이 (전나무 뒤) */
                    int32_t dy2, dx2;
                    for (dy2 = 0; dy2 <= 1; dy2++)
                        for (dx2 = 0; dx2 <= 1; dx2++) {
                            int32_t px = x + dx2, py = y + dy2;
                            if ((unsigned)px < (unsigned)SN_W && (unsigned)py < (unsigned)SN_H && !sn_near(bg[py * SN_W + px]))
                                fb[py * SN_W + px] = sn_flake_c(px, py, (dx2 | dy2) ? 2 : 1);
                        }
                } else if (!sn_near(bg[y * SN_W + x])) {
                    fb[y * SN_W + x] = sn_flake_c(x, y, f->z > 0.2f ? 2 : 3);
                }
                if (bliz_w > 0.5f && f->z > 0.25f) {  /* Blizzard: 빠르게 사선으로 날리는 눈송이 꼬리 */
                    int32_t k, n = 2 + (int32_t)(sn.wind * f->z * (1.0f / 14.0f));
                    for (k = 1; k <= n && k < 6; k++) {
                        int32_t xx = x - sn.wdir * k, yy = y - (k >> 1);
                        if (xx >= 0 && xx < SN_W && yy >= 0 && (pass || !sn_near(bg[yy * SN_W + xx])))
                            fb[yy * SN_W + xx] = sn_flake_c(xx, yy, 1 + (k > 1) + (k > 3));
                    }
                } else if (blue_on > 0.5f && sn.wind > 18.0f && f->z > 0.35f) {
                    int32_t k, n = 1 + (int32_t)(sn.wind * f->z * (1.0f / 18.0f));
                    for (k = 1; k <= n && k < 4; k++) {
                        int32_t xx = x - sn.wdir * k, yy = y - (k >> 2);
                        if (xx >= 0 && xx < SN_W && yy >= 0 && (pass || !sn_near(bg[yy * SN_W + xx])))
                            fb[yy * SN_W + xx] = sn_flake_c(xx, yy, 1 + (k > 1) + (k > 2));
                    }
                }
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
    sn.moon_y = (float)sn.hy + 12.0f - fm_sin_turns(n * 0.5f) * SN_MOON_A;   /* (from behind the mountains and back) */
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
        if (!cd_quiet()) {
            cd_chime(0.3f + 0.4f * sc_frand(), 1 + (int)(sc_rnd() % 2u), sn.gust);
            sn.berry_t = 0.4f;
        }
    } else if (sn.gust < 0.3f)
        sn.chimed = 0;
    if (sn.berry_t > 0.0f)
        sn.berry_t = fm_maxf(0.0f, sn.berry_t - dt);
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
    int i, n = 4 + (int)(sn.snow * (float)(SN_NF - 4)), em = sn_eff_mood();
    float fall_mul = em == 1 ? 0.72f : em == 3 ? 1.32f : em == 4 ? 0.60f : 0.90f;
    float wind_mul = em == 1 ? 0.16f : em == 3 ? 1.60f : em == 4 ? 0.25f : 0.65f;
    float wind_add = em == 3 ? 18.0f : 0.0f;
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
        f->y += dt * (7.0f + 23.0f * f->z) * SN_K * (1.0f + 0.3f * sn.gust) * fall_mul;
        f->x += dt * ((float)sn.wdir * (sn.wind * wind_mul + wind_add) * (0.3f + 0.7f * f->z) +
                      5.0f * f->z * fm_sin_turns(sn.t * 0.23f + f->ph));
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
    sn_flakes(dt);
    sn_clumps(dt);
    sn_bed();
    sc_tone(2, -0.3f + 1.2f * sn.gust);             /* (a gust: the wind's drone rises; the grey: the bass darker) */
    sc_tone(4, 0.2f - 0.6f * sn.veil);
    sc_pic_step(&sn.pic, sc_mood_base(sn.kv[SN_K_MOOD], SN_NMOOD), dt);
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
    sc_pic_at(&sn.pic, m);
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
    cd_change_mode(m == 0);
    cd_tune(SN_SCALE, 0.0f);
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
        cd_change_mode(m == 0);
        cd_tune(SN_SCALE, 0.0f);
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
