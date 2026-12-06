/* SPDX-License-Identifier: GPL-3.0-only */
/* FuMi-1: the instrument (fumi.h). One compilation unit, -O2: the pitch core, the FM6 core, the reverb and
 * the output stage are included here. */
#include "fumi.h"
#include "fastmath.h"
#ifdef FM_HOST
#define FM_POOL
#else
#define FM_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")
/* NOEULIM: render_voices and the loops only it calls run from SRAM (tools/build.py FM_RAM, after Tessera's resident
 * audio). SRAM and XIP lie beyond a call's reach of each other: across, a call goes through a
 * pointer the compiler cannot fold back (as FL_FAR) */
#ifdef FM_HOST
#define FM_FAR(fn) (fn)
#else
static inline void *fm_far(void *p) { void *volatile q = p; return q; }
#define FM_FAR(fn) ((__typeof__(&fn))fm_far((void *)&fn))
#endif

#include "tuning.c"
#include "smooth.c"
#include "bend.c"
#include "fm6_core.c"
#include "fm6_patch.c"
#include "reverb.c"
#include "fx.c"                                    /* NOEULIM: the chorus and the delay */
#include "fumi_patches.h"
#define ZN_PATCH_DATA
#include "zen_patches.h"

#define BLK FM6_N                                  /* 32 samples: the control block */
/* -DFM_NO_SMOOTH: the click regression test's proof that it can fail. Gains jump instead of ramping, a steal
 * resets the phases, a short 余韻 gates the note. Never defined in a real build. */
#define BLK_MS (1000.0f * (float)BLK / FM_SR)
#include "bed.c"                                   /* (needs BLK) */

/* ------------------------------------------------------------- params --- */
static const fm_param_t PARAMS[P_NPARAMS] = {
    {"Hon", 0, TN_NHON - 1, 4}, {"Scale", 0, SC_N - 1, SC_YO}, {"Tuning", 0, TN_N - 1, TN_EQUAL}, {"Depth", 0, 150, 100},
    {"Fine", -50, 50, 0}, {"A", 430, 445, 440}, {"Octave", -1, 1, 0},
    {"Voice", 0, FM_NPATCH - 1, FM_P_HARP}, {"Yoin", 0, 100, 80}, {"Level", 0, 100, 80},
    {"Vibrato", 0, 1, 0}, {"Vib rate", 0, 100, 45}, {"Vib depth", 0, 100, 80},
    {"Trill", 0, 1, 0}, {"Trill rate", 0, 100, 50}, {"Trill var", 0, 100, 30},
    {"Mono", 0, 1, 0}, {"Black keys", 0, 1, 0}, {"Bend up", 0, 2, BEND_T_SEMI}, {"Bend down", 0, 100, 40},
    {"Bend time", 20, 300, 90}, {"Slide", 0, 1, 0}, {"Slide time", 10, 500, 80},
    {"Low cut", 0, 100, 10}, {"High cut", 0, 100, 100}, {"Character", 0, 100, 0}, {"Reverb", 0, 100, 55},
    {"Rev size", 0, 100, 50}, {"MIDI out", 0, 1, 1},
    {"User mi", -50, 50, 0}, {"User fa", -50, 50, 0}, {"User fa#", -50, 50, 0}, {"User sol", -50, 50, 0},
    {"User 4", -50, 50, 0}, {"User la", -50, 50, 0}, {"User tib", -50, 50, 0}, {"User ti", -50, 50, 0},
    {"User do", -50, 50, 0}, {"User do#", -50, 50, 0}, {"User re", -50, 50, 0}, {"User 11", -50, 50, 0},
};
const fm_param_t *fm_param_info(int p) { return (p >= 0 && p < P_NPARAMS) ? &PARAMS[p] : &PARAMS[0]; }

static void itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void copy_s(const char *s, char *b, int max)
{
    int k = 0;
    while (s[k] && k < max) {
        b[k] = s[k];
        k++;
    }
    b[k] = 0;
}

