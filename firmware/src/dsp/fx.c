/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh */
/* NOEULIM's chorus and delay (the FX mode, fumi.h FM_FX_*). Included by fumi.c after reverb.c. Each is off at mix 0
 * and costs nothing then (the sound as it was).
 *
 *   chorus  a side each, one voice: the mix delayed 6 .. 18 ms, the delay swept by a sine (rate 0.05 .. 3 Hz), the
 *           right side's sine ahead of the left's by up to a quarter turn (width). The lines are 16-bit, in the pool.
 *   delay   mono, kept at half the rate (22.05 kHz, 16-bit, 0.75 s: 33 KB of RAM, more than the pool has spare), fed
 *           back through a low-pass (tone) and a soft limit; the time glides (a tape's pitch bend when it is turned). Its
 *           kinds (fumi.h FM_DL_*), each with its own tone: wide (the left at the time, the right at 3/4 of it, the left
 *           fed back), ping-pong (one line of twice the time: the left at the time, the right at twice it, which feeds
 *           back: each echo on the other side, every one the feedback softer; at most 375 ms), tape (heads at the time
 *           and half of it, the time wavering 0.5 Hz and 6 Hz, dark, driven a little), mono (one in the middle), grains (below). */
#define FX_Q 8192.0f                                /* the 16-bit lines' scale: +-4 fits */
static inline int16_t fx_q(float x)
{
    x *= FX_Q;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32768.0f ? -32768.0f : x);
}

#define CH_N 1024                                   /* ~23 ms a side */
static int16_t ch_buf[2][CH_N] FM_POOL;
static int ch_i;
static float ch_ph, ch_inc, ch_dep, ch_dep_to, ch_mix, ch_mix_to, ch_w;

static inline float ch_read(const int16_t *b, float d)   /* d samples ago, between two */
{
    int k = (int)d, j = ch_i - k, j1;
    float f = d - (float)k;
    j = j < 0 ? j + CH_N : j;
    j1 = j - 1 < 0 ? CH_N - 1 : j - 1;
    return ((float)b[j] + ((float)b[j1] - (float)b[j]) * f) * (1.0f / FX_Q);
}
static inline void chorus(float *l, float *r)
{
    float base = 0.006f * FM_SR, dl, dr;
    ch_buf[0][ch_i] = fx_q(*l);
    ch_buf[1][ch_i] = fx_q(*r);
    dl = base + ch_dep * (0.5f + 0.5f * fm_sin_turns(ch_ph));
    dr = base + ch_dep * (0.5f + 0.5f * fm_sin_turns(ch_ph + 0.25f * ch_w));
    *l += ch_mix * (ch_read(ch_buf[0], dl) - *l * 0.5f);   /* (mix 1: half dry, a whole wet) */
    *r += ch_mix * (ch_read(ch_buf[1], dr) - *r * 0.5f);
    if (++ch_i >= CH_N)
        ch_i = 0;
    ch_ph += ch_inc;
    if (ch_ph >= 1.0f)
        ch_ph -= 1.0f;
}
static void chorus_block(void)                      /* depth and mix glide (~20 ms) */
{
    ch_dep += (ch_dep_to - ch_dep) * 0.1f;
    ch_mix += (ch_mix_to - ch_mix) * 0.1f;
    if (ch_mix_to == 0.0f && ch_mix < 1e-4f)
        ch_mix = 0.0f;                              /* (off: not computed) */
}

#define DLY_N 16538                                 /* 0.75 s at 22.05 kHz */
static int16_t dly_buf[DLY_N];
static int dly_i, dly_odd, dly_on, dly_kind, dly_clr;
static float dly_t, dly_t_to = 6800.0f, dly_fb, dly_tone = 0.5f, dly_lp, dly_send, dly_in, dly_l0, dly_l1, dly_r0, dly_r1,
             dly_env, dly_wph, dly_fph;

static inline float dly_read(float d)               /* d samples (at the delay's rate) ago, between two */
{
    int k = (int)d, j = dly_i - k, j1;
    float f = d - (float)k;
    j = j < 0 ? j + DLY_N : j;
    j1 = j - 1 < 0 ? DLY_N - 1 : j - 1;
    return ((float)dly_buf[j] + ((float)dly_buf[j1] - (float)dly_buf[j]) * f) * (1.0f / FX_Q);
}
/* grains (Uendeligh, 2026; the idea only, no outside code): up to GR_N pieces of the line played over each other, each
 * from a random place, panned, under a parabola, one in four an octave up. Time sets their size, Feedback how many
 * overlap. Each starts further back than it will play, so it never reads what it has just fed back (a comb that would
 * build by itself), and an octave up, gaining on the writing, a length further: no head crosses it. */
