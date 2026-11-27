/* SPDX-License-Identifier: GPL-3.0-only */
/* FuMi-1 tuning (tuning.h). Pure functions over a tuning_t; no state, no libm. */
#include "tuning.h"
#include "fastmath.h"

const uint8_t TN_SCALE[SC_N][SC_MAXN] = {
    {0, 2, 4, 7, 9},                /* BRIGHT: the major pentatonic (do re mi sol la) */
    {0, 2, 5, 7, 9},                /* PYEONGJO (ZEN-1's YO): sol la do re mi */
    {0, 3, 5, 7, 10},               /* GYEMYEON (ZEN-1's MIN'YO): la do re mi sol */
    {0, 2, 4, 5, 7, 9, 11},         /* MAJOR (Ionian) */
    {0, 2, 3, 5, 7, 9, 10},         /* DORIAN */
    {0, 1, 3, 5, 7, 8, 10},         /* PHRYGIAN */
    {0, 2, 4, 6, 7, 9, 11},         /* LYDIAN */
    {0, 2, 4, 5, 7, 9, 10},         /* MIXOLYDIAN */
    {0, 2, 3, 5, 7, 8, 10},         /* MINOR (Aeolian) */
    {0, 1, 3, 5, 6, 8, 10},         /* LOCRIAN */
    {0, 2, 3, 5, 7, 8, 11},         /* HARMONIC minor */
    {0, 2, 3, 5, 7, 9, 11},         /* MELODIC minor (the rising one, both ways) */
    {0, 2, 4, 7, 10},               /* OVERTONE: harmonics 8 9 10 12 14 (the drone's own: no beating against it) */
    {0, 2, 4, 7, 9},                /* JUST: the bright pentatonic in just intonation, 1 9/8 5/4 3/2 5/3 */
    {0, 2, 5, 7, 10},               /* SLENDRO: the gamelan's five near-equal steps, as 240 cents each */
    {0, 1, 3, 7, 8},                /* PELOG: five of the gamelan's seven (1 2 3 5 6), 0 120 270 680 785 cents: an
                                     * average, each gamelan has its own */
};
const uint8_t TN_SCALE_N[SC_N] = {5, 5, 5, 7, 7, 7, 7, 7, 7, 7, 7, 7, 5, 5, 5, 5};
const int8_t TN_SCALE_C[SC_N][SC_MAXN] = {
    [SC_OVERTONE] = {0, 4, -14, 2, -31},      /* 204 386 702 969 */
    [SC_JUST] = {0, 4, -14, 2, -16},          /* 204 386 702 884 */
    [SC_SLENDRO] = {0, 40, -20, 20, -40},     /* 240 480 720 960 */
    [SC_PELOG] = {0, 20, -30, -20, -15},      /* 120 270 680 785 */
};
const uint8_t TN_UPPER[5] = {2, 3, 6, 9, 10};   /* fa# sol ti-flat do# re (docs/research/10) */

/* offsets from equal temperament by pitch class above mi: 0 mi, 1 fa, 2 fa#, 3 sol, 4 (unused), 5 la,
 * 6 ti-flat, 7 ti, 8 do, 9 do#, 10 re, 11 (unused) */
const float TN_TABLE[TN_N][TN_NPC] = {
    /* 平均律 */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    /* SUIKO = the ST-50's 純正律 as measured (docs/research/13, 14): fa -20.8, do -16.0 from two recordings
     * in two keys, within a cent of each other; ti-flat -25 from 31 frames of one recording (weak).
     * UNMEASURED, left at 0 until a clip has them held: fa# (2), sol (3), do# (9), re (10). */
    {0, -20.8f, 0, 0, 0, 0, -25.0f, 0, -16.0f, 0, 0, 0},
    /* KOTO = pure fifths and fourths (hira-joshi by ear, docs/research/07): 256/243, 9/8, 32/27, 81/64,
     * 4/3, 1024/729 (ti-flat as a lowered ti; derived, not sourced), 3/2, 128/81, 27/16, 16/9, 243/128 */
    {0, -9.78f, 3.91f, -5.87f, 7.82f, -1.96f, -11.73f, 1.96f, -7.82f, 5.87f, -3.91f, 9.78f},
    /* USER: the trims live in tuning_t.user */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
const char *const TN_HON_NAME[TN_NHON] = {"\xe6\xb0\xb4" "4", "\xe6\xb0\xb4" "3", "\xe6\xb0\xb4" "2", "\xe6\xb0\xb4" "1",
                                          "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"};
const char *const TN_HON_ASCII[TN_NHON] = {"S4", "S3", "S2", "S1", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"};
const char *const TN_NAME[TN_N] = {"EQUAL", "MEASURED", "FIFTHS", "USER"};
const char *const SC_NAME[SC_N] = {"BRIGHT", "PYEONGJO", "GYEMYEON", "MAJOR", "DORIAN", "PHRYGIAN", "LYDIAN",
                                   "MIXOLYDIAN", "MINOR", "LOCRIAN", "HARM MINOR", "MEL MINOR", "OVERTONE", "JUST",
                                   "SLENDRO", "PELOG"};

void tuning_defaults(tuning_t *t)
{
    int i;
    t->scale = SC_YO;
    t->tuning = TN_EQUAL;
    t->hon = 4;                     /* 1本: 三 = A3, white key 1 = A2 */
    t->octave = 0;
    t->depth = 1.0f;
    t->fine = 0.0f;
    t->a4 = 440.0f;
    for (i = 0; i < TN_NPC; i++)
        t->user[i] = 0.0f;
}

int tuning_san_midi(const tuning_t *t)
{
    int h = t->hon < 0 ? 0 : t->hon >= TN_NHON ? TN_NHON - 1 : t->hon;
    return 53 + h + 12 * t->octave;
}

float tuning_offset(const tuning_t *t, int pc)
{
    pc = ((pc % TN_NPC) + TN_NPC) % TN_NPC;
    if (t->tuning == TN_USER)
        return t->user[pc];
    return TN_TABLE[t->tuning < TN_N ? t->tuning : TN_EQUAL][pc] * t->depth;
}

/* the pitch of a degree pc semitones above the mi of octave oct (0 = the octave below 三, 1 = 三's) */
static float tuning_cents(const tuning_t *t, int pc, int oct)
{
    int midi = tuning_san_midi(t) + 12 * (oct - 1) + pc;
    return 100.0f * (float)(midi - 69) + tuning_offset(t, pc) + t->fine;
}

float tuning_white_cents(const tuning_t *t, int w)
{
    int s = t->scale < SC_N ? t->scale : SC_YO, n = TN_SCALE_N[s];
    w = w < 0 ? 0 : w > 15 ? 15 : w;
    return tuning_cents(t, TN_SCALE[s][w % n], w / n) + (float)TN_SCALE_C[s][w % n];   /* (seven an octave: the 16 keys span two octaves and two notes) */
}

float tuning_black_cents(const tuning_t *t, int b)
{
    b = b < 0 ? 0 : b > 10 ? 10 : b;
    return tuning_cents(t, TN_UPPER[b % 5], b / 5);
}

float tuning_hz(float cents_from_a4, float a4) { return a4 * fm_exp2f(cents_from_a4 * (1.0f / 1200.0f)); }
