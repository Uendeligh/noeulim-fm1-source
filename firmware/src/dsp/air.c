/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh */
/* AIR: noise shaped into weather (Uendeligh, 2026; NOEULIM 3's docs/질감-엔진-기획.md, tag v3; here on eng.c's voice
 * state, as NOEULIM 3's air.c was, the screen's text ui.c's). No outside code. A voice: white noise
 * (formant.c noise32) through a bed filter centred on its note (so a texture sits in the chord), its level and centre
 * moved by a slow weather curve; and grains: short bursts of the noise, through a second filter (RAIN: a ringing one,
 * a drop at the note or one or two octaves up) or as they are (DUST: clicks).
 *   KIND    WIND (band-pass, gusts every 3 .. 8 s, sand), SURF (low-pass, a wave every 6 .. 12 s: a slow rise, the
 *           crash, the ebb; foam at its height), RAIN (a thin hiss, drops), DUST (almost nothing, crackle)
 *   TONE    the bed's centre: the note's pitch -3 .. +3 octaves (64: the note)
 *   MOTION  how far the weather moves the level and the centre (0: still, at its height)
 *   GRIT    grains: none .. ~40 a second (WIND, RAIN: with the gusts; SURF: at the crest)
 * Control (once a block): the weather, the filters' coefficients, a grain's start. Voice state: s[0..1] the bed filter,
 * s[2..3] the grains' filter; ph[0] the weather now (Q23), ph[1] where it goes (SURF: the wave's phase), ph[2] the
 * blocks till a new aim, ph[3] the burst (Q15), ph[4] the grain filter's centre, ph[5] SURF's phase a block. */

enum { AIR_WIND, AIR_SURF, AIR_RAIN, AIR_DUST, AIR_NKIND };
#define AIR_ST 299                              /* tsvf_coef's cut (1/256 of a CUTOFF_HZ step: 30 Hz .. 16 kHz in 127)
                                                 * a semitone */
#define AIR_C0 6737                             /* .. and its place: cut = p16 x AIR_ST / 16 - AIR_C0 (A4: 440 Hz) */
#define AIR_A4 13894                            /* (A4's cut: 69 x AIR_ST - AIR_C0) */
#define AIR_GMIN 7000                           /* a ringing grain's centre at least ~125 Hz (below ~100 Hz the filter
                                                 * at RAIN's damping rings up by itself in its fixed point) */

typedef struct {
    uint8_t lp;                                 /* the bed: low-pass (else band-pass) */
    int16_t bed_k, bed_off, bed_lv;             /* .. its damping (Q12), centre above the note (semitones), level (Q13;
                                                 * a level x the filter's peak < 2^31: up to 14000) */
    uint16_t t_min, t_span;                     /* the weather: a new aim every t_min + 0 .. t_span blocks (SURF: a wave) */
    uint8_t glide;                              /* .. followed with a time constant of 2^glide blocks */
    int16_t m_semi;                             /* .. the centre moved up to +- this (semitones) */
    uint8_t g_dec;                              /* a grain: its burst falls by 2^-g_dec a frame */
    int16_t g_k, g_off, g_lv;                   /* .. its filter's damping (0: none), centre, level */
} air_kind_t;
static const air_kind_t AIR_KIND[AIR_NKIND] = {   /* (1378 blocks a second; the levels: a voice about -26 dBFS RMS
                                                   * at MOTION 70, a VA voice's -20) */
    {0, 1400, 0, 6900, 4134, 6891, 10, 7, 9, 4096, 36, 2070},       /* WIND */
    {1, 8192, 24, 14000, 8268, 8269, 7, 18, 8, 2048, 30, 2500},      /* SURF */
    {0, 8192, 24, 9800, 11025, 9646, 12, 0, 2, 200, 0, 14000},      /* RAIN */
    {0, 8192, 12, 800, 13781, 13781, 12, 0, 1, 0, 0, 5100},         /* DUST */
};
static const int8_t AIR_DROP[4] = {0, 12, 24, 12};   /* RAIN: a drop's semitones above the note */

static int32_t air_tilt(int32_t c)              /* white noise in a band as wide as a share of its centre: 3 dB more an
                                                 * octave up. This takes it back (Q15; A4 as it is, up to x2 below) */
{
    uint32_t g = pow2_q16(-(c - AIR_A4) * 8 / AIR_ST) >> 1;   /* (8 / 299: 192ths of an octave over 2) */
    return g > 65535u ? 65535 : (int32_t)g;
}

static void air_begin(ev_t *v)               /* a note from silence: somewhere in its weather (the voices apart) */
{
    v->s[0] = v->s[1] = v->s[2] = v->s[3] = 0;
    v->ph[0] = (noise32(&v->rng) >> 17) << 8;
    v->ph[1] = noise32(&v->rng);
    v->ph[2] = noise32(&v->rng) >> 20;
    v->ph[3] = v->ph[4] = v->ph[5] = 0;
}