#define GR_N 6
#define GR_SIZE 0.55f                               /* of the delay's time: 22 .. 407 ms */
typedef struct {
    float d, ph, dph, pl, pr;                       /* samples behind the writing, 0 .. 1 through it (dph 0: free) */
    int up;
} grain_t;
static grain_t gr[GR_N];
static float gr_wait;
static uint32_t gr_rnd = 1;
#ifdef FM_HOST
int fm_gr_begun, fm_gr_bad;
int fm_dly_on(void) { return dly_on; }
#endif
static inline float gr_rand(void)                   /* 0 .. 1, its own: the other randoms go on as they were */
{
    gr_rnd = gr_rnd * 1664525u + 1013904223u;
    return (float)(gr_rnd >> 16) * (1.0f / 65536.0f);
}
static inline void gr_begin(float size, int n)
{
    int i;
    float len, p, u = gr_rand();
    for (i = 0; i < GR_N && gr[i].dph != 0.0f; i++)
        ;
    if (i == GR_N)
        return;
    gr[i].up = u < 0.25f;
    len = gr[i].up ? size * 0.5f : size;
    u = (gr[i].up ? 2.0f * len : len) + 2.0f;
    gr[i].d = u + gr_rand() * ((float)(DLY_N - 3) - u);
    gr[i].ph = 0.0f;
    gr[i].dph = 1.0f / len;
    p = 0.2f + 0.6f * gr_rand();
    u = 2.4f * fm_sqrtf(1.0f / (float)n);
    gr[i].pl = (1.0f - p) * u;
    gr[i].pr = p * u;
#ifdef FM_HOST
    fm_gr_begun++;
#endif
}
static inline void grains(float *l, float *r, float *back)
{
    int i, n = 1 + (int)(dly_fb * 6.6f);            /* 1 .. 6 */
    float size = dly_t * GR_SIZE, yl = 0.0f, yr = 0.0f, ys = 0.0f, ws = 0.0f;
    gr_wait -= 1.0f;
    if (gr_wait <= 0.0f) {
        gr_begin(size, n);
        gr_wait = size / (float)n * (0.5f + gr_rand());
    }
    for (i = 0; i < GR_N; i++) {
        grain_t *g = &gr[i];
        float w, x;
        if (g->dph == 0.0f)
            continue;
#ifdef FM_HOST
        fm_gr_bad += g->d < 1.0f || g->d > (float)(DLY_N - 2);
#endif
        w = 4.0f * g->ph * (1.0f - g->ph);
        x = w * dly_read(g->d);
        yl += x * g->pl;
        yr += x * g->pr;
        ys += x;
        ws += w;
        g->d -= (float)g->up;                       /* (an octave up: a sample nearer the writing each sample) */
        g->ph += g->dph;
        if (g->ph >= 1.0f)
            g->dph = 0.0f;
    }
    *l = yl;
    *r = yr;
    *back = ws > 1e-3f ? ys / ws : 0.0f;            /* (their average, never more than the line: the loop cannot grow) */
}
/* one sample of the mix (mono, its send applied) in; the taps out (l, r), a sample late */
static inline void delay(float in, float *l, float *r)
{
    if (!dly_odd) {
        dly_in = in;
        *l = 0.5f * (dly_l0 + dly_l1);              /* (between the last two) */
        *r = 0.5f * (dly_r0 + dly_r1);
    } else {
        float x = 0.5f * (dly_in + in), yl, yr, t, src, g = dly_fb;
        dly_t += (dly_t_to - dly_t) * 0.0002f;
        t = dly_t;
        if (dly_kind == FM_DL_GRAINS) {            /* (Feedback's knob is their number: some of them back in) */
            grains(&yl, &yr, &src);
            g = 0.92f;
        } else if (dly_kind == FM_DL_PING) {       /* (the right, at twice the time, feeds back: the feedback twice) */
            t = t < (float)(DLY_N / 2 - 2) ? t : (float)(DLY_N / 2 - 2);
            src = dly_read(2.0f * t);
            yl = dly_read(t);
            yr = dly_fb * src;
            g = dly_fb * dly_fb;
        } else {
            if (dly_kind == FM_DL_TAPE) {          /* wow and flutter */
                dly_wph += 0.5f / (FM_SR * 0.5f);
                dly_fph += 6.0f / (FM_SR * 0.5f);
                dly_wph -= dly_wph >= 1.0f ? 1.0f : 0.0f;
                dly_fph -= dly_fph >= 1.0f ? 1.0f : 0.0f;
                t *= 1.0f + 0.004f * fm_sin_turns(dly_wph) + 0.0008f * fm_sin_turns(dly_fph);
            }
            yl = src = dly_read(t);
            yr = dly_kind == FM_DL_MONO ? yl : dly_read(t * (dly_kind == FM_DL_TAPE ? 0.5f : 0.75f));
        }
        dly_lp += dly_tone * (src - dly_lp);
        dly_buf[dly_i] = fx_q(x + (dly_kind == FM_DL_TAPE ? fm_tanhf(1.8f * g * dly_lp) * (1.0f / 1.8f)
                                                            : fm_tanhf(g * dly_lp)));
        if (++dly_i >= DLY_N)
            dly_i = 0;
        dly_l0 = dly_l1;
        dly_r0 = dly_r1;
        dly_l1 = yl;
        dly_r1 = yr;
        dly_env += (fm_fabsf(yl) + fm_fabsf(x) - dly_env) * 0.001f;
        *l = dly_l0;
        *r = dly_r0;
    }
    dly_odd ^= 1;
}
static void delay_block(void)                       /* off once nothing is sent and the echoes have died away */
{
    if (dly_clr) {
        int n = dly_clr < 1024 ? dly_clr : 1024, i;
        for (i = dly_clr - n; i < dly_clr; i++)
            dly_buf[i] = 0;
        dly_clr -= n;
        if (!dly_clr && dly_send > 0.0f)
            dly_on = 1;
        return;
    }
    if (dly_send > 0.0f)
        dly_on = 1;
    else if (dly_on && dly_env < 1e-6f) {
        int i;
        dly_on = 0;
        dly_clr = DLY_N;
        dly_lp = dly_l0 = dly_l1 = dly_r0 = dly_r1 = dly_env = 0.0f;
        for (i = 0; i < GR_N; i++)
            gr[i].dph = 0.0f;
        gr_wait = 0.0f;
    }
}

