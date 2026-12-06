/* SPDX-License-Identifier: GPL-3.0-only */
/* The reverb: Dattorro's plate (J. Dattorro, "Effect Design, Part 1", JAES 1997), as FoMni's omni.c has it
 * (Charles Vestal, 2026): a predelay, four input diffusers, then a figure-eight tank of two halves, each a
 * modulated allpass, a delay, a damping lowpass, an allpass and a delay, feeding the other half. Stereo out
 * from seven taps a side. The paper's lengths are for 29761 Hz; DS() scales them to 44.1 kHz. Included by
 * fumi.c (FM_POOL puts the lines in the device's pool RAM). FuMi keeps it subtle: the ST-50 has no reverb.
 * NOEULIM's FX mode (2026-10-31): the damping (Tone), the tank's waver (Motion, up to twice) and a freeze (the tail held,
 * nothing new in), each as it was at its default; and kinds of it (plate_kind), all in the same lines (the pool has no
 * room for more): the plate as it was; a room (every length read at 45 %); a hall and a cloud (diffused and wavering
 * more, longer and darker); shimmer (the plate with its sound an octave up fed back in: sh_buf, 4 KB of the pool). */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 442                                    /* 10 ms */
#define EXC DS(16)                                   /* the tank allpasses' modulation, samples */
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + 3 * EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + 3 * EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (3 * EXC + 2))
static float pl_buf[DL_TOTAL] FM_POOL;
static int32_t pl_clr;                               /* the tank's values still to clear (plate_kind) */
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;
static float pl_dk = 0.62f, pl_exc = (float)EXC;   /* the damping (1: none), the waver's depth (samples) */
static float pl_fz, pl_fz_to;                       /* the freeze, 0 .. 1 (gliding to pl_fz_to) */
/* the kind (plate_kind): its lengths (the lines' own at 100 %), the diffusers' gains, the waver (x Motion's, at most
 * 3 x EXC), the decay pushed (a hall longer, a room shorter) and the damping (x); shimmer's feed */
enum { RV_IN1, RV_IN2, RV_IN3, RV_IN4, RV_APL, RV_D1L, RV_AP2L, RV_D2L, RV_APR, RV_D1R, RV_AP2R, RV_D2R, RV_NLEN };
static const int16_t RV_LEN0[RV_NLEN] = {DS(142), DS(107), DS(379), DS(277), DS(672), DS(4453), DS(1800), DS(3720),
                                         DS(908), DS(4217), DS(2656), DS(3163)};
static const int16_t RV_TAP0[14] = {DS(266), DS(2974), DS(1913), DS(1996), DS(1990), DS(187), DS(1066),
                                    DS(353), DS(3627), DS(1228), DS(2673), DS(2111), DS(335), DS(121)};
static int rv_len[RV_NLEN], rv_tap[14], rv_kind;
static float rv_g1 = 0.75f, rv_g2 = 0.625f, rv_gt = -0.7f, rv_mod = 1.0f, rv_dadd, rv_dkm = 1.0f;
#define SH_N 2048                                   /* shimmer: ~46 ms, an octave up from two heads crossfading */
static int16_t sh_buf[SH_N] FM_POOL;
static int sh_i;
static float sh_ph, sh_lp, sh_fb;

