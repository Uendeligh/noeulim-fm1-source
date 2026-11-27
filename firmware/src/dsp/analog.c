/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * GR!MM changes: Copyright (C) 2026 GR!MM
 * Portions Copyright (C) 2026 Uendeligh */
/* GR!MM's VA engine: Felucca's ANALOG engine (hugelton/Felucca firmware/src/eng_analog.c analog_osc and
 * analog_note_on), taken over without Felucca's framework: the loop of WAVE SAW and SQR (two band-limited
 * oscillators, OSC 2 DTN cents above OSC 1, MIX at 64), the cutoff with key tracking (KTR at Felucca's default, 64),
 * the low-pass and the soft knee after it. NOISE and DRIVE stay out (Felucca's defaults: off). Its DSP: eng_dsp.c.
 * GR!MM's own: WAVE SUPERSAW (seven saws spread by DETUNE, after Adam Szabo's analysis of the JP-8000's).
 * NOEULIM's own (2026-11-08): WAVE SINE and TRI, the two oscillators as SAW's but a sine (sine_i) or a
 * triangle (the phase folded: its overtones fall 12 dB an octave, little to alias), for the soft simple tones.
 * (NOEULIM 4, Uendeligh: NOEULIM 3's analog.c (an earlier, unpublished edition) on eng.c's voice state; the pitch eng.c's, in float.)
 * An engine of eng.c: va_begin, va_block (CTL frames of a voice, its four parameters p: WAVE, DETUNE, CUTOFF,
 * RESONANCE). */

#define NSAW 7u                                 /* SUPERSAW's saws */
#define VOICE_LV 8000                           /* a voice's peak (Q15) */
enum { WAVE_SAW, WAVE_SQR, WAVE_SUPER, WAVE_SINE, WAVE_TRI, NWAVE };

static inline int32_t osc_tri(uint32_t ph)      /* a triangle, Q15, a full cycle over 2^32 (from -1 at 0) */
{
    return (int32_t)((ph & 0x80000000u ? ~ph : ph) >> 15) - 32768;
}

static void va_begin(ev_t *v)                   /* a note from silence (Felucca analog_note_on) */
{
    uint32_t k;
    v->s[0] = v->s[1] = 0;                      /* the filter */
    for (k = 0; k < NSAW; k++)                  /* free-running saws: SUPERSAW's at random phases (xorshift32) */
        v->ph[k] = noise32(&v->rng);
    v->ph[1] = v->ph[0] + 0x40000000u;          /* SAW / SQR: OSC 2 a quarter cycle on, as Felucca */
}

/* CTL frames of voice v, added to mono[] (eng_analog.c analog_osc's loop for SAW / SQR, GR!MM's SUPERSAW) */
static void va_block(ev_t *v, const int32_t *p, int32_t *mono, int32_t amp0, int32_t amp1)
{
    int32_t wave = p[0], det = p[1], p16 = v->p16, i, bloom = p[4];
    int32_t cut = (p[2] << 8) + ((64 * (p16 - 60 * 16)) >> 4);   /* KTR 64 */
    int32_t ic1 = v->s[0], ic2 = v->s[1], damp = amp1 - amp0;
    uint32_t inc1 = v->inc;
    tsvf_t flt;
    tsvf_coef(&flt, cut, p[3]);
    if (wave == WAVE_SUPER) {
        uint32_t inc[NSAW], ph[NSAW], k;
        int32_t spread = det * 258;             /* DETUNE 0..127 -> Q15 of the full spread */
        for (k = 0; k < NSAW; k++) {
            inc[k] = inc1 + (uint32_t)((int32_t)(inc1 >> 15) * ((SSAW_OFF_Q15[k] * spread) >> 15));
            ph[k] = v->ph[k];
        }
        for (i = 0; i < (int32_t)CTL; i++) {
            int32_t mid = 0, side = 0, s, y;
            for (k = 0; k < NSAW; k++) {
                int32_t o = osc_saw(ph[k], inc[k]);
                if (k == NSAW / 2u)
                    mid = o;
                else
                    side += o;
                ph[k] += inc[k];
            }
            s = mulq15(mid, 9830) + mulq15(side, 4915);                 /* the middle saw 0.3, each side one 0.15 */
            y = soft_knee(tsvf_lp(&flt, s >> 1, &ic1, &ic2), 16000) << 1;
            mono[i] += mulq15(mulq15(y, amp_at(amp0, damp, i)), VOICE_LV);
        }
        for (k = 0; k < NSAW; k++)
            v->ph[k] = ph[k];
    } else {
        uint32_t inc2 = det ? ev_inc_ct(v, det) : inc1;                    /* DTN in cents */
        uint32_t ph0 = v->ph[0], ph1 = v->ph[1];
        for (i = 0; i < (int32_t)CTL; i++) {
            int32_t a, b, s, y;
            if (wave == WAVE_SQR) {
                a = osc_pulse(ph0, inc1, 0x80000000u);
                b = osc_pulse(ph1, inc2, 0x80000000u);
            } else if (wave == WAVE_SINE) {
                a = sine_i(ph0);
                b = sine_i(ph1);
            } else if (wave == WAVE_TRI) {
                a = osc_tri(ph0);
                b = osc_tri(ph1);
            } else {
                a = osc_saw(ph0, inc1);
                b = osc_saw(ph1, inc2);
            }
            if (bloom && wave >= WAVE_SINE) {     /* (the part's tone: the 2nd harmonic in, a sine's and a triangle's) */
                a += mulq15(sine_i(ph0 << 1), bloom);
                b += mulq15(sine_i(ph1 << 1), bloom);
            }
            ph0 += inc1;
            ph1 += inc2;
            s = mulq15(a, 16255) + mulq15(b, 16512);                    /* MIX 64: m1 = 32767 - 64 * 258, m2 */
            y = soft_knee(tsvf_lp(&flt, s >> 1, &ic1, &ic2), 16000) << 1;
            mono[i] += mulq15(mulq15(y, amp_at(amp0, damp, i)), VOICE_LV);
        }
        v->ph[0] = ph0;
        v->ph[1] = ph1;
    }
    v->s[0] = ic1;
    v->s[1] = ic2;
}
