/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh */
/* NOEULIM's engines besides FM, on the parts as the sounds FM_ENG_SLOT.. (fumi.h): MODAL
 * (shard.c, on phys_dsp.c's resonator), AIR (air.c), VOICE (formant.c), VA (analog.c), NOEULIM 3's (an earlier, unpublished edition) as
 * they were but for the voice they keep their state in: ev_t, in a voice's place for an FM note (fumi.c voice_t). A
 * sound is an engine and its own values (ENG_SND); the track mode's FM and Tone pages set the engine's (eng_params:
 * the same bytes, FM_TR_*, another meaning each), its Env page the envelope here, its Motion page the part's LFO (a
 * vibrato and a tremolo). fumi.c includes it after part_t; the gain, the pan, the release (余韻) and the rest after a
 * voice are fumi.c's, as an FM note's. */
#include "eng_dsp.c"
#include "phys_dsp.c"

typedef struct {
    uint32_t ph[8];                             /* the engine's phases (VA: SUPERSAW's seven) and counts (SHARD) */
    int32_t s[8];                               /* its filters (VA, AIR; VOICE: F1..F3 and the tilt) */
    int32_t rng;                                /* its random numbers (xorshift32) */
    int32_t p16;                                /* the pitch this block, 1/16 semitones from MIDI 0 (key tracking) */
    uint32_t inc;                               /* .. its phase increment */
    float env, gain;                            /* the envelope; this block's gain (it, the tremolo, the sound's level) */
    uint8_t snd, stage;                         /* the sound it began with (ENG_SND); the envelope's: 0 attack, 1 on */
    uint8_t fast;                               /* let go fast to make room (fumi.c eng_cut): the Modal's few modes only */
    px_modal_t m;                               /* SHARD's resonator */
} ev_t;
_Static_assert(sizeof(ev_t) <= sizeof(fm6_note_t), "an engine's voice in an FM note's place");

static inline uint32_t ev_inc(const ev_t *v, int32_t d16)   /* the note d16 / 16 semitones off: its phase increment */
{
    return d16 ? (uint32_t)((float)v->inc * fm_exp2f((float)d16 * (1.0f / 192.0f))) : v->inc;
}
static inline uint32_t ev_inc_ct(const ev_t *v, int32_t ct) { return (uint32_t)((float)v->inc * fm_exp2f((float)ct * (1.0f / 1200.0f))); }
static uint32_t pow2_q16(int32_t d16) { return (uint32_t)(65536.0f * fm_exp2f((float)d16 * (1.0f / 192.0f))); }   /* 2^(d16 / 192), Q16 */

#include "analog.c"
#include "formant.c"
#include "air.c"
#include "shard.c"
#include "string.c"
#include "phase.c"

/* the sounds: an engine, its first and fourth knob's own (the track mode's K1 and K4 of its page, kept + 1 as an FM
 * patch's Algorithm and Feedback are), its own four (0..127: the engine's, where the track mode steps from), the
 * envelope (attack ms, decay ms to the sustain, the sustain %) and its level (a note's RMS: its first second as the FM
 * Harp's, the held ones' seconds 2 .. 4 as the Soft Pad's: tests/host/eng_test.c) */
