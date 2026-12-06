/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Uendeligh */
/* dsp/eng.c: NOEULIM's engines besides FM on the host, each of their seven sounds against the FM Harp: it sounds (and
 * no NaN), about as loud, its voices end after their release, twelve asked: as many as the budget lets sound
 * (fumi.c eng_budget), no clip; the Modal's Hits (more hits:
 * still sounding where One has faded); and the time a voice takes, against an FM voice's (printed: the host's, a
 * guide to the FM-1's, not its measure). */
#define _POSIX_C_SOURCE 200809L                   /* (clock_gettime under -std=c99 on glibc) */
#include <string.h>
#include <time.h>
#include "tu.h"
#include "../../firmware/src/dsp/fumi.c"

void fm_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

static int32_t blk[2 * 256];
static char msg[160];
#define CHECKF(ok, ...) do { snprintf(msg, sizeof msg, __VA_ARGS__); CHECK(msg, ok); } while (0)
static int8_t rec[FM_TRN];

static double run_bright;                         /* the last run's brightness: its slope's RMS over its own */
static float run(int n, double *rms)              /* n blocks of 256; the peak (left), the RMS */
{
    int i, k;
    float pk = 0.0f, was = 0.0f;
    double ss = 0.0, sd = 0.0;
    for (i = 0; i < n; i++) {
        fm_render(blk, 256, 4096);
        for (k = 0; k < 256; k++) {
            float l = (float)blk[2 * k] / 8388608.0f;
            if (l != l)
                return -1.0f;
            ss += (double)l * l;
            sd += (double)(l - was) * (l - was);
            was = l;
            pk = fabsf(l) > pk ? fabsf(l) : pk;
        }
    }
    if (rms)
        *rms = sqrt(ss / (256.0 * n));
    run_bright = ss > 0.0 ? sqrt(sd / ss) : 0.0;
    return pk;
}
static double db(double x) { return 20.0 * log10(x > 1e-9 ? x : 1e-9); }
static void start(int slot)
{
    fm_init();
    eng_seeds = 0;                                /* (each run's noise from the same seeds: runs compare) */
    formant_nz = 0x2545F491;
    memset(rec, 0, sizeof rec);
    fm_part_rec(1, rec);
    fm_part_level(1, 100);
    fm_part_release(1, 1500);
    fm_part_patch(1, slot);
    run(2, NULL);
}
static double ns_now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
static double block_ns(int slot, int nv)          /* ns a block (256 frames) with nv notes just struck, the reverb on
                                                   * (a struck sound rung out costs nothing: its first 0.2 s) */
{
    int r, k;
    double best = 1e30;
    for (r = 0; r < 7; r++) {                     /* (the fastest of seven: the host's own noise out) */
        double t0;
        start(slot);
        for (k = 0; k < nv; k++)
            fm_voice(FM_VOICE_ID + k, 1, -1200.0f + 150.0f * (float)k, 90, 64, 0);
        run(1, NULL);
        t0 = ns_now();
        run(34, NULL);
        t0 = (ns_now() - t0) / 34.0;
        best = t0 < best ? t0 : best;
    }
    return best;
}