static void air_block(ev_t *v, const int32_t *p, int32_t *mono, int32_t amp0, int32_t amp1)
{
    int32_t kind = clamp(p[0], 0, AIR_NKIND - 1), dq = clamp(p[2], 0, 127) * 258, grit = clamp(p[3], 0, 127);
    const air_kind_t *K = &AIR_KIND[kind];
    int32_t base = ((v->p16 * AIR_ST) >> 4) - AIR_C0 + (clamp(p[1], 0, 127) - 64) * 168;   /* (TONE: 36 x 299 / 64) */
    int32_t b1 = v->s[0], b2 = v->s[1], g1 = v->s[2], g2 = v->s[3], ex = (int32_t)v->ph[3], rng = v->rng;
    int32_t m, lev, mod, bc, i, damp = amp1 - amp0;
    tsvf_t bf, gf;
    if (kind == AIR_SURF) {                     /* a wave: rises slowly (squared), then falls */
        uint32_t ph, u;
        int32_t w;
        if (!v->ph[5]) v->ph[5] = 0xFFFFFFFFu / (K->t_min + (noise32(&rng) >> 17) % K->t_span);
        ph = v->ph[1] + v->ph[5];
        if (ph < v->ph[1]) v->ph[5] = 0;        /* (the next wave its own length) */
        v->ph[1] = ph;
        u = ph >> 16;
        if (u < 46000u) {
            w = (int32_t)(u * 32767u / 46000u);
            w = (w * w) >> 15;
        } else
            w = 32767 - (int32_t)((u - 46000u) * 32767u / 19536u);
        v->ph[0] += (uint32_t)(((w << 8) - (int32_t)v->ph[0]) >> K->glide);
    } else {                                    /* gusts: a new aim now and then */
        if (!v->ph[2]--) v->ph[1] = noise32(&rng), v->ph[2] = K->t_min + (noise32(&rng) >> 17) % K->t_span;
        v->ph[0] += (uint32_t)(((int32_t)(v->ph[1] >> 17 << 8) - (int32_t)v->ph[0]) >> K->glide);
    }
    m = clamp((int32_t)v->ph[0] >> 8, 0, 32767);
    lev = 32767 - mulq15(mulq15(dq, 26214), 32767 - m);   /* (MOTION at the top: down to 20 % in a lull) */
    bc = base + K->bed_off * AIR_ST + ((mulq15(dq, m - 16384) * K->m_semi * AIR_ST) >> 14);
    tsvf_coef_k(&bf, bc, K->bed_k);
    mod = kind == AIR_DUST ? 32767 : kind == AIR_SURF ? (m * m) >> 15 : lev;
    if (grit && (int32_t)(noise32(&rng) & 0xFFFFu) < mulq15(grit * 15, mod)) {   /* a grain (GRIT 127: ~40 a second) */
        ex = 8192 + (int32_t)(noise32(&rng) >> 18);
        if (kind == AIR_DUST) ex = clamp((ex * ex) >> 14, 0, 32767);   /* (crackle: mostly soft, now and then loud) */
        v->ph[4] = (uint32_t)clamp(base + (K->g_off + (kind == AIR_RAIN ? AIR_DROP[noise32(&rng) & 3u] : 0)) * AIR_ST,
                                   AIR_GMIN, 127 << 8);
        if (K->g_k) ex = mulq15(ex, air_tilt((int32_t)v->ph[4]));
    }
    if (K->g_k) tsvf_coef_k(&gf, (int32_t)v->ph[4], K->g_k);
    lev = mulq15(lev, air_tilt(clamp(bc, 0, 127 << 8)));
    for (i = 0; i < (int32_t)CTL; i++) {
        int32_t n = (int32_t)noise32(&rng) >> 17, y, g;
        y = K->lp ? tsvf_lp(&bf, mulq15(n, lev), &b1, &b2) : tsvf_bp(&bf, mulq15(n, lev), &b1, &b2);
        g = mulq15(n, ex);
        ex = ex < 64 ? 0 : ex - (ex >> K->g_dec);
        if (K->g_k) g = tsvf_bp(&gf, g, &g1, &g2);
        y = soft_knee((mulq15(y, K->bed_lv) + mulq15(g, K->g_lv)) << 2, 12000);
        mono[i] += mulq15(y, amp_at(amp0, damp, i));
    }
    v->s[0] = b1, v->s[1] = b2, v->s[2] = g1, v->s[3] = g2;
    v->ph[3] = (uint32_t)ex;
    v->rng = rng;
}