typedef struct {
    uint8_t eng, ab[2], p[4];
    uint16_t att, dec;
    uint8_t sus;
    float lv;
} esnd_t;
static const esnd_t ENG_SND[FM_NESND] = {
    {FM_ENG_MODAL, {4, 0}, {0, 45, 0, 40}, 0, 3000, 100, 13.3f},    /* Wood: MATERIAL 16 */
    {FM_ENG_MODAL, {12, 0}, {0, 55, 0, 40}, 0, 3000, 100, 14.6f},   /* Stone: 49 */
    {FM_ENG_MODAL, {20, 0}, {0, 60, 0, 40}, 0, 3000, 100, 14.5f},   /* Glass: 81 */
    {FM_ENG_MODAL, {28, 0}, {0, 70, 0, 40}, 0, 3000, 100, 14.1f},   /* Metal: 114 */
    {FM_ENG_AIR, {AIR_WIND, 1}, {0, 0, 70, 0}, 1500, 2000, 100, 7.3f},   /* Wind: TONE the note, MOTION 70, GRIT 18 */
    {FM_ENG_VOICE, {12, 1}, {0, 0, 40, 0}, 400, 2000, 100, 5.5f},   /* Choir: O, SHIFT 0, BUZZ 40, BREATH 18 */
    {FM_ENG_VA, {WAVE_SAW, 2}, {0, 10, 80, 0}, 300, 2000, 100, 5.5f},   /* Analog: DETUNE 10, CUTOFF 80, RESONANCE 36 */
    {FM_ENG_STRING, {15, 3}, {30, 60, 40, 12}, 0, 3000, 100, 14.2f},     /* Gayageum: RING 15, BEND 30, SHAKE 12, PICK 1/5 */
    {FM_ENG_STRING, {21, 5}, {0, 110, 90, 0}, 0, 3000, 100, 6.3f},      /* Zither: long and open, plucked near the end */
    {FM_ENG_MODAL, {26, 0}, {0, 110, 40, 40}, 1200, 3000, 100, 3.4f},  /* Bowl: a Metal rubbed; p[2] here its bow */
    /* NOEULIM 2026-11-08: held sounds for the scenes' drones and basses, each its own colour */
    {FM_ENG_VOICE, {16, 5}, {0, 0, 12, 0}, 500, 2000, 100, 5.5f},   /* Flute: U, little buzz, much breath (a daegeum) */
    {FM_ENG_VOICE, {14, 0}, {0, 0, 70, 0}, 700, 2500, 100, 4.6f},   /* Hum: between O and U, the buzz, no breath */
    {FM_ENG_VA, {WAVE_SAW, 1}, {0, 22, 58, 0}, 800, 2500, 90, 9.0f},   /* Strings: a darker saw, slow to speak (bowed) */
    {FM_ENG_VA, {WAVE_SAW, 0}, {0, 70, 100, 0}, 1200, 3000, 100, 5.5f},   /* Glow: the saw wide apart, open (the seven
                                                                        * saws took a third more than FM) */
    /* the simple tones (2026-11-08): a triangle (the Sunset Sea's, warm) and a sine a few cents
     * apart (the Aurora's, clear, slowly beating); struck (no sustain: they die away) and held */
    {FM_ENG_VA, {WAVE_TRI, 0}, {0, 0, 72, 0}, 4, 2400, 0, 12.7f},        /* Tri */
    {FM_ENG_VA, {WAVE_SINE, 0}, {0, 3, 127, 0}, 6, 3600, 0, 9.2f},      /* Sine */
    {FM_ENG_VA, {WAVE_TRI, 0}, {0, 6, 64, 0}, 1400, 2000, 100, 6.4f},   /* Tri Pad */
    {FM_ENG_VA, {WAVE_SINE, 0}, {0, 2, 127, 0}, 2200, 2000, 100, 4.4f},   /* Sine Pad */
    /* the two scenes' accents, unlike their high notes (the user: they ran together) */
    {FM_ENG_VA, {WAVE_SQR, 0}, {0, 0, 52, 0}, 4, 2600, 0, 28.0f},       /* Hollow: a square filtered low (the sea's) */
    {FM_ENG_VA, {WAVE_SINE, 0}, {0, 5, 127, 0}, 350, 2800, 0, 6.4f},     /* Sine Swell: a sine that blooms (the aurora's) */
    /* 2026-11-10 */
    {FM_ENG_STRING, {24, 6}, {45, 46, 85, 20}, 0, 3000, 100, 15.4f},    /* Geomun: a geomungo: dark, struck hard near
                                                                         * the bridge, a deep bend and a wide shake */
    {FM_ENG_VA, {WAVE_SQR, 1}, {0, 4, 60, 0}, 600, 2000, 100, 9.1f},    /* Reed: a square filtered, held (a clarinet's hollow) */
    /* the Phase engine's (phase.c): ab[] its WAVE and WAVE2, p[1] DETUNE, p[2] DCW */
    {FM_ENG_PHASE, {6, 0}, {0, 6, 50, 0}, 1500, 2500, 100, 9.5f},        /* Halo: the triangle resonance, a glass pad */
    {FM_ENG_PHASE, {3, 0}, {0, 8, 40, 0}, 900, 2500, 100, 3.7f},         /* Veil: the double sine, soft and hollow */
    {FM_ENG_PHASE, {5, 0}, {0, 0, 110, 0}, 3, 2200, 0, 15.1f},           /* Glint: the saw resonance, sweeping down as it dies */
    /* 2026-11-14 (a candidate): a bass that speaks at once and stays in the
     * middle: one saw (hardly detuned) filtered low, so its first few partials carry it where a small speaker plays */
    {FM_ENG_VA, {WAVE_SAW, 0}, {0, 2, 52, 0}, 25, 900, 85, 12.0f},       /* Soft Bass (its level: the Deep Pad's an
                                                                         * octave or two under A2, the test's A4 within 4 dB) */
    /* 2026-12-05: Phase 1 non-FM sounds */
    {FM_ENG_AIR, {AIR_SURF, 2}, {0, 0, 40, 0}, 1800, 4000, 100, 9.0f},   /* Foam: low-passed surf drone */
    {FM_ENG_AIR, {AIR_DUST, 4}, {0, 0, 25, 0}, 600, 3000, 70, 148.0f},   /* Drift: dry snow grains drone */
    {FM_ENG_AIR, {AIR_RAIN, 5}, {0, 0, 60, 0}, 8, 1400, 0, 40.0f},       /* Drip: pitched raindrop accent */
    {FM_ENG_VOICE, {8, 1}, {0, 0, 88, 0}, 70, 1600, 100, 4.75f},         /* Piri: vowel I, high buzz, little breath */
    {FM_ENG_VA, {WAVE_SAW, 0}, {0, 8, 46, 0}, 900, 2400, 100, 18.0f},    /* Under: slow dark saw for bass */
    {FM_ENG_STRING, {8, 1}, {10, 34, 22, 5}, 0, 1400, 100, 23.1f},       /* Mute: short finger-plucked string */
    {FM_ENG_MODAL, {6, 0}, {0, 28, 0, 8}, 0, 900, 0, 26.6f},             /* Tube: short bamboo tube accent */
};
/* what a voice of each engine takes, in quarters of an FM voice's time: the FM-1's, measured (
 * 2026-11-01, four notes struck over and over, the scene stopped: FM Harp ~4.3 % a voice, Modal ~10.5..11.3, Air ~3.8,
 * Voice ~7, VA ~3.8 and uneven); the voices never take more than twelve FM voices would (fumi.c eng_budget). The
 * Modal's 14 (measured ~10.5): three at once at most, its time unsteady block to block (four took ~70 % alone, and
 * with the scene past 100 % at moments: the xruns) */