static void fx_init(void)
{
    int i;
    for (i = 0; i < CH_N; i++)
        ch_buf[0][i] = ch_buf[1][i] = 0;
    for (i = 0; i < DLY_N; i++)
        dly_buf[i] = 0;
    for (i = 0; i < GR_N; i++)
        gr[i] = (grain_t){0};
    gr_wait = 0.0f;
    gr_rnd = 1u;
    ch_i = dly_i = dly_odd = dly_on = dly_clr = 0;
    ch_ph = ch_mix = ch_mix_to = 0.0f;
    ch_inc = 0.2f / FM_SR;
    ch_dep = ch_dep_to = 0.003f * FM_SR;
    ch_w = 1.0f;
    dly_kind = 0;
    dly_wph = dly_fph = 0.0f;
    dly_t = dly_t_to;
    dly_fb = 0.36f;
    dly_send = dly_lp = dly_in = dly_l0 = dly_l1 = dly_r0 = dly_r1 = dly_env = 0.0f;
}

/* the settings (fumi.c's command, in the render): the chorus's and the delay's own */
static void fx_set(int what, int v)
{
    float u = (float)(v < 0 ? 0 : v > 100 ? 100 : v) * 0.01f;
    switch (what) {
    case FM_FX_CH_RATE: ch_inc = 0.05f * fm_exp2f(5.907f * u) / FM_SR; break;   /* 0.05 .. 3 Hz */
    case FM_FX_CH_DEPTH: ch_dep_to = u * 0.012f * FM_SR; break;                 /* the sweep, 0 .. 12 ms */
    case FM_FX_CH_MIX: ch_mix_to = u; break;
    case FM_FX_CH_WIDTH: ch_w = u; break;
    case FM_FX_DL_TIME: dly_t_to = 0.040f * fm_exp2f(4.209f * u) * (FM_SR * 0.5f); break;   /* 40 .. 740 ms */
    case FM_FX_DL_FB: dly_fb = u * 0.9f; break;
    case FM_FX_DL_TONE: dly_tone = 1.0f - fm_expf(-6.2831853f * 600.0f * fm_exp2f(3.9f * u) / (FM_SR * 0.5f)); break;
    case FM_FX_DL_MIX: dly_send = u * u; break;
    case FM_FX_DL_TYPE: {                           /* the kind, and its tone */
        static const uint8_t TONE[FM_DL_N] = {50, 60, 15, 50, 40};
        dly_kind = v < 0 || v >= FM_DL_N ? 0 : v;
        fx_set(FM_FX_DL_TONE, TONE[dly_kind]);
        break;
    }
    default: break;
    }
}