int main(void)
{
    static const char *const NAME[FM_NESND] = {"Wood", "Stone", "Glass", "Metal", "Wind", "Choir", "Analog", "Gayageum", "Zither",
                                                   "Bowl", "Flute", "Hum", "Strings", "Glow", "Tri", "Sine", "Tri Pad", "Sine Pad", "Hollow", "Sine Swell", "Geomun", "Reed", "Halo", "Veil", "Glint", "Soft Bass",
                                                   "Foam", "Drift", "Drip", "Piri", "Under", "Mute", "Tube"};
    double ref[2], base, fm12;
#define HELD(s) (((s) > FM_ES_METAL && (s) <= FM_ES_ANALOG) || ((s) >= FM_ES_BOWL && (s) != FM_ES_TRI && (s) != FM_ES_SINE && (s) < FM_ES_HOLLOW) || ((s) >= FM_ES_REED && (s) <= FM_ES_VEIL) || (s) == FM_ES_SOFTBASS || (s) == FM_ES_FOAM || (s) == FM_ES_DRIFT || (s) == FM_ES_PIRI || (s) == FM_ES_UNDER)
    int s;
    for (s = 0; s < 2; s++) {                     /* the struck sounds against the Harp (its first second), the held
                                                   * against the Soft Pad (seconds 2 .. 4: its slow swell is there) */
        start(s ? ZN_SOFT_PAD : FM_P_HARP);
        fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
        if (s)
            run(344, NULL);
        run(s ? 344 : 172, &ref[s]);
    }
    for (s = 0; s < FM_NESND; s++) {
        int slot = FM_ENG_SLOT + s;
        double rms, r12;
        float pk;
        int k;
        start(slot);
        CHECKF(fm_slot_engine(slot) == ENG_SND[s].eng && parts[1].eng == ENG_SND[s].eng, "%s: its engine", NAME[s]);
        fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
        pk = run(HELD(s) ? 344 : 172, &rms);
        if (HELD(s))
            pk = fm_maxf(pk, run(344, &rms));
        CHECKF(pk > 0.0f, "%s: a note sounds, no NaN (peak %.1f dBFS)", NAME[s], db(pk));
        CHECKF(fabs(db(rms) - db(ref[HELD(s)])) < (s >= FM_ES_FOAM ? 1.0 : 4.0), "%s: about as loud as the %s (RMS %+.2f dB)", NAME[s],
               HELD(s) ? "Soft Pad" : "Harp", db(rms) - db(ref[HELD(s)]));
        fm_voice_off(FM_VOICE_ID);
        run(860, NULL);                           /* (5 s: its release, 1.5 s, and the reverb) */
        CHECKF(fm_nvoices == 0, "%s: the voice ends after its release", NAME[s]);
        for (k = 0; k < FM_NVOICE; k++)          /* twelve at once, loud: under full scale */
            fm_voice(FM_VOICE_ID + k, 1, -1200.0f + 150.0f * (float)k, 127, 64, 0);
        pk = run(17, &r12);
        k = fm_nvoices;
        pk = fm_maxf(pk, run(344, &r12));
        CHECKF(pk > 0.0f && pk < 1.0f && k >= 1 && k <= (ENG_BUDGET / ENG_COST[ENG_SND[s].eng] < FM_NVOICE ? ENG_BUDGET /
               ENG_COST[ENG_SND[s].eng] : FM_NVOICE), "%s: twelve at once, %d sound (within the budget's: those let go to make "
               "room count a quarter till they end, so a burst keeps fewer), peak %.1f dBFS", NAME[s], k, db(pk));
    }
    {                                             /* the Modal's Hits: 4 (Feedback's byte 3 + 1) against One */
        double one, four;
        int h;
        for (h = 0; h < 2; h++) {
            start(FM_ENG_SLOT + FM_ES_GLASS);
            rec[FM_TR_FB] = h ? 4 : 0;
            fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
            run(140, NULL);                       /* (0.8 s: the 4th hit at ~0.9 s) */
            run(30, h ? &four : &one);
        }
        CHECKF(db(four) - db(one) > 6.0, "Hits 4: a hit where One has rung down (%+.1f dB)", db(four) - db(one));
    }
    {                                             /* the String's pitch: its period by autocorrelation, under 4 cents */
        static const float HZ[3] = {110.0f, 440.0f, 880.0f};
        static float x[4096];
        int h;
        for (h = 0; h < 3; h++) {
            ev_t e;
            int32_t p[8] = {18, 127, 60, 3, 0, 0, 0, 0}, m[CTL];
            int b, k, lag, best = 0;
            float top = 0.0f, f, cents, prev, cur = 0.0f, next = 0.0f;
            memset(&e, 0, sizeof e);
            e.rng = 12345;
            e.inc = (uint32_t)(HZ[h] / FM_SR * 4294967296.0f);
            str_begin(&e, 0, 1);
            for (b = 0; b < 4096 / (int)CTL; b++) {
                memset(m, 0, sizeof m);
                str_block(&e, p, m);
                for (k = 0; k < (int)CTL; k++)
                    x[b * (int)CTL + k] = (float)m[k];
            }
            for (lag = (int)(FM_SR / HZ[h] * 0.9f); lag < (int)(FM_SR / HZ[h] * 1.1f); lag++) {
                float c = 0.0f;
                for (k = 1024; k < 3000; k++)
                    c += x[k] * x[k + lag];
                if (c > top)
                    top = c, best = lag;
            }
            prev = cur = next = 0.0f;
            for (k = 1024; k < 3000; k++)
                prev += x[k] * x[k + best - 1], cur += x[k] * x[k + best], next += x[k] * x[k + best + 1];
            f = FM_SR / ((float)best + 0.5f * (prev - next) / (prev - 2.0f * cur + next));
            cents = 1200.0f * log2f(f / HZ[h]);
            CHECKF(fabsf(cents) < 4.0f, "String: %.0f Hz in tune (%+.1f cents)", (double)HZ[h], (double)cents);
        }
    }
    {   /* the part's tone (fm_part_tone): 0 leaves a sound exactly as it was; 100 moves each engine's own (a sine
         * blooms, a saw opens, a vowel opens, FM brightens) */
        static const int TS[] = {FM_ENG_SLOT + FM_ES_SINEPAD, FM_ENG_SLOT + FM_ES_TRI, FM_ENG_SLOT + FM_ES_STRINGS,
                                 FM_ENG_SLOT + FM_ES_FLUTE, FM_ENG_SLOT + FM_ES_WOOD, FM_ENG_SLOT + FM_ES_WIND,
                                 FM_ENG_SLOT + FM_ES_ZITHER, ZN_SOFT_PAD, FM_ENG_SLOT + FM_ES_HALO};
        static const char *const TN[] = {"Sine Pad", "Tri", "Strings", "Flute", "Wood", "Wind", "Zither", "FM Soft Pad", "Halo"};
        int k;
        for (k = 0; k < (int)(sizeof TS / sizeof TS[0]); k++) {
            double r0, r1, rz, b0, b1;
            start(TS[k]);
            fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
            run(344, &r0);
            b0 = run_bright;
            start(TS[k]);
            fm_part_tone(1, 0);
            fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
            run(344, &rz);
            start(TS[k]);
            fm_part_tone(1, 100);
            run(64, NULL);
            fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
            run(344, &r1);
            b1 = run_bright;
            CHECKF(fabs(db(rz) - db(r0)) < 0.05, "%s: tone 0, the sound as it was (%+.3f dB)", TN[k], db(rz) - db(r0));
            CHECKF(fabs(db(r1) - db(r0)) > 0.1 || fabs(b1 / b0 - 1.0) > 0.05, "%s: tone 100 moves it (RMS %+.2f dB, "
                   "brightness x %.2f)", TN[k], db(r1) - db(r0), b1 / b0);
        }
    }
    {                                             /* the Phase's struck one: its bend falls with its envelope */
        double b0;
        start(FM_ENG_SLOT + FM_ES_GLINT);
        fm_set(P_REVERB, 0);
        run(8, NULL);
        fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
        run(17, NULL);
        b0 = run_bright;
        run(60, NULL);
        run(43, NULL);                            /* (0.45 .. 0.7 s on) */
        CHECKF(run_bright < 0.85 * b0, "Glint: bright at the strike, duller as it dies (brightness x %.2f)", run_bright / b0);
    }
    {                                             /* Phase 1 FM patches (Damjong held vs Soft Pad, Ink struck vs Harp) */
        static const int FM97[2] = {ZN_DAMJONG, ZN_INK};
        static const char *const FM97N[2] = {"Damjong", "Ink"};
        static const int FM97H[2] = {1, 0};
        int k;
        for (k = 0; k < 2; k++) {
            double rms;
            float pk;
            start(FM97[k]);
            fm_voice(FM_VOICE_ID, 1, 0.0f, 90, 64, 0);
            pk = run(FM97H[k] ? 344 : 172, &rms);
            if (FM97H[k])
                pk = fm_maxf(pk, run(344, &rms));
            CHECKF(pk > 0.0f && pk < 1.0f, "%s: sounds without clip (peak %.2f dBFS)", FM97N[k], db(pk));
            CHECKF(fabs(db(rms) - db(ref[FM97H[k]])) < 1.0, "%s: level matched to %s (RMS %+.2f dB)", FM97N[k],
                   FM97H[k] ? "Soft Pad" : "Harp", db(rms) - db(ref[FM97H[k]]));
        }
    }
    {                                             /* Mute: high-register A5..A6 -60 dB ring time uniformity */
        double ring[13], worst_ratio = 1.0;
        int semi;
        for (semi = 0; semi < 13; semi++) {
            float cents = 1200.0f + 100.0f * (float)semi;
            double r0, r;
            int b, end_b = 0;
            start(FM_ENG_SLOT + FM_ES_MUTE);
            fm_set(P_REVERB, 0);
            run(8, NULL);
            fm_voice(FM_VOICE_ID, 1, cents, 90, 64, 0);
            run(4, &r0);
            for (b = 1; b <= 300; b++) {
                run(2, &r);
                if (db(r) - db(r0) <= -60.0) {
                    end_b = b;
                    break;
                }
            }
            ring[semi] = end_b > 0 ? (double)end_b * 2.0 * 256.0 / FM_SR : 300.0 * 2.0 * 256.0 / FM_SR;
            if (semi > 0) {
                double rt = ring[semi] > ring[semi - 1] ? ring[semi] / ring[semi - 1] : ring[semi - 1] / ring[semi];
                if (rt > worst_ratio)
                    worst_ratio = rt;
            }
        }
        CHECKF(worst_ratio < 2.0, "Mute: A5..A6 -60 dB ring time uniform across semitones (max ratio %.2f, %.2f..%.2f s)",
               worst_ratio, ring[0], ring[12]);
    }
    {                                             /* Drift & Drip: chorus peak safety (no clipping) */
        static const int CS[2] = {FM_ES_DRIFT, FM_ES_DRIP};
        static const char *const CN[2] = {"Drift", "Drip"};
        int c;
        for (c = 0; c < 2; c++) {
            double r12;
            float pk;
            int k;
            start(FM_ENG_SLOT + CS[c]);
            fm_fx(FM_FX_CH_RATE, 50);
            fm_fx(FM_FX_CH_DEPTH, 100);
            fm_fx(FM_FX_CH_MIX, 100);
            fm_fx(FM_FX_CH_WIDTH, 100);
            run(4, NULL);
            for (k = 0; k < FM_NVOICE; k++)
                fm_voice(FM_VOICE_ID + k, 1, -1200.0f + 150.0f * (float)k, 127, 64, 0);
            pk = run(17, &r12);
            pk = fm_maxf(pk, run(344, &r12));
            CHECKF(pk > 0.0f && pk < 1.0f, "%s: chorus 12-voice peak safe (peak %.2f dBFS)", CN[c], db(pk));
        }
    }
    base = block_ns(FM_P_HARP, 0);
    fm12 = block_ns(FM_P_HARP, FM_NVOICE) - base;
    printf("  a voice's time on the host, an FM Harp's = 1.00 (%.0f ns a block); twelve asked, against twelve FM:\n",
           fm12 / FM_NVOICE);
    for (s = 0; s < FM_NESND; s++) {
        int n = ENG_BUDGET / ENG_COST[ENG_SND[s].eng];
        double one = (block_ns(FM_ENG_SLOT + s, n < FM_NVOICE ? n : FM_NVOICE) - base) / (n < FM_NVOICE ? n : FM_NVOICE),
               ratio = 1e30;
        int t;
        for (t = 0; t < 3; t++) {                 /* (each against twelve FM measured again just before: the host's
                                                   * own speed drifts; the lowest of three, Wind's ~1.2 sits near) */
            double f = block_ns(FM_P_HARP, FM_NVOICE) - base, all = block_ns(FM_ENG_SLOT + s, FM_NVOICE) - base;
            ratio = all / f < ratio ? all / f : ratio;
        }
        printf("    %-6s %.2f  %.2f\n", NAME[s], one / (fm12 / FM_NVOICE), ratio);
        CHECKF(ratio < 1.3, "%s: twelve asked take no more than twelve FM (%.2f)", NAME[s], ratio);
    }
    return tu_done("eng");
}