static const uint8_t ENG_COST[FM_NENG] = {4, 14, 4, 7, 4, 4, 4};   /* (the Phase's: the host's ratio, not the FM-1's) */
#define ENG_BUDGET (4 * FM_NVOICE)
static const uint8_t SH_TRAIL[8] = {0, 21, 29, 36, 46, 61, 89, 127};   /* Hits: 1, 2, 3, 4, 6, 10, 20, 40 (shard_hits) */

/* the engine's parameters from its sound and its track (fumi.h FM_TR_*: the FM page's Algorithm, Ratio, Index (EDIT's
 * Bright: bright) and Feedback, the Tone page's Partials, Detune, Snap and Touch); vel: the note's velocity; mv: the
 * part's motion and its scene's tone (fumi.c part_t.mv, about -1..2: a bass's motion 1 and the tone 1; 0: as the sound is), each engine its own way */
static void eng_params(const esnd_t *S, const int8_t *r, int bright, float mv, int vel, int32_t *p)
{
    static const int8_t R0[FM_TRN];
    int a1, a4;
    if (!r)
        r = R0;
    a1 = r[FM_TR_ALG] > 0 ? r[FM_TR_ALG] - 1 : S->ab[0];
    a4 = tr_clamp(r[FM_TR_FB] > 0 ? r[FM_TR_FB] - 1 : S->ab[1], 0, 7);
    switch (S->eng) {
    case FM_ENG_MODAL:                          /* Material, Ring, Bright, Hits; Position, Bow, Grit, Touch */
        p[0] = tr_clamp(a1, 0, 31) * 127 / 31;
        p[1] = tr_clamp(S->p[1] + 5 * tr_clamp(r[FM_TR_RATIO], -12, 12), 0, 127);
        p[2] = SH_TRAIL[a4];
        p[3] = tr_clamp(S->p[3] + 12 * tr_clamp(r[FM_TR_SNAP], -7, 7), 0, 127);
        p[4] = (int32_t)(((float)bright + 2.0f * mv) * 3000.0f);
        p[5] = 2580 + 645 * tr_clamp(r[FM_TR_PARTIAL], -4, 12);   /* (NOEULIM 3's PHYS POS 20 x 129) */
        p[6] = tr_clamp(tr_clamp(r[FM_TR_DETUNE], 0, 7) * 4681 + S->p[2] * 500, 0, 32767);   /* (7: 0.5) */
        p[7] = tr_clamp(r[FM_TR_TOUCH], -7, 7) * (vel - 90) * 60;
        return;
    case FM_ENG_AIR:                            /* Kind, Tone (3 semitones a step), Motion, Grit */
        p[0] = tr_clamp(a1, 0, AIR_NKIND - 1);
        p[1] = tr_clamp(64 + tr_clamp(r[FM_TR_RATIO], -12, 12) * 16 / 3 + (int)(mv * 16.0f), 0, 127);   /* (its band) */
        p[2] = tr_clamp(S->p[2] + 8 * bright, 0, 127);
        p[3] = a4 * 18;
        return;
    case FM_ENG_VOICE:                          /* Vowel (A 0, E 4, I 8, O 12, U 16), Shift, Buzz, Breath */
        p[0] = tr_clamp(tr_clamp(a1, 0, 16) * 127 / 16 - (int)(mv * 24.0f), 0, 127);   /* (opening: toward A) */
        p[1] = 12 + tr_clamp(r[FM_TR_RATIO], -12, 12);
        p[2] = tr_clamp(S->p[2] + 12 * bright + (int)(mv * 12.0f), 0, 127);
        p[3] = a4 * 18;
        return;
    case FM_ENG_STRING:                         /* Ring, Tone, Hard, Pick; Bend, Shake, -, Touch (string.c) */
        p[0] = tr_clamp(a1, 0, 31);
        p[1] = tr_clamp(S->p[1] + 5 * tr_clamp(r[FM_TR_RATIO], -12, 12) + (int)(mv * 20.0f), 0, 127);
        p[2] = tr_clamp(S->p[2] + 8 * bright + tr_clamp(r[FM_TR_TOUCH], -7, 7) * (vel - 90) / 8, 0, 127);
        p[3] = a4;
        p[4] = tr_clamp(S->p[0] + 10 * tr_clamp(r[FM_TR_PARTIAL], -7, 12), 0, 150);
        p[5] = tr_clamp(S->p[3] + 6 * tr_clamp(r[FM_TR_DETUNE], 0, 7), 0, 60);
        return;
    case FM_ENG_PHASE:                          /* Wave, Detune, Bend (DCW), Wave 2 (phase.c: p[1] WAVE2, p[3] DETUNE) */
        p[0] = tr_clamp(a1, 0, 7);
        p[1] = a4;
        p[2] = tr_clamp(S->p[2] + 6 * bright + (int)(mv * 30.0f), 0, 127);
        p[3] = tr_clamp(S->p[1] + 5 * tr_clamp(r[FM_TR_RATIO], -12, 12), 0, 127);
        return;
    default:                                    /* VA: Wave, Detune, Cutoff, Resonance */
        p[0] = tr_clamp(a1, 0, NWAVE - 1);
        p[1] = tr_clamp(S->p[1] + 5 * tr_clamp(r[FM_TR_RATIO], -12, 12), 0, 127);
        p[2] = tr_clamp(S->p[2] + 6 * bright + (int)(mv * 24.0f), 0, 127);
        p[3] = a4 * 18;
        p[4] = mv > 0.0f ? (int32_t)(fm_minf(mv, 1.5f) * 9000.0f) : 0;   /* (a sine's, a triangle's: its 2nd harmonic) */
        return;
    }
}

