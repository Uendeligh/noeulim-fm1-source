/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh */
/* STRING: a plucked string (Uendeligh, 2026; the Karplus-Strong idea, no outside code). A voice: a delay line one period
 * long, a one-pole low-pass and a loss in its loop; the pluck is a period of filtered noise fed in as it runs (so no
 * block pays for a whole line at once).
 *   RING   the seconds to -60 dB: 0.4 x 2^(RING / 6)
 *   TONE   the loop's low-pass: dark .. open
 *   HARD   the pluck's noise: dark (a finger) .. bright (a pick)
 *   PICK   where it is plucked: 1/2 .. 1/9 of the string (the comb a pluck makes)
 *   BEND   the pitch falls this many cents after the pluck; SHAKE: a slow vibrato that grows in (the gayageum's 농현)
 * The lines are in the pool (the voice's place is too small). State: ph[0] where it writes, ph[1] its line, ph[2] the
 * pluck's samples left, ph[3] the note's age in blocks, ph[4] the shake's phase, ph[5] a pluck to begin; s[0] the
 * low-pass (x 256), s[1] the pluck's noise filter (x 256). */

#define STR_N 1024u                             /* (a line: 43 Hz at the lowest; below, an octave up) */
#define STR_M (STR_N - 1u)
static int16_t str_line[FM_NVOICE][STR_N] FM_POOL;

static void str_begin(ev_t *v, int vi, int fresh)
{
    v->ph[1] = (uint32_t)vi;
    v->ph[3] = 0;
    v->ph[5] = 1;                               /* (the first block knows the pitch) */
    if (fresh) {
        uint32_t k;
        for (k = 0; k < STR_N; k++)
            str_line[vi][k] = 0;
        v->s[0] = v->s[1] = v->s[2] = v->s[3] = 0;
    }
}

static void str_block(ev_t *v, const int32_t *p, int32_t *mono)
{
    int16_t *L = str_line[v->ph[1]];
    uint32_t w = v->ph[0], left = v->ph[2], age = v->ph[3], pk, di;
    int32_t rng = v->rng, i;
    float ct = (float)p[4] * fm_expf(-(float)age * (1.0f / 120.0f));
    float a = 0.25f + 0.75f * (float)p[1] * (1.0f / 127.0f), h = 0.05f + 0.95f * (float)p[2] * (1.0f / 127.0f);
    float lp = (float)v->s[0] * (1.0f / 256.0f), nl = (float)v->s[1] * (1.0f / 256.0f);
    float apx = (float)v->s[2] * (1.0f / 256.0f), apy = (float)v->s[3] * (1.0f / 256.0f), per, g, df, eta, apc;
    if (age > 300u) {                           /* (0.2 s on: the shake grows in over the next 0.5 s, ~5.5 Hz) */
        float d = fm_minf(1.0f, (float)(age - 300u) * (1.0f / 700.0f));
        int32_t tri = (int32_t)(v->ph[4] >> 16) - 32768;
        ct += (float)p[5] * d * (float)(tri < 0 ? tri + 16384 : 16384 - tri) * (1.0f / 16384.0f);
        v->ph[4] += 261600u;
    }
    per = 4294967296.0f / (float)ev_inc_ct(v, (int32_t)ct);
    while (per > (float)STR_N - 8.0f)
        per *= 0.5f;
    df = fm_maxf(per - (1.0f - a) / a, 2.0f);   /* (the low-pass's own delay taken off) */
    di = (uint32_t)fm_maxf(fm_floorf(df - 0.5f), 1.0f);
    eta = df - (float)di;                       /* 0.5 .. 1.5: 1st-order allpass keeps high-register decay flat */
    apc = (1.0f - eta) / (1.0f + eta);
    g = fm_exp2f(-9.966f * per / (FM_SR * 0.4f * fm_exp2f((float)p[0] * (1.0f / 6.0f))));
    if (v->ph[5]) {
        v->ph[5] = 0;
        left = (uint32_t)per;
    }
    pk = (uint32_t)(per / (float)(2 + p[3]));
    for (i = 0; i < (int32_t)CTL; i++) {
        float x = (float)L[(w - di) & STR_M], y = apc * (x - apy) + apx, o, oc;
        apx = x;
        apy = y;
        lp += (y - lp) * a;
        o = lp * g;
        if (left) {                             /* the pluck, and the same less a bit back along the line (PICK) */
            float n = (float)((int32_t)noise32(&rng) >> 17), b;
            uint32_t q = (w - pk) & STR_M;
            nl += (n - nl) * h;
            o += nl;
            b = (float)L[q] - nl * 0.8f;
            L[q] = (int16_t)fm_clampf(b, -32000.0f, 32000.0f);
            left--;
        }
        oc = fm_clampf(o, -32000.0f, 32000.0f);
        L[w] = (int16_t)(oc >= 0.0f ? oc + 0.5f : oc - 0.5f);
        w = (w + 1u) & STR_M;
        mono[i] += (int32_t)lp;
    }
    v->ph[0] = w, v->ph[2] = left, v->ph[3] = age < 100000u ? age + 1u : age;
    v->s[0] = (int32_t)(lp * 256.0f), v->s[1] = (int32_t)(nl * 256.0f);
    v->s[2] = (int32_t)(apx * 256.0f), v->s[3] = (int32_t)(apy * 256.0f);
    v->rng = rng;
}
