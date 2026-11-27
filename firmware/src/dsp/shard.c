/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh
 * The output's soft limit: Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments; GR!MM changes:
 * Copyright (C) 2026 GR!MM */
/* SHARD: struck mineral (Uendeligh, 2026; from an earlier, unpublished edition). A voice: the modal resonator
 * (phys_dsp.c, DaisySP's, MIT, as Felucca ported it) struck again and again inside one note, a trail of hits that falls
 * away; after each hit, for a moment, the resonator's own Dust (its bowed exciter) crumbles in it. Outside code: the
 * resonator, and the output's soft limit (the a > 24000 lines: Felucca's eng_phys.c by way of GR!MM's phys.c, GPL-3.0).
 *   MATERIAL  the partials and brightness: WOOD (near harmonic, dark) .. STONE .. GLASS .. METAL (stretched, bright)
 *   RING      the decay (the resonator's damping)
 *   TRAIL     the hits a note: 0 one; up to ~40, closer and closer (0: ~0.4 s apart, 127: ~30 ms), each softer
 *   GRIT      the dust after a hit, the trail's timing and loudness thrown about, each hit's pitch off by up to 1/4
 *             semitone
 * NOEULIM 4's (eng.c, the track mode): p[4] the brightness's offset (Q16), p[5] where it is struck (Q16; NOEULIM 3's PHYS
 * POS 20 as it was), p[6] a bow that sustains it between the hits (Q16, 0: none, as it was), p[7] the hits' accent's
 * offset (the velocity's reach); all 0 but the place: NOEULIM 3's sound.
 * State: v->m the resonator, ph[0] the hits left, ph[1] the blocks till the next, ph[2] the next one's strength (Q16),
 * ph[3] the dust's blocks left, ph[4] the hit's pitch offset (1/16 semitones), ph[5] the hits a note, ph[6] the dust's
 * level (Q16). */

enum { SH_WOOD, SH_STONE, SH_GLASS, SH_METAL, SH_NMAT };
#define SHARD_DUST 34u                          /* the dust after a hit, blocks (~25 ms) */
#define SHARD_GAIN 28000                        /* output: as PHYS MODAL's */

static uint32_t shard_hits(int32_t trail) { return 1u + (uint32_t)(trail * trail) / 410u; }   /* (127: 40) */

static void shard_begin(ev_t *v, const int32_t *p, int fresh)   /* a note; from silence: the resonator at rest */
{
    if (fresh) {
        uint32_t i, *w = (uint32_t *)&v->m;
        for (i = 0; i < sizeof v->m / 4u; i++)
            w[i] = 0;
        v->m.rng = noise32(&v->rng) | 1u;
    }
    v->m.trig = 0;                              /* (the first hit sets it) */
    v->ph[5] = v->ph[0] = shard_hits(clamp(p[2], 0, 127));
    v->ph[1] = v->ph[3] = v->ph[4] = v->ph[6] = 0;
    v->ph[2] = 65536;
}

static void shard_block(ev_t *v, const int32_t *p, int32_t *mono, int32_t amp0, int32_t amp1)
{
    px_modal_t *M = &v->m;
    int32_t mat = clamp(p[0], 0, 127), dmp = clamp(p[1], 0, 127) * 516, trail = clamp(p[2], 0, 127);
    int32_t grit = clamp(p[3], 0, 127), y[CTL], ax[CTL], damp = amp1 - amp0, acc, bow = 0, cur = 65536, i;
    int32_t strc = 13107 + mat * 413, brit = 13107 + mat * 361 + p[4];   /* (0.2 .. 1, 0.2 .. 0.9) */
    px_modal_blk_t B;
    if (strc > 65535) strc = 65535;
    if (v->ph[1]) {                             /* between hits: the dust fading */
        v->ph[1]--;
        if (v->ph[3]) bow = (int32_t)((v->ph[6] * v->ph[3]--) / SHARD_DUST);
        acc = 58982;
        brit += (int32_t)(v->ph[3] * 380u);     /* (the dust's density: brightness^4, a few hundred hits a second) */
        if (p[6] > bow) bow = p[6];             /* (NOEULIM 4: the bow, between the hits) */
    } else if (v->ph[0]) {                      /* a hit */
        uint32_t k = v->ph[5] - v->ph[0]--, r = (uint32_t)noise32(&v->rng);
        int32_t iv = ((30 + (127 - trail) * 3) * 1411) >> 10, s;   /* (ms -> blocks) */
        cur = (int32_t)v->ph[2];
        M->trig = 1;
        acc = clamp(32768 + (cur >> 1) + p[7], 0, 65536);   /* (a soft hit duller too) */
        v->ph[4] = (uint32_t)(((int32_t)(r % 9u) - 4) * grit / 127);
        iv += ((int32_t)((r >> 8) % (uint32_t)(iv + 1)) - iv / 2) * grit / 127;
        v->ph[1] = (uint32_t)(iv < 2 ? 2 : iv);
        v->ph[3] = grit ? SHARD_DUST : 0, v->ph[6] = (uint32_t)(grit * 160);   /* (up to 0.3) */
        s = 65536 - (int32_t)((k + 1u) * 55705u / v->ph[5]);   /* the next: softer, to 15 % */
        s -= (int32_t)(((int64_t)s * (int32_t)((r >> 16) & 32767u) * grit) >> 23);   /* (GRIT: up to half off) */
        v->ph[2] = (uint32_t)s;
    } else {
        acc = 58982;
        bow = p[6];
    }
    px_modal_block(&B, M, ev_inc(v, (int32_t)v->ph[4]), strc, clamp(brit, 0, 65535), dmp, acc, p[5], bow,
                   v->fast ? 3u : PX_NMODE);   /* (let go fast: its last ~10 ms on the three lowest) */
    if (B.strike) B.strike = px_m(B.strike, cur, 16);   /* (the trail's fall: louder than the accent alone) */
    px_modal_run(&B, M, y, ax, CTL);
    for (i = 0; i < (int32_t)CTL; i++) {        /* (as PHYS: the knee caps a hit) */
        int32_t s = px_m(y[i], SHARD_GAIN, 20), a = s < 0 ? -s : s;
        if (a > 24000) {
            a = 24000 + (softclip(clamp(a - 24000, 0, 1 << 20) * 2) >> 1);
            s = s < 0 ? -a : a;
        }
        mono[i] += mulq15(mulq15(s, amp_at(amp0, damp, i)), VOICE_LV) << 1;
    }
}