static uint32_t eng_seeds;
/* a note of sound snd on part pt's track; fresh: from silence; cut_env: restart attack (released or stolen);
 * cut_buf: clear resonator/string (stolen or sound changed) */
static void eng_begin(ev_t *e, int snd, const part_t *pt, int vel, int fresh, int cut_env, int cut_buf, int vi)
{
    const esnd_t *S = &ENG_SND[snd];
    int32_t p[8];
    int diff = e->snd != (uint8_t)snd;
    if (fresh) {
        uint32_t i;
        for (i = 0; i < 8u; i++)
            e->ph[i] = 0, e->s[i] = 0;
        e->rng = (int32_t)((++eng_seeds * 2654435761u) | 1u);   /* (each voice its own) */
        e->env = 0.0f;
    } else if (cut_env || diff) {
        e->env = 0.0f;
    }
    e->snd = (uint8_t)snd;
    e->stage = 0;
    e->fast = 0;
    switch (S->eng) {
    case FM_ENG_MODAL:
        FM_FAR(eng_params)(S, part_rec[pt - parts], pt->ed[FM_ED_BRIGHT], pt->mv, vel, p);
        shard_begin(e, p, fresh || cut_buf || diff);
        break;
    case FM_ENG_STRING:
        str_begin(e, vi, fresh || cut_buf || diff);
        break;
    case FM_ENG_AIR:
        if (fresh)
            air_begin(e);
        break;
    case FM_ENG_VOICE:
        if (fresh)
            formant_begin(e);
        break;
    case FM_ENG_PHASE:
        if (fresh)
            phase_begin(e);
        break;
    default:
        if (fresh)
            va_begin(e);
        break;
    }
}