static inline float tap(const dl_t *d, int k)          /* the value written k samples ago, 1..n */
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)   /* a fractional, moving length */
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline float sh_read(float d)                  /* shimmer's line, d samples ago, between two */
{
    int k = (int)d, j = sh_i - k, j1;
    float f = d - (float)k;
    j = j < 0 ? j + SH_N : j;
    j1 = j - 1 < 0 ? SH_N - 1 : j - 1;
    return ((float)sh_buf[j] + ((float)sh_buf[j1] - (float)sh_buf[j]) * f) * (1.0f / 16384.0f);
}
static inline float shimmer(float x)                  /* an octave up: each head's delay falls a sample a sample */
{
    float p2 = sh_ph + 0.5f, w1, y, v = x * 16384.0f;
    sh_buf[sh_i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
    p2 -= p2 >= 1.0f ? 1.0f : 0.0f;
    w1 = 1.0f - fm_fabsf(2.0f * sh_ph - 1.0f);         /* (0 where a head jumps back) */
    y = sh_read(2.0f + (float)(SH_N - 8) * (1.0f - sh_ph)) * w1 +
        sh_read(2.0f + (float)(SH_N - 8) * (1.0f - p2)) * (1.0f - w1);
    if (++sh_i >= SH_N)
        sh_i = 0;
    sh_ph += 1.0f / (float)(SH_N - 8);
    sh_ph -= sh_ph >= 1.0f ? 1.0f : 0.0f;
    return y;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], rv_len[RV_D2R]), fb_r = tap(&dl[L_D2L], rv_len[RV_D2L]),
          dec = pl_decay + rv_dadd, dk = pl_dk * rv_dkm, exc = pl_exc * rv_mod;
    dec = dec > 0.98f ? 0.98f : dec < 0.1f ? 0.1f : dec;
    dk = dk > 0.95f ? 0.95f : dk;
    exc = exc > (float)(3 * EXC) ? (float)(3 * EXC) : exc;
    if (rv_kind == FM_RV_SHIMMER)                    /* its octave up (before the freeze holds the input), less the
                                                       * longer the tail: the two together always die away */
        in += fm_clampf(0.3f * (0.95f - dec) * (1.0f / 0.4f), 0.0f, 0.3f) * sh_fb;
    if (pl_fz > 0.0f) {                               /* the freeze: no loss in the tank, nothing new in */
        dec += (0.9995f - dec) * pl_fz;
        dk += (1.0f - dk) * pl_fz;
        in *= 1.0f - pl_fz;
    }
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += 0.7f * (x - pl_bw);                     /* input bandwidth */
    x = allpass(&dl[L_IN1], rv_len[RV_IN1], pl_bw, rv_g1);
    x = allpass(&dl[L_IN2], rv_len[RV_IN2], x, rv_g1);
    x = allpass(&dl[L_IN3], rv_len[RV_IN3], x, rv_g2);
    x = allpass(&dl[L_IN4], rv_len[RV_IN4], x, rv_g2);
    {   /* the modulation: ~0.9 Hz, sine and cosine for the two halves */
        float s = lfo_s + 0.000128f * lfo_c, c = lfo_c - 0.000128f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)rv_len[RV_APL] + exc * lfo_s, x + dec * fb_l, rv_gt);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], rv_len[RV_D1L]);
    pl_damp_l += dk * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], rv_len[RV_AP2L], pl_damp_l * dec, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)rv_len[RV_APR] + exc * lfo_c, x + dec * fb_r, rv_gt);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], rv_len[RV_D1R]);
    pl_damp_r += dk * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], rv_len[RV_AP2R], pl_damp_r * dec, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], rv_tap[0]) + tap(&dl[L_D1R], rv_tap[1]) - tap(&dl[L_AP2R], rv_tap[2]) +
                  tap(&dl[L_D2R], rv_tap[3]) - tap(&dl[L_D1L], rv_tap[4]) - tap(&dl[L_AP2L], rv_tap[5]) -
                  tap(&dl[L_D2L], rv_tap[6]));
    *or_ = 0.6f * (tap(&dl[L_D1L], rv_tap[7]) + tap(&dl[L_D1L], rv_tap[8]) - tap(&dl[L_AP2L], rv_tap[9]) +
                   tap(&dl[L_D2L], rv_tap[10]) - tap(&dl[L_D1R], rv_tap[11]) - tap(&dl[L_AP2R], rv_tap[12]) -
                   tap(&dl[L_D2R], rv_tap[13]));
    if (rv_kind == FM_RV_SHIMMER) {                   /* the tail an octave up, softened, for the next sample's input */
        sh_lp += 0.45f * (shimmer((*ol + *or_) * 0.5f) - sh_lp);
        sh_fb = fm_tanhf(sh_lp);
    }
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
    for (i = 0; i < SH_N; i++)
        sh_buf[i] = 0;
    sh_i = 0;
    sh_ph = sh_lp = sh_fb = 0.0f;
}