void fm_param_text(int p, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    static const char *const BENDT[3] = {"Semi", "Whole", "Scale"};
    static const char *const BLACKM[2] = {"Upper", "Ornam"};
    const fm_param_t *pi = fm_param_info(p);
    v = v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v;
    switch (p) {
    case P_HON: copy_s(TN_HON_ASCII[v], b, 11); return;
    case P_SCALE: copy_s(SC_NAME[v], b, 11); return;
    case P_TUNING: copy_s(TN_NAME[v], b, 11); return;
    case P_VOICE: copy_s(FM_PATCH_NAME[v], b, 11); return;
    case P_VIB_ON: case P_TRILL_ON: case P_MONO: case P_SLIDE: case P_MIDI_OUT: copy_s(ONOFF[v ? 1 : 0], b, 11); return;
    case P_BEND_UP: copy_s(BENDT[v], b, 11); return;
    case P_BLACK: copy_s(BLACKM[v], b, 11); return;
    default: break;
    }
    if ((p == P_FINE || p == P_OCTAVE || p >= P_USER0) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ----------------------------------------------------------- commands --- */
enum { C_SET, C_KEY, C_NOTE, C_ORN, C_BEND, C_PANIC, C_PATCH, C_VOICE, C_VOICE_OFF, C_PART, C_GLIDE, C_BED, C_BED_MOD, C_BED_STYLE,
       C_VOICE_ALL_OFF, C_TAPE, C_SCENE_GAIN, C_DEPTH, C_BEDS_HUSH, C_FX, C_PLAY_BEND, C_MIDI_NOTE, C_BED_VOL };
typedef struct {
    uint8_t c, a;
    int16_t b;
    float f;
    uint8_t part, vel, pan, what;                 /* C_VOICE: part, velocity, pan; C_PART: what (PART_*) */
} cmd_t;
enum { PART_PATCH, PART_RELEASE, PART_LEVEL, PART_KEEP, PART_SEND, PART_SHAPE, PART_MUTE, PART_MOTION, PART_TONE, PART_FADER, PART_DSEND, PART_MIDI, PART_EDIT = 16 };   /* (PART_EDIT +
                                                                                         * FM_ED_*) */
#define QN 128u
#define SCENE_HOLD ((int32_t)(2.0f * FM_SR))          /* (C_VOICE_ALL_OFF) */
static cmd_t q[QN];
static volatile uint32_t q_w, q_r;
/* When the main queue fills, only releases can follow until the audio interrupt
 * drains both queues. One entry per distinct release suffices between attacks:
 * 256 note IDs, 96 scene/MIDI voice IDs, scene off and panic. */
enum { OFF_QN = 512 };
typedef struct { uint8_t c, a; } off_cmd_t;
static off_cmd_t off_q[OFF_QN];
static volatile uint32_t off_w, off_r;

uint32_t fm_cmd_drops;
static cmd_t *post_slot(uint32_t c, int a, int b, float f)   /* fill the rest, then post_commit */
{
    uint32_t w = q_w;
    if (w - q_r >= QN || off_w != off_r) {
        fm_cmd_drops++;
        return 0;                                 /* post() retains releases separately */
    }
    q[w % QN].c = (uint8_t)c;
    q[w % QN].a = (uint8_t)a;
    q[w % QN].b = (int16_t)b;
    q[w % QN].f = f;
    return &q[w % QN];
}
static void post_commit(void)
{
    BARRIER();
    q_w = q_w + 1;
}
static int post(uint32_t c, int a, int b, float f)   /* 1: posted (a release: kept, at least) */
{
    if (post_slot(c, a, b, f)) {
        post_commit();
        return 1;
    }
    if (c == C_KEY && !b && (unsigned)a < FM_NKEY)
        c = C_NOTE;                               /* same note_off handler */
    if (!(c == C_NOTE && !b) && c != C_VOICE_OFF && c != C_VOICE_ALL_OFF && c != C_PANIC)
        return 0;
    fm_cmd_drops--;                               /* (counted by post_slot, but kept here: not dropped) */
    uint32_t w = off_w;
    for (uint32_t i = off_r; i != w; i++) {
        off_cmd_t old = off_q[i % OFF_QN];
        if (old.c == c && old.a == (uint8_t)a)
            return 1;
    }
    off_q[w % OFF_QN] = (off_cmd_t){(uint8_t)c, (uint8_t)a};
    BARRIER();
    off_w = w + 1;
    return 1;
}
int fm_set(int p, int v) { return post(C_SET, p, v, 0.0f); }
void fm_key(int key, int on) { post(C_KEY, key, on, 0.0f); }
void fm_note(int id, int on, float cents) { post(C_NOTE, id, on ? 1 : 0, cents); }
void fm_note_vel(int id, int on, float cents, int vel)   /* b: bit 0 on, bits 1.. the velocity (MIDI in) */
{
    post(C_NOTE, id, on ? 1 | (vel < 1 ? 1 : vel > 127 ? 127 : vel) << 1 : 0, cents);
}
void fm_ornament(int orn, int on) { post(C_ORN, orn, on, 0.0f); }
void fm_bend(int which, int down, int note_held) { post(C_BEND, which, down | note_held << 1, 0.0f); }
void fm_panic(void) { post(C_PANIC, 0, 0, 0.0f); }
void fm_play_bend(float cents) { post(C_PLAY_BEND, 0, 0, cents); }
static int post_part(int part, int what, int v)   /* 1: posted, 0: dropped (the queue full) */
{
    cmd_t *c;
    if (part < 1 || part >= FM_NPART || !(c = post_slot(C_PART, part, v, 0.0f)))
        return 0;
    c->what = (uint8_t)what;
    post_commit();
    return 1;
}
uint8_t fm_part_patch_set[FM_NPART];             /* the patch each part was last given (the host's tests) */
static uint8_t part_own[FM_NPART], part_ovr[FM_NPART];   /* the scene's patch each part; the player's + 1 (0: none) */
static uint8_t part_fol[FM_NPART];               /* the part each follows + 1 (fm_part_follow; 0: none) */
static int16_t part_rel[FM_NPART];               /* each part's release as last set */
void fm_part_patch(int part, int slot)
{
    int f;
    if (part >= 0 && part < FM_NPART) {
        for (f = 1; f < FM_NPART; f++)
            if (part_fol[f] == part + 1)
                fm_part_patch(f, slot);           /* (a follower: as its own) */
        part_own[part] = (uint8_t)slot;
        if (part_ovr[part])
            return;                               /* (the player's sound holds: fm_part_sound) */
        fm_part_patch_set[part] = (uint8_t)slot;
    }
    post_part(part, PART_PATCH, slot);
}
int fm_part_sound(int part, int slot)
{
    if (part < 1 || part >= FM_NPART)
        return 0;
    part_ovr[part] = (uint8_t)(slot < 0 ? 0 : slot + 1);
    slot = slot < 0 ? part_own[part] : slot;
    fm_part_patch_set[part] = (uint8_t)slot;
    return post_part(part, PART_PATCH, slot);
}
void fm_part_release(int part, int ms)
{
    int f;
    if (part >= 0 && part < FM_NPART) {
        part_rel[part] = (int16_t)(ms < 20 ? 20 : ms > 8000 ? 8000 : ms);
        for (f = 1; f < FM_NPART; f++)
            if (part_fol[f] == part + 1)
                fm_part_release(f, ms);
    }
    post_part(part, PART_RELEASE, ms);
}
uint8_t fm_part_level_set[FM_NPART];             /* each part's level, as last set (the host's tests) */
int fm_part_level(int part, int pct)
{
    int f;
    if (part >= 0 && part < FM_NPART) {
        fm_part_level_set[part] = (uint8_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
        for (f = 1; f < FM_NPART; f++)
            if (part_fol[f] == part + 1)
                fm_part_level(f, pct);
    }
    return post_part(part, PART_LEVEL, pct);
}
int8_t fm_part_fader_set[FM_NPART] = {-1, -1, -1, -1, -1, -1, -1, -1};
void fm_part_fader(int part, int pct)
{
    pct = pct < 0 ? -1 : pct > 100 ? 100 : pct;
    if (part < 1 || part >= FM_NPART || fm_part_fader_set[part] == pct)
        return;                                    /* (the same again: no command) */
    if (post_part(part, PART_FADER, pct))          /* (remembered only when posted: a dropped one is sent again) */
        fm_part_fader_set[part] = (int8_t)pct;
}
uint8_t fm_part_dsend_set[FM_NPART] = {100, 100, 100, 100, 100, 100, 100, 100};
uint8_t fm_part_midi_set[FM_NPART];
int8_t fm_part_mch_set[FM_NPART] = {0, 1, 2, 3, 4, 5, 0, 7};
static uint8_t fm_part_mlim_set[FM_NPART];
void fm_part_midi(int part, int ch, int mode, int lim_ms)
{
    int h = lim_ms / 500 < 0 ? 0 : lim_ms / 500 > 60 ? 60 : lim_ms / 500, v;   /* (half seconds) */
    ch = ch < 0 || ch > 15 ? -1 : ch;
    if (part < 1 || part >= FM_NPART || (fm_part_midi_set[part] == (uint8_t)(mode & 3) &&
                                         fm_part_mch_set[part] == (int8_t)ch && fm_part_mlim_set[part] == (uint8_t)h))
        return;                                    /* (the same again: no command) */
    v = (mode & 3) | h << 2 | (ch + 1) << 8;
    if (!post_part(part, PART_MIDI, v))
        return;
    fm_part_midi_set[part] = (uint8_t)(mode & 3);
    fm_part_mch_set[part] = (int8_t)ch;
    fm_part_mlim_set[part] = (uint8_t)h;
}
void fm_midi_note(int part, float cents, int vel, int dur_ms)
{
    cmd_t *c;
    if (part < 1 || part >= FM_NPART || !(c = post_slot(C_MIDI_NOTE, part, dur_ms < 1 ? 1 : dur_ms > 32767 ? 32767 : dur_ms, cents)))
        return;
    c->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    post_commit();
}
void fm_part_dsend(int part, int pct)
{
    pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
    if (part < 1 || part >= FM_NPART || fm_part_dsend_set[part] == pct)
        return;
    if (post_part(part, PART_DSEND, pct))
        fm_part_dsend_set[part] = (uint8_t)pct;
}
void fm_part_follow(int part, int src)
{
    if (part < 1 || part >= FM_NPART || src == part)
        return;
    part_fol[part] = (uint8_t)(src >= 1 && src < FM_NPART ? src + 1 : 0);
    if (part_fol[part]) {                         /* (src's as it is now) */
        fm_part_patch(part, part_own[src]);
        fm_part_level(part, fm_part_level_set[src]);
        fm_part_release(part, part_rel[src] ? part_rel[src] : 2000);
    }
}
void fm_part_keep(int part, int on) { post_part(part, PART_KEEP, on); }
uint8_t fm_part_send_set[FM_NPART];              /* (the host's tests) */
void fm_part_send(int part, int pct)              /* (as it is: nothing posted, a scene's enter posts many) */
{
    pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
    if (part < 1 || part >= FM_NPART || fm_part_send_set[part] == pct)
        return;
    if (post_part(part, PART_SEND, pct))
        fm_part_send_set[part] = (uint8_t)pct;
}
void fm_part_motion(int part, int depth) { post_part(part, PART_MOTION, depth < 0 ? 0 : depth > 7 ? 7 : depth); }
int8_t fm_part_tone_set[FM_NPART];
void fm_part_tone(int part, int pct)
{
    pct = pct < -100 ? -100 : pct > 100 ? 100 : pct;
    if (part < 1 || part >= FM_NPART || fm_part_tone_set[part] == pct)
        return;                                    /* (the same again: no command) */
    if (post_part(part, PART_TONE, pct))
        fm_part_tone_set[part] = (int8_t)pct;
}
int8_t fm_part_edit_set[FM_NPART][FM_NED];       /* (the host's tests) */
void fm_part_edit(int part, int what, int v)
{
    if (part < 1 || part >= FM_NPART || what < 0 || what >= FM_NED)
        return;
    v = v < -7 ? -7 : v > 7 ? 7 : v;
    if (fm_part_edit_set[part][what] == v)
        return;                                   /* (as it is: nothing posted) */
    if (post_part(part, PART_EDIT + what, v))
        fm_part_edit_set[part][what] = (int8_t)v;
}
static const int8_t *volatile part_rec[FM_NPART];   /* each part's track settings (ui.c's project: read in the
                                                     * render; a byte changed under it is a value either side, then
                                                     * PART_SHAPE) */
void fm_part_rec(int part, const int8_t *rec)    /* (taken with the part's next patch, or fm_part_reshape) */
{
    if (part >= 1 && part < FM_NPART)
        part_rec[part] = rec;
}
void fm_part_reshape(int part) { post_part(part, PART_SHAPE, 0); }
static uint8_t part_mute[FM_NPART];               /* (fm_part_mute) */
void fm_part_mute(int part, int how) { post_part(part, PART_MUTE, how); }
static int tr_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
void fm_voice(int id, int part, float cents, int vel, int pan, int dur_ms)
{
    cmd_t *c;
    if (id < FM_VOICE_ID || id > 255 || part < 0 || part >= FM_NPART)
        return;
    if (!(c = post_slot(C_VOICE, id, dur_ms < 0 ? 0 : dur_ms > 32767 ? 32767 : dur_ms, cents)))
        return;
    c->part = (uint8_t)part;
    c->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    c->pan = (uint8_t)(pan < 0 ? 0 : pan > 127 ? 127 : pan);
    post_commit();
}
void fm_voice_glide(int id, float cents, int ms)
{
    if (id >= FM_VOICE_ID && id <= 255)
        post(C_GLIDE, id, ms < 1 ? 1 : ms > 30000 ? 30000 : ms, cents);
}
uint8_t fm_bed_level_set[FM_NBED];               /* each bed's level, as last set (the host's tests) */
void fm_bed(int which, int pct)
{
    if (which >= 0 && which < FM_NBED)
        fm_bed_level_set[which] = (uint8_t)(pct < 0 ? 0 : pct > 255 ? 255 : pct);
    post(C_BED, which, pct, 0.0f);
}
uint8_t fm_bed_mod_set[FM_NBED];                 /* each bed's modulation, as last set (the host's tests) */
void fm_bed_mod(int which, int pct)
{
    if (which >= 0 && which < FM_NBED)
        fm_bed_mod_set[which] = (uint8_t)(pct < 0 ? 0 : pct > 255 ? 255 : pct);
    post(C_BED_MOD, which, pct, 0.0f);
}
void fm_bed_style(int which, int style) { post(C_BED_STYLE, which, style, 0.0f); }
void fm_voice_all_off(void) { post(C_VOICE_ALL_OFF, 0, 0, 0.0f); }
void fm_beds_hush(int on) { post(C_BEDS_HUSH, 0, on != 0, 0.0f); }
uint8_t fm_bed_vol_set = 50;                     /* (the host's tests) */
void fm_bed_vol(int pct)
{
    fm_bed_vol_set = (uint8_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
    post(C_BED_VOL, 0, fm_bed_vol_set, 0.0f);
}
uint8_t fm_fx_set[FM_NFX];                       /* (the host's tests) */
int fm_fx(int what, int v)
{
    if (what < 0 || what >= FM_NFX)
        return 0;
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    fm_fx_set[what] = (uint8_t)v;
    return post(C_FX, (uint8_t)what, v, 0.0f);
}
uint8_t fm_tape_set;                             /* (the host's tests) */
void fm_tape(int pct)
{
    pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
    fm_tape_set = (uint8_t)pct;
    post(C_TAPE, 0, pct, 0.0f);
}
void fm_depth(int pct) { post(C_DEPTH, 0, pct < 0 ? 0 : pct > 100 ? 100 : pct, 0.0f); }
void fm_scene_gain(int pct) { post(C_SCENE_GAIN, 0, pct < 25 ? 25 : pct > 400 ? 400 : pct, 0.0f); }
void fm_voice_off(int id)
{
    if (id >= FM_VOICE_ID && id <= 255)
        post(C_VOICE_OFF, id, 0, 0.0f);
}

/* the patch: the main loop writes the pending record and bumps the generation; the render adopts it */
static uint8_t patch_pending[FM6_PACKED];
static volatile uint32_t patch_gen, patch_seen;
void fm_patch_set(const uint8_t *pk)
{
    uint32_t i;
    for (i = 0; i < FM6_PACKED; i++)
        patch_pending[i] = pk[i];
    BARRIER();
    patch_gen++;
    post(C_PATCH, 0, 0, 0.0f);
}
static uint8_t patch_cur_packed[FM6_PACKED];       /* what the render plays, packed (fm_patch_get) */
void fm_patch_get(uint8_t *pk)
{
    uint32_t i;
    for (i = 0; i < FM6_PACKED; i++)
        pk[i] = patch_cur_packed[i];
}
int fm_patch_count(void) { return FM_NPATCH; }
const char *fm_patch_name(int i) { return FM_PATCH_NAME[(i < 0 || i >= FM_NPATCH) ? 0 : i]; }
const uint8_t *fm_patch_builtin(int i) { return FM_PATCH[(i < 0 || i >= FM_NPATCH) ? 0 : i]; }

/* --------------------------------------------------------------- state --- */
volatile float fm_bend_cents;
volatile float fm_play_bend_now;                  /* (the render's: C_PLAY_BEND, on part FM_PLAY_PART's voices) */
volatile float fm_peak;
volatile uint8_t fm_nvoices;
volatile uint16_t fm_load_q8;
uint32_t (*fm_ticks)(void);
volatile uint32_t fm_prof[4];
static uint32_t prof_v;
volatile char fm_patch_label[11];
volatile uint8_t fm_patch_custom;

static int16_t par[P_NPARAMS];
static tuning_t tun;
static bend_t bend;
typedef struct {
    uint8_t pat[FP_SIZE + 1];                     /* the patch, unpacked */
    fm6_lfo_t lfo;
    int32_t lfo_v, lfo_d;                         /* this block's LFO value and delay ramp */
    float yo_mult;                                /* the release multiplier per sample (part 0: yo_mult) */
    float level;
    uint8_t keep;                                 /* its held notes are never stolen (a drone) */
    int16_t slot;                                 /* the patch it was given (pat: that, through ed) */
    int8_t ed[FM_NED];                            /* the player's touch (fm_part_edit) */
    int32_t modlvl;                               /* Bright: the modulators' level offset (Q24 log2) */
    int32_t mot;                                  /* its slow motion's offset on modlvl now (fm_part_motion) */
    float tone, tone_to;                          /* its scene's tone now and where it heads (fm_part_tone, -1..1) */
    int32_t tmod;                                 /* .. on modlvl (an FM sound's) */
    float mv;                                     /* the slow motion and the tone together, Bright steps / 3 (engines) */
    int8_t motion;                                /* that motion's depth, steps of Bright (0 none) */
    float mph;                                    /* its phase, turns */
    float trim;                                   /* Level: a gain over level */
    float slevel, fader;                          /* level: the scene's (fm_part_level), or the mixer's fader (>= 0) */
    float dsend;                                  /* its delay send (the mixer's Delay page), 1 as the mix */
    float send;                                   /* its reverb send (the FX mode's Sends), 1 as the mix */
    int16_t rel_ms;                               /* its release (fm_part_release), before the player's sound's */
    float ucents;                                 /* the player's sound's octave */
    uint8_t eng;                                  /* the engine its sound plays (FM_ENG_*; slot: an engine's sound's) */
} part_t;
static part_t parts[FM_NPART];
#define patch (parts[0].pat)                     /* the instrument's patch (P_VOICE) */
static const int32_t DT0[6] = {0, 0, 0, 0, 0, 0};
#include "eng.c"                                   /* NOEULIM: the engines besides FM */

typedef struct {
    union {
        fm6_note_t n;
        ev_t e;                                   /* (an engine's note: eng.c) */
    } u;
    uint8_t eng;                                  /* the engine its note plays (FM_ENG_*) */
    int id;                                       /* the key (FM_NKEY ids) or note id; -1 free */
    float base;                                   /* cents from A4 of the key, through the tuning */
    float next_up;                                /* the next scale note above, cents (for BEND_T_SCALE) */
    smooth_t pitch;                               /* the glide to the target (bend, tuning switch, slide) */
    uint8_t sliding;                              /* the glide runs at the slide time until it arrives */
    float yo_g, yo_m;                             /* 余韻: the release gain and its multiplier per sample */
    float g, dc, lvl;                             /* last block's gain (ramps), DC blocker, level for the lights */
    uint8_t down, live, vel;
    uint8_t part;                                 /* whose patch (part_t) */
    uint8_t mn;                                   /* the MIDI note it began on (its operators' pitches: part_cmd) */
    uint8_t mout, mch;                            /* MIDI out: the note sent + 1 (0: none), its channel */
    float pl, pr;                                 /* pan gains (1, 1 = center, as the instrument always is) */
    float amp;                                    /* a scene note's own loudness from its velocity (instrument: 1) */
    int32_t dur;                                  /* samples to an automatic release; < 0: none */
    uint32_t order;
} voice_t;
static voice_t vc[FM_NVOICE];
static uint32_t order_n;
static int bend_voice = -1;                       /* the voice the bend buttons move: the most recent note */

static int held[64], nheld;                       /* keys down, in press order (the mono / slide stack) */
static uint8_t orn[ORN_N];
static uint32_t ms_count;                         /* the engine's clock, ms (bend.c) */
static float ms_acc;
static float vib_ph, vib_inc, vib_depth, vib_cur;
static float trill_left, trill_period, trill_var;
static uint32_t rnd = 0x1234567u;
static smooth_t level_sm;
static float level_v = 1.0f, scene_g = 1.0f;   /* the level (squared) and the scenes' gain: level_sm aims at both */
#define OUT_TRIM 0.03125f                          /* -30 dB at the output. 0.1 was far too loud on the FM-1's speaker at the
                                                    * lowest MASTER setting; -12 dB (1.0.2) still was: Suiko is a gentle
                                                    * instrument (1.0.3). MASTER and Level work above this */
static float level_cur;
static float yo_mult;                             /* 余韻: the multiplier per sample after key-up */
static float k_fast, k_slide;                     /* the voice smoother's coefficients: 12 ms, the slide time */
static float a4_cents;                            /* the A reference as an offset: 1200 log2(A / 440) */
static float hp_a, hp_s[4], lp_a, lp_s1[4], lp_s2[4], warm_s[4], char_amt, rev_send, rv_in = 1.0f, rv_in_to = 1.0f;   /* (2: rbus, 3: dbus) */
/* NOEULIM's FX mode: the parts' reverb sends (any part's under 1: the reverb takes its own bus, rbus, through the
 * voicing as the mix does; else the mix as it was), the lows the reverb takes in (a low cut; 0: all), its width */
static int sends_on, dsends_on;                    /* (dsends_on: a part's delay send not 1: dbus) */
static float rbus[BLK], rlow_a, rlow_s, rv_w = 1.0f;
static float dbus[BLK];                           /* the delay's own bus: each part's send of it (dsends_on) */
float fm_part_meter[FM_NPART];                    /* each part's peak now, falling (the mixer's meter: a full voice 1) */
static float part_pk[FM_NPART];
static float rv_xg = 1.0f;                        /* the reverb's wet while its kind changes: down, the kind, up */
static int8_t rv_next = -1;
/* tape (ZEN-1's scenes, after ambalek's "fall": its bits and ducked hiss): the amount glides; a gentle high cut
 * and a soft saturation on the way out, hiss above ~3 kHz that ducks under the music, and wow (a slow pitch waver)
 * on the scene's notes (never the instrument's) */
static float tape_target, tape_amt, tape_lp[2], tape_hp[2], tape_env, tape_wow, tape_ph1, tape_ph2;
/* depth (after Avonlea's: the scene's sound bright to mellow): two one-pole low-passes, ~16 kHz at 0 down to
 * ~1.2 kHz at 100, the cutoff gliding */
static float depth_target, depth_amt, depth_a = 1.0f, depth_lp[2][2];
static uint32_t tape_rnd = 0x3C6EF372u;
static float mix[2][BLK];                         /* left, right */

static float frand(void)                          /* -1 .. 1 */
{
    rnd = rnd * 1664525u + 1013904223u;
    return (float)(int32_t)(rnd >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

/* ------------------------------------------------------------- pitch --- */
static void tuning_from_params(void)
{
    int i;
    tun.hon = (int8_t)par[P_HON];
    tun.scale = (uint8_t)par[P_SCALE];
    tun.tuning = (uint8_t)par[P_TUNING];
    tun.depth = (float)par[P_DEPTH] * 0.01f;
    tun.fine = (float)par[P_FINE];
    tun.a4 = (float)par[P_A4];
    tun.octave = (int8_t)par[P_OCTAVE];
    for (i = 0; i < TN_NPC; i++)
        tun.user[i] = (float)par[P_USER0 + i];
    a4_cents = 1200.0f * fm_log2f(tun.a4 * (1.0f / 440.0f));
}

/* the pitch of a key id (white, black in upper-row mode) and the next scale note above it */
static float key_cents(int id, float *next_up)
{
    if (id < FM_NWHITE) {                          /* the keys follow the A reference; absolute notes (MIDI, the bench) do not */
        float c = tuning_white_cents(&tun, id);
        *next_up = (id < FM_NWHITE - 1 ? tuning_white_cents(&tun, id + 1) : c + 100.0f) - c;
        return c + a4_cents;
    }
    if (id < FM_NKEY) {
        float c = tuning_black_cents(&tun, id - FM_NWHITE);
        *next_up = 100.0f;
        return c + a4_cents;
    }
    *next_up = 100.0f;
    return 0.0f;
}

float fm_key_cents(int key)                        /* (reads the render's tuning: a glance, not a contract) */
{
    float nu;
    return key_cents(key, &nu);
}

static void retune(void)                           /* a tuning change: every key voice's target moves (and glides) */
{
    int i;
    for (i = 0; i < FM_NVOICE; i++)
        if (vc[i].live && vc[i].id >= 0 && vc[i].id < FM_NKEY)
            vc[i].base = key_cents(vc[i].id, &vc[i].next_up);
}

static void bend_targets(void)
{
    float up = par[P_BEND_UP] == BEND_T_WHOLE ? 200.0f : 100.0f, t = (float)par[P_BEND_TIME];
    if (par[P_BEND_UP] == BEND_T_SCALE && bend_voice >= 0)
        up = vc[bend_voice].next_up;
    bend_config(&bend, up, -(float)par[P_BEND_DOWN], t, t * 4.0f / 3.0f);
}

/* ------------------------------------------------------------- voices --- */
static int find_voice(int id)
{
    int i;
    for (i = 0; i < FM_NVOICE; i++)
        if (vc[i].live && vc[i].id == id)
            return i;
    return -1;
}

static int alloc_voice(void)
{
    int i, best = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    for (i = 0; i < FM_NVOICE; i++)
        if (!vc[i].live)
            return i;
    for (i = 0; i < FM_NVOICE; i++) {              /* steal: a released voice first, else the oldest */
        uint32_t o = vc[i].order + (vc[i].down ? 0x80000000u : 0u);
        if (vc[i].down && parts[vc[i].part].keep)
            continue;                              /* a kept part's held note (the drone): never */
        if (o < oldest) {
            oldest = o;
            best = i;
        }
    }
    if (best < 0)                                  /* every voice a kept one (never in practice): the oldest */
        for (i = 0, oldest = 0xFFFFFFFFu; i < FM_NVOICE; i++)
            if (vc[i].order < oldest) {
                oldest = vc[i].order;
                best = i;
            }
    return best;
}

/* MIDI out (P_MIDI_OUT): a voice's note as it starts, and its off as it lets go, on its part's channel (mo_ch,
 * fm_part_midi's; the keys' part 0 as the Play part); MIDI in's own notes (FM_NOTE_ID.., FM_MIDI_VID..) are not sent
 * back */
/* the MIDI notes out, each to its own off: a voice's (v->mout its row + 1, v->mch the row's turn: a row since reused
 * is left alone, id -1) or a counter note (-2). A note already on (its channel and number) ends before it starts
 * again, so a synth never holds two of one key; a part's longest (mo_lim, ms) ends it on time. A part's mode
 * (fm_part_midi, FM_MO_NOCOPY): its own notes not copied out (Counter: the conductor's own line, fm_midi_note) */
#define MO_N 24
typedef struct {
    uint8_t on, ch, note, turn, part;
    int16_t id;
    int32_t left;                                  /* samples to its off; < 0: none */
    uint32_t age;
} mo_t;
static mo_t mo[MO_N];
static uint8_t mo_turn, mo_mode[FM_NPART];
static int8_t mo_ch[FM_NPART] = {0, 1, 2, 3, 4, 5, 0, 7};   /* each part's channel out (-1 none) */
static uint16_t mo_lim[FM_NPART];
static uint32_t mo_age;
static void mo_end(int k)
{
    if (mo[k].on) {
        mo[k].on = 0;
        fm_midi_out(0x80u | mo[k].ch, mo[k].note, 0);
    }
}
static int mo_start(int ch, int note, int vel, int part, int dur_ms, int id)   /* its row */
{
    int k, best = 0;
    int32_t ms = dur_ms > 0 ? dur_ms : -1;
    if (mo_lim[part] && (ms < 0 || ms > mo_lim[part]))
        ms = mo_lim[part];
    for (k = 0; k < MO_N; k++)
        if (mo[k].on && mo[k].ch == ch && mo[k].note == note && mo[k].part != part)
            return -1;                             /* (another part's, held on this channel: left as it is, not sent
                                                    * again: a drone's note is not cut by the melody's) */
    for (k = 0; k < MO_N; k++)
        if (mo[k].on && mo[k].ch == ch && mo[k].note == note)
            mo_end(k);                             /* (its own: off first) */
    for (k = 0; k < MO_N; k++) {
        if (!mo[k].on) {
            best = k;
            break;
        }
        if (mo[k].age < mo[best].age)
            best = k;                              /* (all on: the oldest ends) */
    }
    mo_end(best);
    mo[best].on = 1;
    mo[best].ch = (uint8_t)ch;
    mo[best].note = (uint8_t)note;
    mo[best].turn = ++mo_turn;
    mo[best].part = (uint8_t)part;
    mo[best].id = (int16_t)id;
    mo[best].left = ms < 0 ? -1 : (int32_t)((float)ms * (FM_SR / 1000.0f));
    mo[best].age = ++mo_age;
    fm_midi_out(0x90u | (uint32_t)ch, (uint32_t)note, (uint32_t)vel);
    return best;
}
static void mo_tick(uint32_t n)                    /* the rows' own lengths (the render's, a call's samples) */
{
    int k;
    for (k = 0; k < MO_N; k++)
        if (mo[k].on && mo[k].left >= 0 && (mo[k].left -= (int32_t)n) < 0)
            mo_end(k);
}
static void mo_end_if(int part, int id)            /* the rows of part (< 0 any) and id (-1: the counter ones) */
{
    int k;
    for (k = 0; k < MO_N; k++)
        if (mo[k].on && (part < 0 || mo[k].part == part) && (id == -1 ? mo[k].id != -1 : mo[k].id == id))
            mo_end(k);
}
static int midi_p(int part) { return part > 0 && part < FM_NPART ? part : FM_PLAY_PART; }   /* (the keys' 0: Play's) */
static int midi_ok(int part) { return par[P_MIDI_OUT] && mo_ch[midi_p(part)] >= 0; }   /* MIDI out on, this part out */
static int midi_ch(int part) { return mo_ch[midi_p(part)] & 15; }
static int midi_num(float cents)
{
    int m = (int)fm_floorf((cents + 6900.0f) * 0.01f + 0.5f);
    return m < 0 ? 0 : m > 127 ? 127 : m;
}
static void midi_on(voice_t *v)
{
    int k;
    if ((v->id >= FM_NKEY && v->id < FM_VOICE_ID) || v->id >= FM_MIDI_VID || !midi_ok(v->part) ||
        (mo_mode[v->part] & FM_MO_NOCOPY))
        return;
    k = FM_FAR(mo_start)(midi_ch(v->part), midi_num(v->base), v->vel, midi_p(v->part), 0, -1);
    if (k < 0)
        return;                                    /* (another part's note held there) */
    v->mout = (uint8_t)(k + 1);
    v->mch = mo[k].turn;
}
static void midi_off(voice_t *v)                  /* its note-off: at the key-up or release, when its sound ended by
                                                     itself still held (a hyoshigi's crack), re-plucked, stolen */
{
    if (v->mout) {
        int k = v->mout - 1;
        if (mo[k].on && mo[k].turn == v->mch && mo[k].id == -1)
            FM_FAR(mo_end)(k);
        v->mout = 0;
    }
}

/* voice i starting a note of engine eng: past the engines' budget (eng.c ENG_COST) the oldest others let go fast (the
 * released first, a kept part's held never: as alloc_voice steals), so the voices never take more time than twelve
 * FM voices (all FM: never past it). A voice letting go that fast costs nothing here: it ends within a block or two */
#define ENG_CUT_M 0.97934f                         /* (10 ms to -80 dB, a sample) */
static void release(int i);
static int eng_oldest(int i)                       /* the voice to let go fast, not i (-1: none, all kept drones) */
{
    int k, best = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    for (k = 0; k < FM_NVOICE; k++) {
        const voice_t *v = &vc[k];
        uint32_t o = v->order + (v->down ? 0x80000000u : 0u);
        if (!v->live || k == i || (!v->down && v->yo_m <= ENG_CUT_M) || (v->down && parts[v->part].keep))
            continue;
        if (o < oldest) {
            oldest = o;
            best = k;
        }
    }
    return best;
}
static void eng_cut(int k)
{
    release(k);
    vc[k].yo_m = ENG_CUT_M;
    if (vc[k].eng)
        vc[k].u.e.fast = 1;                        /* (its last ~10 ms: the FM-1 measured a chord's notes let go so still
                                                    * rendering every mode, eleven voices at once, 104 % of a block) */
}
/* the heavy effects' share of the budget, quarters of an FM voice: on the FM-1 the delay, the chorus and the Shimmer
 * together took ~12 % more, an FM voice ~4 % */
static int eng_fx_cost(void) { return (dly_on ? 4 : 0) + (ch_mix > 0.0f ? 4 : 0) + (rv_kind == FM_RV_SHIMMER ? 4 : 0); }
static void eng_budget(int i, int eng)
{
    int k, c = ENG_COST[eng];
    for (k = 0; k < FM_NVOICE; k++)
        if (vc[k].live && k != i)                  /* (one letting go fast still renders: a quarter, its few modes) */
            c += vc[k].down || vc[k].yo_m > ENG_CUT_M ? ENG_COST[vc[k].eng] : ENG_COST[vc[k].eng] / 4;
    while (c > ENG_BUDGET - eng_fx_cost()) {
        int best = eng_oldest(i);
        if (best < 0)
            return;                                /* (all kept drones, or all letting go already) */
        eng_cut(best);
        c -= ENG_COST[vc[best].eng] - ENG_COST[vc[best].eng] / 4;
    }
}
/* the time itself (the FM-1's, measured: the table above is the host's, and the effects are not in it): past ~85 % of
 * the budget the oldest voice lets go fast, the next only once that one has ended (it takes a block or two), till it
 * is under (a held drone never) */
#define ENG_LOAD_HI 218u
static void eng_load_guard(void)
{
    int k;
    if (fm_load_q8 <= ENG_LOAD_HI)
        return;
    for (k = 0; k < FM_NVOICE; k++)
        if (vc[k].live && !vc[k].down && vc[k].yo_m <= ENG_CUT_M)
            return;                                /* (one letting go fast already) */
    if ((k = eng_oldest(-1)) >= 0)
        eng_cut(k);
}

/* (re)start voice i on pitch `cents` (from A4) for key id with part `part`'s patch; fresh = from silence.
 * Part 0 (the instrument) also takes the bend; it plays centered with no automatic release */
static void pluck_part(int i, int id, float cents, float next_up, int fresh, int part, int vel)
{
    voice_t *v = &vc[i];
    const uint8_t *pp = parts[part].pat;
    /* the nearest MIDI note of the pitch: the FM6 core's keyboard level and rate scaling and its detune curve
     * are set from it at note-on, as on the DX7 (the pitch itself comes from the cents, per block) */
    int mn = (int)fm_floorf((cents + parts[part].ucents + 6900.0f) * 0.01f + 0.5f);
    int was_down = v->live && v->down;
    int stolen = v->live && v->id != id && !(part == 0 && par[P_MONO] && was_down);
    mn = mn < 0 ? 0 : mn > 127 ? 127 : mn;
    midi_off(v);                                   /* (a voice re-plucked or stolen: its last note ends) */
    eng_budget(i, parts[part].eng);
    if (v->eng != parts[part].eng)                 /* shortcut: a voice stolen across engines starts from silence (its
                                                    * last note cut, not faded); a fade first if it clicks on the FM-1 */
        fresh = 1;
    if (fresh) {
        v->dc = 0.0f;
        v->g = 0.0f;
    }
    smooth_jump(&v->pitch, cents);                 /* a pluck is a new pitch at once (phase-continuous: no click) */
    v->pitch.k = k_fast;
    v->sliding = 0;
    v->id = id;
    v->base = cents;
    v->next_up = next_up;
    v->yo_g = 1.0f;
    v->yo_m = 1.0f;
    v->down = 1;
    v->live = 1;
    v->vel = (uint8_t)vel;
    v->part = (uint8_t)part;
    v->mn = (uint8_t)mn;
    v->pl = v->pr = 1.0f;
    v->amp = 1.0f;
    v->dur = -1;
    v->order = ++order_n;
    if (parts[part].eng)
        eng_begin(&v->u.e, parts[part].slot - FM_ENG_SLOT, &parts[part], vel, fresh, !was_down || stolen, stolen, i);
    else
        fm6_note_init(&v->u.n, pp, mn, vel, fresh);
    v->eng = parts[part].eng;
    fm6_lfo_key(&parts[part].lfo);
    midi_on(v);
    if (part != 0) {
        if (bend_voice == i)
            bend_voice = -1;
        return;
    }
    bend_voice = i;
    bend_targets();
}

static int note_vel = 100;                        /* the instrument's notes: 100, a MIDI note its own */
static void pluck(int i, int id, float cents, float next_up, int fresh)
{
    pluck_part(i, id, cents, next_up, fresh, 0, orn[ORN_STRONG] ? 127 : note_vel);
    if (note_vel != 100) {                        /* a MIDI note's loudness (the patches' velocity is the brightness):
                                                   * 64 about 6 dB under 100, 127 1 dB over */
        float x = (float)note_vel * 0.01f;
        vc[i].amp = fm_minf(1.12f, x * fm_sqrtf(x));
    }
}

/* voice i slides to key id without a new attack (SLIDE, or 単音 with SLIDE) */
static void slide_to(int i, int id, float cents, float next_up)
{
    voice_t *v = &vc[i];
    v->id = id;
    v->base = cents;
    v->next_up = next_up;
    v->pitch.k = k_slide;
    v->sliding = 1;
    smooth_set(&v->pitch, cents);
    v->order = ++order_n;
    bend_voice = i;
    bend_targets();
}

/* key-up: 余韻 is the release. The FM6 envelope is not told (its own R4 would cut a long 余韻 short): the
 * note keeps decaying as it would under a held key and the 余韻 gain takes it away, 20 ms .. 8 s */
static void release(int i)
{
    voice_t *v = &vc[i];
    if (!v->live || !v->down)
        return;
    v->down = 0;
    v->yo_m = v->part ? parts[v->part].yo_mult : yo_mult;
#ifdef FM_NO_SMOOTH
    if (par[P_YOIN] == 0)
        v->yo_g = 0.0f;
#endif
    midi_off(v);
}

static void held_push(int id)
{
    int k;
    for (k = 0; k < nheld; k++)
        if (held[k] == id)
            return;
    if (nheld < 64)
        held[nheld++] = id;
}
static void held_remove(int id)
{
    int k, j = 0;
    for (k = 0; k < nheld; k++)
        if (held[k] != id)
            held[j++] = held[k];
    nheld = j;
}

/* the legato voice (単音, or SLIDE): the one voice that follows the held stack */
static int legato_voice(void)
{
    int i, best = -1;
    uint32_t newest = 0;
    for (i = 0; i < FM_NVOICE; i++)
        if (vc[i].live && vc[i].down && vc[i].order >= newest) {
            newest = vc[i].order;
            best = i;
        }
    return best;
}

static void note_on(int id, float cents, float next_up)
{
    int i = find_voice(id), lv;
    held_push(id);
    if (i >= 0) {                                  /* the same key again: re-excite its own voice */
        pluck(i, id, cents, next_up, 0);
        return;
    }
    lv = legato_voice();
    if (par[P_MONO] && lv >= 0) {                  /* 単音: the one voice moves to the new key */
        if (par[P_SLIDE])
            slide_to(lv, id, cents, next_up);
        else
            pluck(lv, id, cents, next_up, 0);
        return;
    }
    if (par[P_SLIDE] && lv >= 0) {                 /* SLIDE in 和音: the most recent voice slides, the rest ring */
        slide_to(lv, id, cents, next_up);
        return;
    }
    i = alloc_voice();
#ifdef FM_NO_SMOOTH
    pluck(i, id, cents, next_up, 1);
#else
    pluck(i, id, cents, next_up, !vc[i].live);
#endif
}

static void note_off(int id)
{
    int i = find_voice(id), lv;
    held_remove(id);
    if (i < 0)
        return;
    if ((par[P_MONO] || par[P_SLIDE]) && nheld > 0 && vc[i].down) {   /* back to the key still held */
        int back = held[nheld - 1];
        float nu, c = back < FM_NKEY ? key_cents(back, &nu) : vc[i].base;
        if (find_voice(back) >= 0) {              /* it sounds already (poly before the switch): this one just goes
                                                   * (else the held key had two voices, one never let go) */
            release(i);
            return;
        }
        lv = i;
        if (par[P_SLIDE])
            slide_to(lv, back, c, nu);
        else
            pluck(lv, back, c, nu, 0);
        return;
    }
    release(i);
}

/* a scene note (fm_voice): its own voice, outside the instrument's held stack, mono and slide. Pan is
 * constant power, normalized so the center is unity (the instrument's level is unchanged) */
static void voice_on(int id, int part, float cents, int vel, int pan, int dur_ms)
{
    const int8_t *r = part_rec[part];
    int i;
    float p;
    if (part_mute[part])
        return;
    if (r) {                                      /* its track's Pan, Velocity and Length (0: as asked) */
        if (r[FM_TR_PAN])
            pan = tr_clamp(pan + 16 * r[FM_TR_PAN], 0, 127);
        if (r[FM_TR_VEL])
            vel = tr_clamp(vel + 9 * r[FM_TR_VEL], 1, 127);
        if (r[FM_TR_LEN] && dur_ms > 0)
            dur_ms = (int)fm_minf(32767.0f, (float)dur_ms * fm_exp2f((float)tr_clamp(r[FM_TR_LEN], -7, 7) * (1.0f / 3.0f)));
    }
    i = find_voice(id);
    p = pan >= 64 ? 0.5f + (float)(pan - 64) * (0.5f / 63.0f) : (float)pan * (0.5f / 64.0f);   /* 64: the center exactly */
    voice_t *v;
    if (i < 0)
        i = alloc_voice();
    pluck_part(i, id, cents, cents + 100.0f, !vc[i].live, part, vel);
    v = &vc[i];
    if (part == FM_PLAY_PART)
        smooth_jump(&v->pitch, cents + fm_play_bend_now);   /* (a note under a held wheel starts there) */
    v->pl = 1.41421356f * fm_sin_turns(0.25f - 0.25f * p);   /* cos */
    v->pr = 1.41421356f * fm_sin_turns(0.25f * p);
    v->dur = dur_ms > 0 ? (int32_t)((float)dur_ms * (FM_SR / 1000.0f)) : -1;
    /* loudness by velocity, whatever the patch's own response (a koto's barely moves): (vel / 90)^1.5, so
     * 38 .. 108 spans about 13 dB and 90 is unchanged */
    {
        float x = (float)vel * (1.0f / 90.0f);
        v->amp = x * fm_sqrtf(x);
    }
}

int fm_voice_held(int id)
{
    int i;
    for (i = 0; i < FM_NVOICE; i++)
        if (vc[i].live && vc[i].down && vc[i].id == id)
            return 1;
    return 0;
}

static void quiet(void)
{
    int i;
    for (i = 0; i < FM_NVOICE; i++) {
        midi_off(&vc[i]);
        vc[i].live = vc[i].down = 0;
        vc[i].id = -1;
        vc[i].yo_g = 0.0f;
    }
    nheld = 0;
    bed.drip = 0;                                 /* (and a shower's drips: silence is silence) */
    for (i = 0; i < BED_DROPS; i++)
        bed.d[i].left = 0;
    bend_voice = -1;
    bend_init(&bend);
    bend_targets();
    fm_play_bend_now = 0.0f;
    for (i = 0; i < MO_N; i++)
        mo_end(i);                                 /* (a counter note's too, on its own channel: all notes off goes
                                                    * on the first alone) */
    if (par[P_MIDI_OUT])
        fm_midi_out(0xB0, 123, 0);
}

/* ------------------------------------------------------------ settings --- */
static void adopt_patch(void)
{
    uint32_t i;
    for (i = 0; i < FM6_PACKED; i++)
        patch_cur_packed[i] = patch_pending[i];
    fm6_unpack(patch_cur_packed, patch);
    fm6_lfo_reset(&parts[0].lfo, patch);
    for (i = 0; i < 10u; i++)
        fm_patch_label[i] = (char)patch[FP_NAME + i];
    fm_patch_label[10] = 0;
}

/* a rate (0..99) a step s (-7..7) along: + slower (down to a third), - faster (toward 99, all the way at -7 for an
 * attack, 7 tenths for a decay: a pluck keeps its shape) */
static uint8_t part_rate(uint8_t r, int s, int fast10)
{
    return (uint8_t)(s > 0 ? r * (21 - 2 * s) / 21 : r + (99 - r) * -s / fast10);
}

static void patch_unpack(int slot, uint8_t *pat)   /* a built-in patch: P_VOICE numbering or ZN_PATCH_BASE + n */
{
    if (slot >= ZN_PATCH_BASE && slot < ZN_PATCH_BASE + ZN_NPATCH)
        fm6_unpack(ZN_PATCH[slot - ZN_PATCH_BASE], pat);       /* ZEN-1's own (zen_patches.h) */
    else
        fm6_unpack(FM_PATCH[slot < 0 || slot >= FM_NPATCH ? 0 : slot], pat);
    if (slot >= FM_ENG_SLOT)                       /* an engine's sound: the Harp's LFO, still (its Motion page's) */
        pat[FP_LPMD] = pat[FP_LAMD] = 0;
}
int fm_slot_engine(int slot) { return slot >= FM_ENG_SLOT && slot < FM_ENG_SLOT + FM_NESND ? ENG_SND[slot - FM_ENG_SLOT].eng : FM_ENG_FM; }
static const uint8_t TR_AT[FM_TRN] = {[FM_TR_ALG] = FP_ALG, [FM_TR_FB] = FP_FB, [FM_TR_RATE] = FP_LFS,
                                      [FM_TR_WAVE] = FP_LFW, [FM_TR_VIB] = FP_LPMD, [FM_TR_TREM] = FP_LAMD};
static const uint8_t TR_HI[FM_TRN] = {[FM_TR_ALG] = 31, [FM_TR_FB] = 7, [FM_TR_RATE] = 99, [FM_TR_WAVE] = 5,
                                      [FM_TR_VIB] = 99, [FM_TR_TREM] = 99};
int fm_sound_base(int slot, int what)
{
    uint8_t pat[FP_SIZE + 1];
    if (what < 0 || what >= FM_TRN || !(FM_TR_ABS >> what & 1u))
        return 0;
    if (fm_slot_engine(slot) && (what == FM_TR_ALG || what == FM_TR_FB))
        return ENG_SND[slot - FM_ENG_SLOT].ab[what == FM_TR_FB];
    patch_unpack(slot, pat);
    return pat[TR_AT[what]] > TR_HI[what] ? TR_HI[what] : pat[TR_AT[what]];
}
void fm_notes_now(int part, uint32_t n[4])
{
    int i;
    n[0] = n[1] = n[2] = n[3] = 0;
    for (i = 0; i < FM_NVOICE; i++) {
        const voice_t *v = &vc[i];
        if (v->live && (part < 0 || v->part == part) && (v->down || v->yo_g > 0.1f))
            n[v->mn >> 5 & 3u] |= 1u << (v->mn & 31u);
    }
}
int fm_part_byte(int part, int at)
{
    return part >= 0 && part < FM_NPART && at >= 0 && at <= FP_SIZE ? parts[part].pat[at] : -1;
}
/* the part's patch, unpacked again: its track settings over it (fumi.h FM_TR_*: all 0, the patch as it is), then
 * the player's Attack and Decay (EDIT's: every operator's first rate; its second, third and fourth) */
static void part_shape(part_t *pt)
{
    const int8_t *r = part_rec[pt - parts];
    int k, i, j = 0;
    if (pt->eng) {                                 /* non-FM: update LFO only so any ringing FM voice keeps its operators */
        uint8_t tmp[FP_SIZE + 1];
        patch_unpack(pt->slot, tmp);
        pt->pat[FP_LFS] = tmp[FP_LFS];
        pt->pat[FP_LFD] = tmp[FP_LFD];
        pt->pat[FP_LFW] = tmp[FP_LFW];
        pt->pat[FP_LKS] = tmp[FP_LKS];
        pt->pat[FP_LPMD] = 0;
        pt->pat[FP_LAMD] = 0;
        if (r) {
            static const uint8_t LFO_K[4] = {FM_TR_RATE, FM_TR_WAVE, FM_TR_VIB, FM_TR_TREM};
            for (k = 0; k < 4; k++) {
                int f = LFO_K[k];
                if (r[f] > 0)
                    pt->pat[TR_AT[f]] = (uint8_t)tr_clamp(r[f] - 1, 0, TR_HI[f]);
            }
        }
        if (pt->motion && !(r && r[FM_TR_TREM] > 0))
            pt->pat[FP_LAMD] = 0;
        return;
    }
    patch_unpack(pt->slot, pt->pat);
    if (r) {
        uint8_t *p = pt->pat;
        uint32_t car;
        for (k = 0; k < FM_TRN; k++)
            if ((FM_TR_ABS >> k & 1u) && r[k] > 0)
                p[TR_AT[k]] = (uint8_t)tr_clamp(r[k] - 1, 0, TR_HI[k]);
        if (r[FM_TR_VIB] > 0 && p[FP_LPMS] < 3)
            p[FP_LPMS] = 3;                        /* (a vibrato asked for is heard) */
        car = fm6_carriers(p[FP_ALG]);
        for (k = 0; k < 6; k++) {
            uint8_t *op = p + k * FP_OP;
            op[FP_KVS] = (uint8_t)tr_clamp(op[FP_KVS] + tr_clamp(r[FM_TR_TOUCH], -7, 7), 0, 7);
            op[FP_R1 + 3] = part_rate(op[FP_R1 + 3], tr_clamp(r[FM_TR_RELEASE], -7, 7), 10);
            if (!(car >> k & 1u)) {                /* a modulator */
                if (!op[FP_MODE])
                    op[FP_FC] = (uint8_t)tr_clamp(op[FP_FC] + tr_clamp(r[FM_TR_RATIO], -12, 12), 0, 31);
                for (i = 1; i < 3; i++)
                    op[FP_R1 + i] = part_rate(op[FP_R1 + i], -tr_clamp(r[FM_TR_SNAP], -7, 7), 10);
                continue;
            }
            if (k != 5 && !op[FP_MODE])            /* (operator 1, the sixth here, keeps the note) */
                op[FP_FC] = (uint8_t)tr_clamp(op[FP_FC] + tr_clamp(r[FM_TR_PARTIAL], -12, 12), 0, 31);
            op[FP_DET] = (uint8_t)tr_clamp(op[FP_DET] + (j++ & 1 ? -1 : 1) * tr_clamp(r[FM_TR_DETUNE], 0, 7), 0, 14);
            op[FP_L1 + 2] = (uint8_t)tr_clamp(op[FP_L1 + 2] + 7 * tr_clamp(r[FM_TR_SUSTAIN], -7, 7), 0, 99);
            if (r[FM_TR_TREM] > 0 && op[FP_AMS] < 2)
                op[FP_AMS] = 2;                    /* (a tremolo asked for is heard) */
        }
    }
    if (pt->motion && !(r && r[FM_TR_TREM] > 0))
        pt->pat[FP_LAMD] = 0;                      /* (a part in motion: the patch's own tremolo still, its level steady) */
    for (k = 0; k < 6; k++) {
        uint8_t *op = pt->pat + k * FP_OP;
        op[FP_R1] = part_rate(op[FP_R1], pt->ed[FM_ED_ATTACK], 7);
        for (i = 1; i < 4; i++)
            op[FP_R1 + i] = part_rate(op[FP_R1 + i], pt->ed[FM_ED_DECAY], 10);
    }
}

/* the part's levels, release and octave: the player's touch (EDIT: Bright, Level) and its track's (Release, Octave) */
static void part_vals(part_t *pt)
{
    const int8_t *r = part_rec[pt - parts];
    float t = (float)(pt->rel_ms < 20 ? 20 : pt->rel_ms > 8000 ? 8000 : pt->rel_ms) * 0.001f;
    int ur = r ? tr_clamp(r[FM_TR_RELEASE], -7, 7) : 0;
    pt->modlvl = pt->ed[FM_ED_BRIGHT] * ((1 << 24) / 3);   /* (2 dB a step: 1 << 24 is 6 dB) */
    pt->trim = fm_expf((float)pt->ed[FM_ED_LEVEL] * (1.5f * 0.115129f));   /* (1.5 dB a step: ln 10 / 20) */
    if (ur)
        t *= fm_exp2f((float)ur * (1.0f / 3.0f));
    pt->yo_mult = fm_expf(-6.9078f / (t * FM_SR));
    pt->ucents = (float)(r ? tr_clamp(r[FM_TR_OCT], -2, 2) * 1200 : 0);
}

static void part_cmd(int part, int what, int v)
{
    part_t *pt = &parts[part];
    switch (what) {
    case PART_PATCH: {                             /* sounding notes of the part take it from their next block */
        int16_t to = (int16_t)(v >= ZN_PATCH_BASE && v < ZN_PATCH_BASE + ZN_NPATCH ? v
                               : fm_slot_engine(v) ? v : v < 0 ? 0 : v >= FM_NPATCH ? FM_NPATCH - 1 : v);
        int i, to_eng = fm_slot_engine(to);
        if (to != pt->slot && !pt->keep && !to_eng) /* (an FM note reads its part's operators each block: a new FM
                                                     * patch mid-note jumped, a click. Let go in ~10 ms instead; a kept
                                                     * part's or a scene-held note stays, and a non-FM patch leaves pat) */
            for (i = 0; i < FM_NVOICE; i++)
                if (vc[i].live && vc[i].part == part && !vc[i].eng && !(vc[i].id == -1 && vc[i].dur >= 0))
                    eng_cut(i);
        pt->slot = to;
        pt->eng = (uint8_t)to_eng;
        part_shape(pt);
        fm6_lfo_reset(&pt->lfo, pt->pat);
        part_vals(pt);
        break;
    }
    case PART_SHAPE: {                             /* its track settings changed: its sounding notes too (their
                                                    * operators' pitches; the LFO's phase kept) */
        int i, k;
        part_shape(pt);
        fm6_lfo_reset(&pt->lfo, pt->pat);
        part_vals(pt);
        for (i = 0; i < FM_NVOICE; i++)
            if (vc[i].live && vc[i].part == part && !vc[i].eng)   /* (an engine's reads its track every block) */
                for (k = 0; k < 6; k++)
                    vc[i].u.n.base[k] = fm6_osc_base(pt->pat + k * FP_OP, vc[i].mn, 0);
        break;
    }
    case PART_EDIT + FM_ED_BRIGHT:
        pt->ed[FM_ED_BRIGHT] = (int8_t)v;
        part_vals(pt);
        break;
    case PART_EDIT + FM_ED_ATTACK:
    case PART_EDIT + FM_ED_DECAY:
        pt->ed[what - PART_EDIT] = (int8_t)v;
        part_shape(pt);                            /* (the LFO goes on) */
        break;
    case PART_EDIT + FM_ED_LEVEL:
        pt->ed[FM_ED_LEVEL] = (int8_t)v;
        part_vals(pt);
        break;
    case PART_TONE:
        pt->tone_to = (float)v * 0.01f;
        break;
    case PART_MOTION:
        pt->motion = (int8_t)v;
        if (!v)
            pt->mot = 0;
        part_shape(pt);
        break;
    case PART_RELEASE:
        pt->rel_ms = (int16_t)(v < 20 ? 20 : v > 8000 ? 8000 : v);
        part_vals(pt);
        break;
    case PART_MIDI: {                              /* (a mode or a channel changed: what it had out ends; a longest
                                                    * changed: what it has out ends by then at most) */
        int k, ch = (v >> 8 & 31) - 1;
        uint16_t lim = (uint16_t)((v >> 2 & 63) * 500);
        int32_t ls = (int32_t)((float)lim * (FM_SR / 1000.0f));
        for (k = 0; k < MO_N; k++)
            if (mo[k].on && mo[k].part == part) {
                if ((v & 3) != mo_mode[part] || ch != mo_ch[part])
                    mo_end(k);
                else if (lim && (mo[k].left < 0 || mo[k].left > ls))
                    mo[k].left = ls;
            }
        mo_mode[part] = (uint8_t)(v & 3);
        mo_lim[part] = lim;
        mo_ch[part] = (int8_t)ch;
        break;
    }
    case PART_MUTE: {
        int i;
        part_mute[part] = (uint8_t)v;
        for (i = 0; v == 2 && i < FM_NVOICE; i++)
            if (vc[i].live && vc[i].part == part)
                eng_cut(i);
        if (v == 2)
            mo_end_if(part, -1);                   /* (its counter notes too) */
        break;
    }
    case PART_LEVEL:
        pt->slevel = (float)(v < 0 ? 0 : v > 100 ? 100 : v) * 0.01f;
        pt->level = pt->fader >= 0.0f ? pt->fader : pt->slevel;
        break;
    case PART_FADER:
        pt->fader = v < 0 ? -1.0f : (float)(v > 100 ? 100 : v) * 0.01f;
        pt->level = pt->fader >= 0.0f ? pt->fader : pt->slevel;
        break;
    case PART_DSEND: {
        int i;
        pt->dsend = (float)(v < 0 ? 0 : v > 100 ? 100 : v) * 0.01f;
        for (dsends_on = 0, i = 1; i < FM_NPART; i++)
            dsends_on |= parts[i].dsend != 1.0f;
        break;
    }
    case PART_KEEP: pt->keep = (uint8_t)(v != 0); break;
    case PART_SEND: {
        int i;
        pt->send = (float)(v < 0 ? 0 : v > 100 ? 100 : v) * 0.01f;
        for (sends_on = 0, i = 1; i < FM_NPART; i++)
            sends_on |= parts[i].send != 1.0f;
        break;
    }
    default: break;
    }
}

static void load_builtin(int s)
{
    uint32_t i;
    s = s < 0 ? 0 : s >= FM_NPATCH ? FM_NPATCH - 1 : s;
    for (i = 0; i < FM6_PACKED; i++)
        patch_pending[i] = FM_PATCH[s][i];
    adopt_patch();
    fm_patch_custom = 0;
}

static void apply(int p, int v)
{
    const fm_param_t *pi = &PARAMS[p];
    v = v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v;
    par[p] = (int16_t)v;
    switch (p) {
    case P_HON: case P_SCALE: case P_TUNING: case P_DEPTH: case P_FINE: case P_A4: case P_OCTAVE:
        tuning_from_params();
        retune();
        break;
    case P_VOICE: load_builtin(v); break;
    case P_YOIN: {                                 /* the time to -60 dB after key-up: 20 ms .. 8 s */
        float t = 0.02f * fm_exp2f((float)v * 0.01f * 8.64f);   /* 2^8.64 = 400 */
        yo_mult = fm_expf(-6.9078f / (t * FM_SR));
        break;
    }
    case P_LEVEL:
        level_v = (float)v * 0.01f * (float)v * 0.01f;
        smooth_set(&level_sm, level_v * scene_g);
        break;
    case P_VIB_RATE: vib_inc = 0.5f * fm_exp2f((float)v * 0.04f) * (float)BLK / FM_SR; break;   /* 0.5 .. 8 Hz */
    case P_VIB_DEPTH: vib_depth = (float)v * 0.5f; break;                                       /* 0 .. 50 cents */
    case P_TRILL_RATE: trill_period = 0.4f * fm_exp2f(-(float)v * 0.02737f) * FM_SR; break;     /* 400 .. 60 ms */
    case P_TRILL_VAR: trill_var = (float)v * 0.01f * 0.35f; break;
    case P_BEND_UP: case P_BEND_DOWN: case P_BEND_TIME: bend_targets(); break;
    case P_SLIDE_TIME: k_slide = 1.0f - fm_expf(-BLK_MS / (float)v); break;
    case P_LOWCUT: hp_a = 1.0f - fm_expf(-FM_TWO_PI * 20.0f * fm_exp2f((float)v * 0.0432f) / FM_SR); break;   /* 20 .. 400 Hz */
    case P_HIGHCUT:
        lp_a = v >= 100 ? 1.0f : 1.0f - fm_expf(-FM_TWO_PI * 1000.0f * fm_exp2f((float)v * 0.04f) / FM_SR);   /* 1 .. 16 kHz */
        break;
    case P_CHARACTER: char_amt = (float)v * 0.01f; break;
    case P_REVERB: rev_send = (float)v * 0.01f * (float)v * 0.01f; break;
    case P_REV_SIZE: plate_size((float)v * 0.01f); break;
    case P_MIDI_OUT:
        if (!v) {
            int k;
            for (k = 0; k < FM_NVOICE; k++)
                midi_off(&vc[k]);
            for (k = 0; k < MO_N; k++)
                mo_end(k);
            fm_midi_out(0xB0, 123, 0);
        }
        break;
    default:
        if (p >= P_USER0) {
            tuning_from_params();
            retune();
        }
        break;
    }
}

void fm_init(void)
{
    int i;
    q_w = q_r = off_w = off_r = 0;
    fm_cmd_drops = 0;
    tuning_defaults(&tun);
    bend_init(&bend);
    plate_init();
    plate_kind(0);
    bed_init();
    tape_target = tape_amt = tape_env = tape_wow = 0.0f;
    rv_in = rv_in_to = 1.0f;
    for (i = 0; i < MO_N; i++)
        mo[i].on = 0;
    for (i = 0; i < FM_NPART; i++)
        mo_mode[i] = fm_part_midi_set[i], mo_lim[i] = (uint16_t)(fm_part_mlim_set[i] * 500u),
        mo_ch[i] = fm_part_mch_set[i];               /* (as last asked: fm_part_midi asks only on a change) */
    tape_lp[0] = tape_lp[1] = tape_hp[0] = tape_hp[1] = 0.0f;
    depth_target = depth_amt = 0.0f;
    depth_a = 1.0f;
    depth_lp[0][0] = depth_lp[0][1] = depth_lp[1][0] = depth_lp[1][1] = 0.0f;
    smooth_init(&level_sm, 8.0f, 0.0f, BLK_MS);
    level_cur = 0.0f;
    k_fast = 1.0f - fm_expf(-BLK_MS / 12.0f);
    for (i = 0; i < FM_NVOICE; i++) {
        vc[i].live = vc[i].down = 0;
        vc[i].id = -1;
        vc[i].yo_g = vc[i].g = vc[i].dc = 0.0f;
        smooth_init(&vc[i].pitch, 12.0f, 0.0f, BLK_MS);
        vc[i].sliding = 0;
        vc[i].part = 0;
        vc[i].pl = vc[i].pr = 1.0f;
        vc[i].amp = 1.0f;
        vc[i].dur = -1;
    }
    for (i = 0; i < ORN_N; i++)
        orn[i] = 0;
    nheld = 0;
    bend_voice = -1;
    ms_count = 0;
    ms_acc = 0.0f;
    vib_ph = vib_cur = 0.0f;
    trill_left = 0.0f;
    for (i = 0; i < 4; i++)
        hp_s[i] = lp_s1[i] = lp_s2[i] = warm_s[i] = 0.0f;
    fx_init();
    sends_on = dsends_on = 0;
    rv_xg = 1.0f;
    rv_next = -1;
    rlow_a = rlow_s = 0.0f;
    rv_w = 1.0f;
    pl_dk = 0.62f;
    pl_exc = (float)EXC;
    pl_fz = pl_fz_to = 0.0f;
    fm_peak = 0.0f;
    fm_nvoices = 0;
    for (i = 0; i < FM_NPART; i++) {
        parts[i].level = parts[i].slevel = parts[i].trim = parts[i].send = parts[i].dsend = 1.0f;
        parts[i].fader = -1.0f;
        fm_part_fader_set[i] = -1;
        fm_part_dsend_set[i] = 100;
        fm_part_meter[i] = part_pk[i] = 0.0f;
        parts[i].keep = 0;
        parts[i].motion = 0;
        parts[i].mot = 0;
        parts[i].tone = parts[i].tone_to = parts[i].mv = 0.0f;
        parts[i].tmod = 0;
        fm_part_tone_set[i] = 0;
        parts[i].rel_ms = 2000;
        fm_part_send_set[i] = 100;                /* (as the engine has them: fm_part_send, fm_part_edit) */
        fm_part_edit_set[i][0] = fm_part_edit_set[i][1] = fm_part_edit_set[i][2] = fm_part_edit_set[i][3] = 0;
        part_cmd(i, PART_PATCH, PARAMS[P_VOICE].def);
        part_cmd(i, PART_RELEASE, 2000);
    }
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    load_builtin(PARAMS[P_VOICE].def);
    patch_seen = patch_gen;
}

static void drain(void)
{
    while (q_r != q_w || off_r != off_w) {
        cmd_t c;
        if (q_r != q_w) {
            c = q[q_r % QN];
            BARRIER();
            q_r++;
        } else {
            off_cmd_t off = off_q[off_r % OFF_QN];
            c = (cmd_t){.c = off.c, .a = off.a};
            BARRIER();
            off_r++;
        }
        switch (c.c) {
        case C_SET: apply(c.a, c.b); break;
        case C_KEY:
            if (c.a < FM_NKEY) {
                if (c.b) {
                    float nu, cents = key_cents(c.a, &nu);
                    note_on(c.a, cents, nu);
                } else {
                    note_off(c.a);
                }
            }
            break;
        case C_NOTE:
            if (c.b) {
                note_vel = c.b >> 1 ? c.b >> 1 : 100;
                note_on(c.a, c.f, 100.0f);
                note_vel = 100;
            } else
                note_off(c.a);
            break;
        case C_ORN:
            if (c.a < ORN_N) {
                orn[c.a] = (uint8_t)(c.b != 0);
                if (c.a == ORN_DAMP && c.b) {      /* damp: every note let go fast, whatever 余韻 says */
                    int i;
                    for (i = 0; i < FM_NVOICE; i++)
                        if (vc[i].live) {
                            release(i);
                            vc[i].yo_m = fm_expf(-6.9078f / (0.03f * FM_SR));
                        }
                }
            }
            break;
        case C_BEND:
            bend_button(&bend, c.a, c.b & 1, (c.b >> 1) & 1, ms_count);
            break;
        case C_PANIC: quiet(); break;
        case C_PLAY_BEND: fm_play_bend_now = c.f; break;
        case C_VOICE: voice_on(c.a, c.part, c.f, c.vel, c.pan, c.b); break;
        case C_VOICE_OFF: {
            int i = find_voice(c.a);
            if (i >= 0)
                release(i);
            break;
        }
        case C_MIDI_NOTE:                          /* a counter note: out alone on its part's channel */
            if (midi_ok(c.a) && !part_mute[c.a])
                mo_start(midi_ch(c.a), midi_num(c.f), c.vel, c.a, c.b, -2);
            break;
        case C_PART: part_cmd(c.a, c.what, c.b); break;
        case C_GLIDE: {                            /* the voice slides (smooth.c, at its own time) and keeps sounding */
            int i = find_voice(c.a);
            if (i >= 0 && vc[i].part != 0) {
                vc[i].base = c.f;
                vc[i].pitch.k = 1.0f - fm_expf(-5.0f * BLK_MS / (float)c.b);   /* ms: there to within 1 % */
                vc[i].sliding = 1;
                smooth_set(&vc[i].pitch, c.f);
            }
            break;
        }
        case C_BED: bed_set(c.a, c.b); break;
        case C_BED_MOD: bed_mod(c.a, c.b); break;
        case C_BED_STYLE: bed_style(c.a, c.b); break;
        case C_TAPE: tape_target = (float)c.b * 0.01f; break;
        case C_DEPTH: depth_target = (float)c.b * 0.01f; break;
        case C_BEDS_HUSH: bed.hush = (uint8_t)c.b; break;
        case C_BED_VOL: bed.vol = (float)c.b * 0.01f; break;
        case C_FX: {                               /* the FX mode's: the reverb's own here, the rest fx.c's */
            float u = (float)c.b * 0.01f;
            switch (c.a) {
            case FM_FX_TONE: plate_tone(c.b); break;
            case FM_FX_RV_TYPE:                    /* (another kind: through the wet's dip, not a cut) */
                if (c.b != rv_kind || rv_next >= 0)
                    rv_next = (int8_t)(c.b < 0 || c.b >= FM_RV_N ? 0 : c.b);
                break;
            case FM_FX_LOWS:                       /* 100: all; less, a cut from ~20 Hz up to 800 Hz at 0 */
                rlow_a = c.b >= 100 ? 0.0f : 1.0f - fm_expf(-FM_TWO_PI * 800.0f * fm_exp2f(-5.32f * u) / FM_SR);
                break;
            case FM_FX_MOTION: plate_motion(c.b); break;
            case FM_FX_WIDTH: rv_w = c.b >= 100 ? 1.0f : u; break;
            case FM_FX_FREEZE: pl_fz_to = c.b ? 1.0f : 0.0f; break;
            case FM_FX_RV_BYP: rv_in_to = c.b ? 0.0f : 1.0f; break;
            default: fx_set(c.a, c.b); break;
            }
            break;
        }
        case C_SCENE_GAIN:                         /* the scenes' loudness over the level (smoothed with it) */
            scene_g = (float)c.b * 0.01f;
            smooth_set(&level_sm, level_v * scene_g);
            break;
        case C_VOICE_ALL_OFF: {                    /* every scene note lets go, held a moment first: the next scene's
                                                    * pads rise slowly, so the music is never gone between two scenes
                                                    * (their ids free for it; the instrument's and MIDI in's not touched) */
            int i;
            for (i = 0; i < FM_NVOICE; i++)
                if (vc[i].live && vc[i].id >= FM_VOICE_ID && vc[i].id < FM_MIDI_VID) {
                    vc[i].id = -1;
                    if (vc[i].dur < 0 || vc[i].dur > SCENE_HOLD)
                        vc[i].dur = SCENE_HOLD;
                }
            bed.drip = 0;                          /* and a shower's drips (the scene is left) */
            mo_end_if(-2, -1);                     /* (the counter notes: at once) */
            break;
        }
        case C_PATCH:
            if (patch_seen != patch_gen) {
                patch_seen = patch_gen;
                adopt_patch();
                fm_patch_custom = 1;
            }
            break;
        default: break;
        }
    }
}

/* -------------------------------------------------------------- render --- */
static void controls_block(void)
{
    int i, vib_on = par[P_VIB_ON] || orn[ORN_VIB], trill_on = par[P_TRILL_ON] || orn[ORN_TRILL];
    float b;
    ms_acc += BLK_MS;
    while (ms_acc >= 1.0f) {
        ms_acc -= 1.0f;
        ms_count++;
    }
    b = bend_value(&bend, ms_count);
    fm_bend_cents = b;
    /* vibrato: a sine, its depth easing in and out over about 100 ms */
    vib_ph += vib_inc;
    if (vib_ph >= 1.0f)
        vib_ph -= 1.0f;
    vib_cur += ((vib_on ? vib_depth : 0.0f) - vib_cur) * 0.03f;
    tape_amt += (tape_target - tape_amt) * 0.01f;   /* (~0.1 s) */
    depth_amt += (depth_target - depth_amt) * 0.01f;
    if (depth_amt > 0.001f)                         /* (the cutoff: 16 kHz x (1.2 / 16)^depth) */
        depth_a = 1.0f - fm_expf(-6.2831853f * 16000.0f * fm_exp2f(-3.737f * depth_amt) / FM_SR);
    tape_ph1 += 0.33f * (float)BLK / FM_SR;         /* wow 0.33 Hz, flutter 4.7 Hz */
    tape_ph2 += 4.7f * (float)BLK / FM_SR;
    if (tape_ph1 >= 1.0f)
        tape_ph1 -= 1.0f;
    if (tape_ph2 >= 1.0f)
        tape_ph2 -= 1.0f;
    tape_wow = tape_amt * (6.0f * fm_sin_turns(tape_ph1) + 1.2f * fm_sin_turns(tape_ph2));   /* cents */
    /* trill: the most recent held key re-plucked at the rate, each repeat a little early or late */
    if (trill_on && nheld > 0) {
        trill_left -= (float)BLK;
        if (trill_left <= 0.0f) {
            int id = held[nheld - 1], v = find_voice(id);
            if (v >= 0)
                pluck(v, id, vc[v].base, vc[v].next_up, 0);
            trill_left = trill_period * (1.0f + trill_var * frand());
        }
    } else {
        trill_left = 0.0f;
    }
    for (i = 0; i < FM_NPART; i++) {
        parts[i].lfo_v = fm6_lfo_sample(&parts[i].lfo);
        parts[i].lfo_d = fm6_lfo_delay(&parts[i].lfo);
        if (parts[i].motion) {                    /* a slow wave (37 s) on the brightness, never the pitch */
            float a;
            parts[i].mph += (float)BLK / (37.0f * FM_SR);
            if (parts[i].mph >= 1.0f)
                parts[i].mph -= 1.0f;
            a = parts[i].mph * 2.0f - 1.0f;           /* (a parabola's sine: smooth enough this slow) */
            parts[i].mot = (int32_t)((float)parts[i].motion * (float)((1 << 24) / 3) * 4.0f * a * (1.0f - fm_fabsf(a)));
        }
        if (parts[i].tone != parts[i].tone_to) {   /* the scene's tone, glided (~0.8 s), then there exactly */
            float d = parts[i].tone_to - parts[i].tone;
            parts[i].tone = fm_fabsf(d) < 0.002f ? parts[i].tone_to : parts[i].tone + d * ((float)BLK / (0.8f * FM_SR));
            parts[i].tmod = (int32_t)(parts[i].tone * 16777216.0f);
        }
        parts[i].mv = (float)parts[i].mot * (1.0f / 16777216.0f) + parts[i].tone;
    }
    for (i = 0; i < FM_NVOICE; i++) {
        voice_t *v = &vc[i];
        if (!v->live)
            continue;
        smooth_set(&v->pitch, v->base + (i == bend_voice ? b : 0.0f) + (v->part == FM_PLAY_PART ? fm_play_bend_now : 0.0f));
    }
}

static void render_voices(void)
{
    int i, k, nv = 0;
    float vib = vib_cur * fm_sin_turns(vib_ph);
    for (i = 0; i < FM_NVOICE; i++) {
        voice_t *v = &vc[i];
        const part_t *pt = &parts[v->part];
        const uint8_t *pp = pt->pat;
        int32_t bus[BLK];
        float cents, g0, g1, dg, g, pl = v->pl, pr = v->pr, pk = 0.0f;
        int on;
        if (!v->live)
            continue;
        if (v->down && v->dur >= 0) {             /* a scene note's own length */
            v->dur -= BLK;
            if (v->dur < 0)
                release(i);
        }
        cents = smooth_step(&v->pitch);
        if (v->sliding && cents == v->pitch.target) {   /* arrived: bends and tuning changes glide fast again */
            v->sliding = 0;
            v->pitch.k = k_fast;
        }
        if (v->part == 0)
            cents += vib;                         /* ビブラート is the instrument's */
        else
            cents += tape_wow + pt->ucents;       /* the tape's waver is the scene's */
        on = v->eng ? eng_block(&v->u.e, pt, cents, v->vel, bus)
                    : fm6_note_compute(&v->u.n, pp, bus, pt->lfo_v, pt->lfo_d, fm6_logfreq_cents(cents + 6900.0f),
                                       pp[FP_ALG] & 31u, pp[FP_FB] & 7u, DT0, pt->modlvl + pt->mot + pt->tmod);
        if (!on || (!v->down && v->yo_g < 1e-4f)) {
            if (v->eng || fm6_note_done(&v->u.n, pp, pp[FP_ALG] & 31u) || (!v->down && v->yo_g < 1e-4f)) {
                if (v->down)
                    midi_off(v);
                v->live = 0;
                v->g = 0.0f;
                if (bend_voice == i)
                    bend_voice = -1;
                continue;
            }
            v->g = 0.0f;
            nv++;
            continue;
        }
        nv++;
        /* the gain over the block: 余韻 after key-up, ramped from the last block's value */
        g0 = v->g;
        if (!v->down) {
            float m = v->yo_m, mb = m;
            for (k = 1; k < 5; k++)
                mb *= mb;                         /* m^16 */
            mb *= mb;                             /* m^32 = the block's multiplier */
            v->yo_g *= mb;
            (void)m;
        }
        g1 = 0.18f * v->yo_g * pt->level * pt->trim * v->amp;                  /* a full carrier = 0.36; eight koto attacks at once reach the soft clip gently */
        if (v->eng)
            g1 *= v->u.e.gain;                     /* (an engine's envelope, tremolo and level: eng.c) */
        dg = (g1 - g0) * (1.0f / (float)BLK);
#ifdef FM_NO_SMOOTH
        g0 = g1;
        dg = 0.0f;
#endif
        g = g0;
        for (k = 0; k < BLK; k++) {
            float x = (float)bus[k] * (1.0f / 16777216.0f), y = x - v->dc;
            v->dc += y * (1.0f / 1024.0f);         /* ~7 Hz: FM leaves sidebands at 0 Hz */
            g += dg;
            y *= g;
            mix[0][k] += y * pl;
            mix[1][k] += y * pr;
            if (sends_on)                          /* (the reverb's own bus: the part's send of it) */
                rbus[k] += y * (pl + pr) * 0.5f * pt->send;
            if (dsends_on)                         /* (the delay's: its send of it) */
                dbus[k] += y * (pl + pr) * 0.5f * pt->dsend;
            if (y > pk)
                pk = y;
            else if (-y > pk)
                pk = -y;
        }
        if (pk > part_pk[v->part])
            part_pk[v->part] = pk;
        v->g = g1;
    }
    fm_nvoices = (uint8_t)nv;
}

/* the voicing stages on one side of the mix: low cut, high cut (two poles), character */
static inline float tone(int c, float m)
{
    hp_s[c] += hp_a * (m - hp_s[c]);
    m -= hp_s[c];
    lp_s1[c] += lp_a * (m - lp_s1[c]);
    lp_s2[c] += lp_a * (lp_s1[c] - lp_s2[c]);
    m = lp_s2[c];
    if (char_amt > 0.0f) {                         /* character: warmth (a tilt toward the low mids) and a soft hand */
        warm_s[c] += 0.18f * (m - warm_s[c]);
        m += char_amt * 0.6f * (warm_s[c] - m);
        m = m + char_amt * (fm_tanhf(1.6f * m) * 0.625f - m);
    }
    return m;
}

static void render_block(int32_t *out, float gain)
{
    int k;
    float lv0 = level_cur, lv1 = smooth_step(&level_sm), dlv = (lv1 - lv0) * (1.0f / (float)BLK), lv = lv0, pk = 0.0f;
#ifdef FM_NO_SMOOTH
    lv = lv1;
    dlv = 0.0f;
#endif
    for (k = 0; k < BLK; k++)
        mix[0][k] = mix[1][k] = rbus[k] = dbus[k] = 0.0f;
    controls_block();
    chorus_block();
    delay_block();
    rv_in += (rv_in_to - rv_in) * 0.1f;           /* (the bypass: the reverb's input glides, ~20 ms) */
    plate_freeze_block();
    if (pl_clr)
        plate_clear_block();
    if (fm_ticks) {
        uint32_t a = fm_ticks();
        FM_FAR(render_voices)();
        prof_v += fm_ticks() - a;
    } else
        FM_FAR(render_voices)();
    for (k = 0; k < FM_NPART; k++) {               /* the meters: the block's peak, else falling (~1.5 s to -40 dB) */
        float m = fm_part_meter[k] * 0.985f;
        fm_part_meter[k] = part_pk[k] > m ? part_pk[k] : m;
        part_pk[k] = 0.0f;
    }
    bed_control();
    if (sends_on) {                                /* the beds go to the reverb whole: what they add, into rbus */
        for (k = 0; k < BLK; k++)
            rbus[k] -= 0.5f * (mix[0][k] + mix[1][k]);
        bed_render(mix[0], mix[1]);
        for (k = 0; k < BLK; k++)
            rbus[k] += 0.5f * (mix[0][k] + mix[1][k]);
    } else
        bed_render(mix[0], mix[1]);
    level_cur = lv1;
    for (k = 0; k < BLK; k++) {
        float ml = tone(0, mix[0][k]), mr = tone(1, mix[1][k]), wl, wr, l, r, rin, dl = 0.0f, dr = 0.0f;
        if (ch_mix > 0.0f)
            chorus(&ml, &mr);
        rin = sends_on ? tone(2, rbus[k]) : (ml + mr) * 0.5f;
        if (rlow_a > 0.0f) {                       /* the lows the reverb takes in */
            rlow_s += rlow_a * (rin - rlow_s);
            rin -= rlow_s;
        }
        if (dly_on) {                              /* the delay's echoes, into the reverb too */
            delay((dsends_on ? tone(3, dbus[k]) : (ml + mr) * 0.5f) * dly_send, &dl, &dr);
            rin += (dl + dr) * 0.5f;
        }
        if (pl_clr)                                /* (its tank being cleared: run, it carried the old kind's ring on
                                                    * into the part already cleared; the wet is off then anyway) */
            wl = wr = 0.0f;
        else
            reverb(rin * rev_send * rv_in * 0.5f, &wl, &wr);
        if (rv_next >= 0 || rv_xg < 1.0f) {        /* a kind changing: the wet down (~60 ms), the kind, up (~0.4 s) */
            if (rv_next >= 0) {
                rv_xg -= 1.0f / (0.06f * FM_SR);
                if (rv_xg <= 0.0f) {
                    rv_xg = 0.0f;
                    plate_kind(rv_next);
                    rv_next = -1;
                }
            } else if (!pl_clr && (rv_xg += 1.0f / (0.4f * FM_SR)) > 1.0f)
                rv_xg = 1.0f;
            wl *= rv_xg;
            wr *= rv_xg;
        }
        if (rv_w != 1.0f) {                        /* its width: mid and side */
            float m = (wl + wr) * 0.5f, s = (wl - wr) * 0.5f * rv_w;
            wl = m + s;
            wr = m - s;
        }
        lv += dlv;
        l = ml + wl + dl;
        r = mr + wr + dr;
        if (tape_amt > 0.001f) {                   /* tape: softened, a little saturated, and a ducked hiss */
            float a = 1.0f - 0.72f * tape_amt, drive = 1.0f + 1.5f * tape_amt, h, n, duck;
            tape_lp[0] += a * (l - tape_lp[0]);    /* ~16 kHz down to ~4 kHz */
            tape_lp[1] += a * (r - tape_lp[1]);
            l = fm_tanhf(tape_lp[0] * drive) / drive;
            r = fm_tanhf(tape_lp[1] * drive) / drive;
            tape_env += (fm_fabsf(l) + fm_fabsf(r) - tape_env) * 0.0005f;
            duck = 1.0f / (1.0f + tape_env * 60.0f);
            tape_rnd = tape_rnd * 1664525u + 1013904223u;
            n = (float)(int32_t)tape_rnd * (1.0f / 2147483648.0f);
            tape_hp[0] += 0.35f * (n - tape_hp[0]);  /* the noise less its lows: a hiss */
            h = (n - tape_hp[0]) * 0.007f * tape_amt * duck;
            tape_rnd = tape_rnd * 1664525u + 1013904223u;
            n = (float)(int32_t)tape_rnd * (1.0f / 2147483648.0f);
            tape_hp[1] += 0.35f * (n - tape_hp[1]);
            l += h;
            r += (n - tape_hp[1]) * 0.007f * tape_amt * duck;
        }
        if (depth_amt > 0.001f) {                  /* depth: mellower, the highs gone */
            depth_lp[0][0] += depth_a * (l - depth_lp[0][0]);
            depth_lp[0][1] += depth_a * (depth_lp[0][0] - depth_lp[0][1]);
            depth_lp[1][0] += depth_a * (r - depth_lp[1][0]);
            depth_lp[1][1] += depth_a * (depth_lp[1][0] - depth_lp[1][1]);
            l = depth_lp[0][1];
            r = depth_lp[1][1];
        }
        l *= lv * gain * OUT_TRIM;
        r *= lv * gain * OUT_TRIM;
        if (fm_fabsf(l) > pk)
            pk = fm_fabsf(l);
        out[2 * k] = (int32_t)(fm_tanhf(l) * 8300000.0f);
        out[2 * k + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
    }
    fm_peak = pk;                                  /* before the soft clip: above 1 means it is working */
}

void fm_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    uint32_t t0 = fm_ticks ? fm_ticks() : 0, t1 = 0;
    drain();
    eng_load_guard();
    mo_tick(n);
    if (fm_ticks)
        t1 = fm_ticks(), prof_v = 0;
    while (n >= BLK) {
        render_block(out, gain);
        out += 2 * BLK;
        n -= BLK;
    }
    if (fm_ticks) {                                /* (the slowest call's parts kept: where its time went) */
        uint32_t all = fm_ticks() - t0;
        if (all > fm_prof[0] + fm_prof[1] + fm_prof[2]) {
            fm_prof[0] = t1 - t0;
            fm_prof[1] = prof_v;
            fm_prof[2] = all - (t1 - t0) - prof_v;
            fm_prof[3] = fm_nvoices;
        }
    }
}