/* a block of voice e on part pt at cents from A4 (vel its velocity) into bus (Q24, as an FM note's), its gain in
 * e->gain. 0: it has ended (rung out, or its envelope at 0) */
static int eng_block(ev_t *e, const part_t *pt, float cents, int vel, int32_t *bus)
{
    const esnd_t *S = &ENG_SND[e->snd];
    const int8_t *r = part_rec[pt - parts];
    float lfo = (float)pt->lfo_v * (1.0f / 16777216.0f), dl = (float)pt->lfo_d * (1.0f / 16777216.0f);
    float ta = (float)S->att, td = (float)S->dec * fm_exp2f((float)pt->ed[FM_ED_DECAY] * 0.5f), sl;
    int32_t p[8], mono[CTL], k, pk = 0;
    FM_FAR(eng_params)(S, r, pt->ed[FM_ED_BRIGHT], pt->mv, vel, p);
    cents += (2.0f * lfo - 1.0f) * dl * (float)pt->pat[FP_LPMD] * 0.5f;   /* the Motion page's Vibrato (99: 50 cents) */
    e->p16 = (int32_t)fm_floorf((cents + 6900.0f) * 0.16f + 0.5f);
    e->inc = (uint32_t)fm_minf(fm_exp2f(cents * (1.0f / 1200.0f)) * (440.0f / FM_SR * 4294967296.0f), 1.8e9f);
    for (k = 0; k < (int32_t)CTL; k++)
        mono[k] = 0;
    switch (S->eng) {
    case FM_ENG_MODAL: shard_block(e, p, mono, 32767, 32767); break;
    case FM_ENG_AIR: air_block(e, p, mono, 32767, 32767); break;
    case FM_ENG_VOICE: formant_block(e, p, mono, 32767, 32767); break;
    case FM_ENG_STRING: str_block(e, p, mono); break;
    case FM_ENG_PHASE:
        if (!S->sus)                            /* a struck one: the bend falls with its envelope (CZ's DCW envelope) */
            p[2] = (int32_t)((float)p[2] * e->env);
        phase_block(e, p, mono, 32767, 32767);
        break;
    default: va_block(e, p, mono, 32767, 32767); break;
    }
    for (k = 0; k < (int32_t)CTL; k++) {
        int32_t a = mono[k] < 0 ? -mono[k] : mono[k];
        bus[k] = mono[k] * 512;                 /* (Q15 to Q24: an FM carrier's full scale) */
        pk = a > pk ? a : pk;
    }
    /* the envelope: Attack (EDIT's: + slower, from 10 ms at least; - faster) to the top, then Decay (+ longer) to the
     * Sustain (the track's: 1/7 of the way a step) */
    sl = fm_clampf((float)S->sus * 0.01f + (float)(r ? tr_clamp(r[FM_TR_SUSTAIN], -7, 7) : 0) * (1.0f / 7.0f), 0.0f, 1.0f);
    if (pt->ed[FM_ED_ATTACK])
        ta = fm_minf(20000.0f, fm_maxf(ta, pt->ed[FM_ED_ATTACK] > 0 ? 10.0f : 0.0f) * fm_exp2f((float)pt->ed[FM_ED_ATTACK] * 0.9f));
    if (!e->stage) {
        e->env += ta > BLK_MS ? BLK_MS / ta : 1.0f;
        if (e->env >= 1.0f) {
            e->env = 1.0f;
            e->stage = 1;
        }
    } else
        e->env = sl + (e->env - sl) * fm_expf(-6.9078f * BLK_MS / td);
    e->gain = e->env * S->lv * (1.0f - dl * lfo * (float)pt->pat[FP_LAMD] * (0.7f / 99.0f));   /* (Tremolo) */
    if (S->eng == FM_ENG_MODAL && !pk && !e->ph[0] && !e->ph[3] && !p[6] && !e->m.e1 && !e->m.e2)
        return 0;                               /* rung out, no hit to come, no bow */
    if (S->eng == FM_ENG_STRING && pk < 8 && !e->ph[2] && !e->ph[5])
        return 0;                               /* rung out */
    return !(e->stage && sl <= 0.0f && e->env < 1e-4f);
}