/* the reverb's kind (fumi.h FM_RV_*): the lengths and gains; the tank cleared (what was in it rang at the old lengths) */
static void plate_kind(int k)
{
    /* scale %, the input diffusers' gains, the tank's, the waver (x Motion), the decay pushed, the damping (x) */
    static const struct {
        uint8_t scale;
        float g1, g2, gt, mod, dadd, dkm;
    } K[FM_RV_N] = {{100, 0.75f, 0.625f, -0.7f, 1.0f, 0.0f, 1.0f},      /* plate: as it was */
                    {45, 0.7f, 0.6f, -0.6f, 0.6f, -0.12f, 1.2f},        /* room: smaller, brighter, shorter */
                    {100, 0.8f, 0.7f, -0.75f, 1.5f, 0.06f, 0.85f},      /* hall: smoother, longer, darker */
                    {100, 0.85f, 0.8f, -0.85f, 2.5f, 0.1f, 0.7f},       /* cloud: a wash, wavering, long, dark */
                    {100, 0.75f, 0.625f, -0.7f, 1.0f, -0.08f, 1.0f}};   /* shimmer: the plate, a little shorter */
    int i;
    k = k < 0 || k >= FM_RV_N ? 0 : k;
    if (k == rv_kind && rv_len[0])
        return;
    rv_kind = k;
    for (i = 0; i < RV_NLEN; i++)
        rv_len[i] = (RV_LEN0[i] * K[k].scale + 50) / 100;
    for (i = 0; i < 14; i++)
        rv_tap[i] = (RV_TAP0[i] * K[k].scale + 50) / 100;
    rv_g1 = K[k].g1;
    rv_g2 = K[k].g2;
    rv_gt = K[k].gt;
    rv_mod = K[k].mod;
    rv_dadd = K[k].dadd;
    rv_dkm = K[k].dkm;
    pl_clr = DL_TOTAL;                                 /* (the tank: a piece a block, plate_clear_block) */
    pl_bw = 0.0f;
    for (i = 0; i < SH_N; i++)
        sh_buf[i] = 0;
    pl_damp_l = pl_damp_r = sh_lp = sh_fb = 0.0f;
}

/* the tank cleared after a kind's change, 1024 values a block (all 142 KB in one 0.7 ms block went over its time on
 * the FM-1); the wet stays off till it is done (fumi.c rv_xg) */
static void plate_clear_block(void)
{
    int32_t n = pl_clr < 1024 ? pl_clr : 1024, i;
    for (i = pl_clr - n; i < pl_clr; i++)
        pl_buf[i] = 0.0f;
    pl_clr -= n;
}

static void plate_size(float v01)                      /* the plate's decay: a small room to a long hall (past the
                                                       * middle on to a very long one: 0.97 at the top) */
{
    pl_decay = v01 <= 0.5f ? 0.35f + 0.55f * v01 : 0.625f + 0.69f * (v01 - 0.5f);
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
}
static void plate_tone(int v)                          /* the damping, 0..100: darker .. brighter (50 as it was) */
{
    pl_dk = 0.62f + (float)(v - 50) * (v <= 50 ? 0.0094f : 0.0066f);   /* (0.15 .. 0.95) */
}
static void plate_motion(int v) { pl_exc = (float)EXC * (float)v * (1.0f / 50.0f); }   /* (50 as it was) */
static void plate_freeze_block(void)                   /* the freeze glides in and out over ~0.1 s */
{
    pl_fz += (pl_fz_to - pl_fz) * 0.25f;
    if (fm_fabsf(pl_fz_to - pl_fz) < 1e-4f)
        pl_fz = pl_fz_to;
}
