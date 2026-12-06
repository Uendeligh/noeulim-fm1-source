/* SPDX-License-Identifier: GPL-3.0-only */
/* Portions Copyright (C) 2026 Uendeligh */
/* The UI: the panel and the screen, a scene's (the ambient section below; NOEULIM has no instrument mode). Part
 * of the unity build (after gfx.c and project.c); the host simulator includes it too. OCT- + OCT+ held 5 s:
 * update mode (main_fm1.c; never reassigned) */

static const uint8_t WHITE_K[FM_NWHITE] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[FM_NBLACK] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

/* the screen's colors: plain paper and ink (no warm tint: the scene is the painting, the UI its mount), one vermilion
 * kept for a short stroke (the knob just turned, a message); two themes (the global menu's Theme: the UI only, the
 * scenes keep their own). Each: the paper, a faint line (a rule, a bar's groove), the dim words, the ink, the
 * vermilion, the bar (the paper's) */
static const uint16_t AMB_THEME[2][6] = {
    {RGB(244, 243, 238), RGB(206, 204, 197), RGB(115, 113, 108), RGB(28, 30, 32), RGB(200, 60, 40), RGB(244, 243, 238)},
    {RGB(20, 22, 24), RGB(60, 62, 66), RGB(140, 142, 144), RGB(232, 230, 224), RGB(228, 104, 76), RGB(20, 22, 24)}};
static uint16_t amb_k[6];
#define K_BG (amb_k[0])
#define K_PANEL (amb_k[1])
#define K_DIM (amb_k[2])
#define K_TEXT (amb_k[3])
#define K_KOTO (amb_k[4])
#define K_BAR (amb_k[5])

static struct {
    uint32_t btn, keys, btn_used, kmute;           /* (kmute: keys taken for a mute, till let go) */
    uint32_t enc_t[NE];
    uint32_t home_t;                   /* HOME pressed at (its hold: kept free) */
    uint32_t play_t;                   /* PLAY pressed at (held: a new picture) */
    uint32_t save_t;                   /* SAVE pressed at (held 3 s: asks to put everything back to the defaults) */
    uint32_t edit_t;                   /* EDIT pressed at, a reset asking (amb.cf: held long is its no) */
    uint32_t btn_cf;                   /* the buttons a reset's asking took (down as it opened, or its no): no demo off HOME */
    uint8_t reset_shown, reset_done;
    uint8_t oct_role[2];               /* OCT- / OCT+ while held: 0 up, 2 down (the octave, or both: reserved) */
    uint8_t dirty;
    char msg[2][24];
    uint32_t msg_until;
} ui;

#if ZN_HUD
static struct {
    uint32_t peak, fps, frames, t0, saves;
    uint8_t show;                       /* over a scene: hidden at power-on, EDIT shows it */
    uint8_t remote;                     /* the panel over MIDI open (CC 119 at 126, USB): a test tool, never a sequencer */
    uint8_t report;                     /* the readout sent out over MIDI once a second (hud_report), not kept */
    uint8_t kbd_was;                    /* the keys' Chord before CC 115 changed it, + 1 (0: untouched): back when shut */
} hud;
#endif

static void say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
}
void ui_say(const char *a, const char *b) { say(a, b); }
int ui_dirty(void) { return ui.dirty != 0; }
static void mark_dirty(void) { ui.dirty = 1; }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void copy_str(char *d, const char *s, int max)
{
    int k = 0;
    while (s[k] && k < max) {
        d[k] = s[k];
        k++;
    }
    d[k] = 0;
}

/* ZEN-1's scenes (ambient mode): the renderer and the scenes, in this unit */
#include <stddef.h>
#include "../dsp/fastmath.h"
static void knob_set(int p, int v);
#include "render8.c"
#include "scene.h"
#include "../dsp/zen_patches.h"                 /* ZEN-1's own patch ids (ZN_SOFT_PAD ...) */
#include "conductor.c"
#include "scene_sea.c"                         /* NOEULIM's own (ZEN-1's three are not here) */
#include "scene_snow.c"
#include "scene_aurora.c"
#include "scene_rain.c"
#include "scene_willow.c"
#include "scene_bamboo.c"
static const scene_t *const SCENES[] = {&SCENE_SEA, &SCENE_SNOW, &SCENE_AURORA, &SCENE_RAIN, &SCENE_WILLOW,
                                         &SCENE_BAMBOO};
#define NSCENES ((int)(sizeof SCENES / sizeof SCENES[0]))

/* ------------------------------------------------------------- values --- */
static void knob_set(int p, int v)
{
    const fm_param_t *pi = fm_param_info(p);
    v = v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v;
    if (v == proj.par[p])
        return;
    proj.par[p] = (int16_t)v;
    fm_set(p, v);
    mark_dirty();
}

/* knob acceleration by speed: a slow turn is one step a detent, a quick one up to 6 */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (range <= 24 || !a || accel_off)
        return s;
    if (a > 1)
        dt /= a;
    m = dt < 15u ? 6u : dt < 30u ? 4u : dt < 60u ? 2u : 1u;
    return s * (int32_t)m;
}

/* a list (an instrument, a scale, a tuning, a bend target): turning past either end comes round to the other
 * ("rotate back to the start when they hit the last option"); a number stops at its ends */

/* ------------------------------------------------------------ buttons --- */

/* OCT- / OCT+: the octave of the next notes, a key held or not (the bend they were with a key held moved no voice:
 * the engine's bend is part 0's, the panel's keys play the Play part) */
static void oct_press(int which)                   /* which: 0 OCT-, 1 OCT+ (bend.h BEND_DOWN / BEND_UP) */
{
    if (ui.oct_role[!which]) {                     /* the other is held: reserved (update mode, main_fm1.c) */
        ui.oct_role[which] = 2;
        fm_bend(which, 1, 0);                      /* the engine lets its bend go */
        return;
    }
    ui.oct_role[which] = 2;
    knob_set(P_OCTAVE, proj.par[P_OCTAVE] + (which ? 1 : -1));
    {
        char t[12];
        fm_param_text(P_OCTAVE, proj.par[P_OCTAVE], t);
        say("Octave", t);
    }
}

static void oct_release(int which)
{
    ui.oct_role[which] = 0;
}

/* The three selectors move one step at a time, at most one every SEL_STEP_MS: on the FM-1 a single click of
 * PRESETS sometimes arrived as two counts and skipped an instrument (1.0.2). A person clicks a detented
 * encoder at well under 16 a second, so nothing deliberate is lost; a count inside the window is dropped. */
#define SEL_STEP_MS 60u
static int32_t sel_step(int role)
{
    static uint32_t next[NE];                      /* when the next step may be taken (0: at once) */
    int32_t e = plat_enc(role);
    uint32_t now = plat_ms();
    if (e == 0)
        return 0;
    if ((int32_t)(now - next[role]) < 0)
        return 0;
    next[role] = now + SEL_STEP_MS;
    return e > 0 ? 1 : -1;
}

/* MIDI in (USB and the TRS jack, each dropped with its port off; the jack's sent on with Thru: the global menu's MIDI
 * pages), chromatic, with its velocity. Channel 1 (and 7..16) plays the Play track; channels 2..6 (as made: Track Ch
 * and the four after it) the scene's tracks 1..5 (1 the high notes, 2 the drone, 3 the accent, 4 the low notes and swells; 5 MIDI in's
 * alone), each note its own voice held to its note-off (an outside sequencer plays the scene's own sounds). On a
 * track's channel CC 80 (General Purpose 5, a switch: gear whose CCs stop at 119, the Digitone II) or CC 122 (Local
 * Control) 0 leaves the track to MIDI, 127 gives it back to the scene (amb_track);
 * Program Change 0..6 picks its sound, any other the scene's own (amb_sound); CC 74, 73, 75 and 7 its touch (EDIT's
 * Bright, Attack, Decay and Level: 64 none; channel 1 the Play track's). Start and Continue, Stop: the scene's own music on, or held
 * (amb_transport) */
#define MIDI_NSLOT 16                              /* (FM_MIDI_VID ..: the parts' notes held at once) */
static uint16_t midi_slot[MIDI_NSLOT];             /* its port (TRS) << 11 | channel << 7 | note, + 1 (0: free) */
static uint8_t midi_rr;
static void amb_transport(int run);
static void amb_track(int t, int scene);
static void amb_sound(int t, uint32_t prog);
static int amb_ted_set(int t, int i, int v);
static void amb_midi_touch(void);
static void amb_cf_no(void);
#if ZN_HUD
static struct {
    project_t saved;
    uint32_t ping;
    uint8_t on, state, dirty, scene_save, stopped, mute, umute, upend, fxbyp;
} amb_auto;
static void amb_auto_cmd(int v);
static void amb_auto_end(void);
static void amb_auto_report(void);
static void amb_test_set(int v);
static void amb_remote_scene(int s);
static int amb_index(void);
static void amb_button(int b);
static void amb_key_tap(int k);
#endif
#define AMB_NTRACK 5                               /* the tracks (the scene's four, then Play) */
#define AMB_PLAY 4
static int amb_pch(void) { return proj.mplay ? proj.mplay : 1; }    /* the global menu's Play Ch, Track Ch (1..16) */
static int amb_tch(void) { return proj.mtrack ? proj.mtrack : 2; }
/* MIDI out (the global menu's MIDI Out page, proj.mout): what goes (Send), the same notes or a counter line (Line),
 * the longest a note out lasts (Max Len), and the one channel it goes on. Melody the High, the Accent and the keys;
 * All every track; Multi each track on its own channel, as MIDI in has them (Track Ch on, the keys on Play Ch: a
 * DAW's recording plays back into the same tracks). Counter: the High's line (the one track's, sent alone) answered
 * by the conductor's own instead (conductor.c cd_counter). Off: nothing (P_MIDI_OUT) */
enum { AMB_MS_OFF = 1, AMB_MS_MELODY, AMB_MS_HIGH, AMB_MS_ACCENT, AMB_MS_DRONE, AMB_MS_BASS, AMB_MS_KEYS, AMB_MS_ALL,
       AMB_MS_MULTI };
static const char *const AMB_MSEND_NAME[10] = {"", "Off", "Melody", "High", "Accent", "Drone", "Bass", "Keys", "All",
                                               "Multi"};
static const char *const AMB_MLEN_NAME[6] = {"0.5 s", "1 s", "2 s", "4 s", "8 s", "Full"};
static int amb_msend(void) { return proj.mout[0] >= AMB_MS_OFF && proj.mout[0] <= AMB_MS_MULTI ? proj.mout[0] : AMB_MS_MELODY; }
static void amb_midi_map(void)
{
    static const uint16_t MS[6] = {500, 1000, 2000, 4000, 8000, 0};
    static const int8_t ONE[10] = {0, 0, 0, 1, 3, 2, 4, FM_PLAY_PART, 0, 0};   /* (a Send of one track: its part) */
    int s = amb_msend(), ch = proj.mout[3] & 15, lim = MS[proj.mout[2] % 6u], p,
        lead = ONE[s] && s != AMB_MS_KEYS ? ONE[s] : s == AMB_MS_MELODY || s == AMB_MS_ALL || s == AMB_MS_MULTI;
    for (p = 1; p < FM_NPART; p++) {
        int c = -1, ctr;
        if (s == AMB_MS_MULTI)
            c = p == FM_PLAY_PART ? amb_pch() - 1 : p <= 5 ? amb_tch() - 2 + p : -1;
        else if (s == AMB_MS_MELODY ? p == 1 || p == 3 || p == FM_PLAY_PART : s == AMB_MS_ALL ? p <= 4 || p == FM_PLAY_PART
                                                                                              : p == ONE[s])
            c = ch;
        ctr = proj.mout[1] && p == lead && c >= 0;
        fm_part_midi(p, c, ctr ? FM_MO_NOCOPY : 0, lim);
        cd_counter_on(p, ctr);
    }
}
static void amb_mout_init(void)                    /* (an older project: MIDI Out as made, or off if it was) */
{
    if (!proj.mout[0]) {
        proj.mout[0] = proj.par[P_MIDI_OUT] ? AMB_MS_MELODY : AMB_MS_OFF;
        proj.mout[1] = 0;
        proj.mout[2] = 2;
        proj.mout[3] = 0;
    }
    if ((amb_msend() != AMB_MS_OFF) != (proj.par[P_MIDI_OUT] != 0))
        knob_set(P_MIDI_OUT, amb_msend() != AMB_MS_OFF);
}
static int8_t midi_last = -1;                      /* the part the last note in went to, -1 dropped (the host's tests) */
static uint8_t midi_thru;                          /* and the jack's sent on to USB (Thru), counted */
static void midi_notes_off_ch(int src, int ch)     /* MIDI in's held notes (src 1 USB, 2 the jack, 0 both; ch 0..15 or < 0 all) */
{
    int i;
    for (i = 0; i < MIDI_NSLOT; i++)
        if (midi_slot[i]) {
            uint32_t k = midi_slot[i] - 1u;
            if ((!src || (k >> 11) == (uint32_t)(src == 2)) && (ch < 0 || ((k >> 7) & 0x0Fu) == (uint32_t)ch)) {
                fm_voice_off(FM_MIDI_VID + i);
                midi_slot[i] = 0;
            }
        }
}
static int midi_has_play(void)                     /* any held MIDI note still on a Play channel */
{
    int i;
    for (i = 0; i < MIDI_NSLOT; i++)
        if (midi_slot[i]) {
            uint32_t c = ((midi_slot[i] - 1u) >> 7) & 0x0Fu;
            if (c + 1u - (uint32_t)amb_tch() > 4u)
                return 1;
        }
    return 0;
}
static void midi_notes_off(int src)                /* every note MIDI in holds (src 1 USB's, 2 the jack's, 0 both),
                                                    * let go (a port turned off: its offs would be dropped) */
{
    midi_notes_off_ch(src, -1);
    if (!src || !midi_has_play())
        fm_play_bend(0.0f);                        /* (and its wheel: back at the center nothing would say so) */
}
static void midi_part_note(int src, uint32_t ch, uint32_t part, uint32_t n, uint32_t v)   /* (ch: as it came, 0..15) */
{
    int i, s = -1;
    uint16_t key = (uint16_t)(((uint32_t)(src == 2) << 11 | ch << 7 | n) + 1u);   /* (the same note from USB and the
                                                    * jack: two voices, each let go by its own off) */
    for (i = 0; i < MIDI_NSLOT; i++)
        if (midi_slot[i] == key)
            s = i;
    if (!v) {                                      /* its note-off */
        if (s >= 0) {
            fm_voice_off(FM_MIDI_VID + s);
            midi_slot[s] = 0;
        }
        return;
    }
    for (i = 0; s < 0 && i < MIDI_NSLOT; i++)
        if (!midi_slot[i])
            s = i;
    if (s < 0)
        s = midi_rr++ % MIDI_NSLOT;                /* (all held: one restarts, round) */
    midi_slot[s] = key;
    midi_last = (int8_t)(part ? part : FM_PLAY_PART);
    if (part)
        fm_voice(FM_MIDI_VID + s, (int)part, 100.0f * ((float)n - 69.0f), (int)v, 64, 0);
    else                                           /* (the Play track's: its Scale, the scene's notes) */
        fm_voice(FM_MIDI_VID + s, FM_PLAY_PART,
                 proj.play[FM_TR_SCALE] ? cd_snap(100.0f * ((float)n - 69.0f)) : 100.0f * ((float)n - 69.0f), (int)v, 64, 0);
}
static void midi_in(void)
{
    uint32_t pkt;
    int src, wheel = -1;                           /* (the wheel's last of them: it can fill the engine's queue) */
    while ((src = plat_midi_in(&pkt)) != 0) {
        uint32_t b = (pkt >> 8) & 0xFFu, st = b & 0xF0u, ch = b & 0x0Fu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        uint32_t t = ch + 1u - (uint32_t)amb_tch(), f = proj.midiflags;   /* t: the track (0..4 + 1), else Play's (0) */
        t = t <= 4u ? t + 1u : 0u;
        if (f & (src == 2 ? MF_TRS_OFF : MF_USB_OFF)) {   /* (its port off: dropped, all of it) */
            midi_last = -1;
            continue;
        }
        if (src == 2 && (f & MF_THRU) && proj.par[P_MIDI_OUT]) {   /* (the jack's, on to USB as it came) */
            plat_midi_thru(pkt);
            midi_thru++;
        }
#if ZN_HUD
        if (b == 0xBFu && n == 113u && hud.remote && src != 2) {
            amb_auto_cmd((int)v);
            continue;
        }
        if (b == 0xBFu && n == 119u && v == 124u && src != 2) {
            amb_auto_report();                    /* read-only capability / profile acknowledgement */
            continue;
        }
        if (amb_auto.on && !(b == 0xBFu && src != 2 && (n == 119u || n == 116u))) {
            if (b == 0xFCu) {
                amb_auto_end();
                amb_transport(0);
            }
            continue;                            /* trial input cannot change persistent settings */
        }
        if (b == 0xBFu && n == 119u) {               /* (testing builds: the readout over MIDI on or off, and its peaks
                                                    * cleared, as SAVE + SEQ; 126 and 125 the panel open and shut) */
            if (v == 125u || v == 126u) {
                if (hud.kbd_was) {                 /* (the Chord a --ui test changed: back as it was) */
                    proj.kbd[2] = (uint8_t)(hud.kbd_was - 1u);
                    hud.kbd_was = 0;
                }
                if (v == 125u)
                    amb_auto_end();
                hud.remote = (uint8_t)(v == 126u && src != 2);
                continue;
            }
            hud.report = (uint8_t)(v >= 64u);
            hud.peak = 0;
            plat_cpu_max_reset();
            continue;
        }
        if (b == 0xBFu && n >= 114u && n <= 117u && hud.remote && src != 2) {   /* (testing builds: the panel from a computer,
                                                      * tools/fm1_loadtest.py --ui: a button tapped, a key tapped, the
                                                      * keys' Chord, not saved) */
            amb_cf_no();                           /* (a reset asking: never answered from a computer) */
            if (n == 117u && v < NB)
                amb_button((int)v);
            else if (n == 116u && v < NKEYS)
                amb_key_tap((int)v);
            else if (n == 115u) {
                if (!hud.kbd_was)
                    hud.kbd_was = (uint8_t)(proj.kbd[2] + 1u);
                proj.kbd[2] = (uint8_t)(v % 6u);
            }
            else
                amb_remote_scene((int)v);          /* (114: scene v) */
            continue;
        }
        if (b == 0xBFu && n == 118u && hud.remote && src != 2) {               /* (testing builds: the settings to measure with, amb_test_set) */
            amb_cf_no();
            amb_test_set((int)v);
            continue;
        }
#endif
        if (b == 0xF8u) {
            if (!(f & MF_NO_TRANSPORT))
                cd_clock_from(0, src);             /* (Pattern Mute's bar: locked to Start's port) */
        } else if (b == 0xFAu || b == 0xFBu || b == 0xFCu) {
            if (!(f & MF_NO_TRANSPORT)) {
                cd_clock_from(b == 0xFAu ? 1 : b == 0xFBu ? 2 : -1, src);
                amb_transport(b != 0xFCu);
            }
        } else if (st == 0x90u || st == 0x80u)
            midi_part_note(src, ch, t, n, st == 0x90u ? v : 0u);
        else if (st == 0xB0u && (n == 123u || n == 120u)) {   /* (always, whatever CC says: that port and channel's notes) */
            midi_notes_off_ch(src, (int)ch);       /* MIDI in's notes on this port and channel (a sequencer's stop or loop
                                                    * sends it): the scene's own music is MIDI Stop's to hold */
            if (!t && !midi_has_play()) {
                fm_play_bend(0.0f);
                wheel = -1;
            }
        } else if (st == 0xE0u) {                  /* (the Play track's channels, under Receive's CC) */
            if (!t && !(f & MF_NO_CC))
                wheel = (int)((v & 0x7Fu) << 7 | n);
        } else if (st == 0xC0u && !(f & MF_NO_PROGRAM)) {
            amb_cf_no();                           /* (a sequencer's change: a reset asking is off) */
            amb_sound((int)t, n);
        } else if (st != 0xB0u || (f & MF_NO_CC))
            continue;
        else if ((n == 80u || n == 122u) && t >= 1u && t <= 4u) {
            amb_cf_no();
            amb_track((int)t, v >= 64u);
        } else if ((n == 74u || n == 73u || n == 75u || n == 7u) && t <= 4u) {
            amb_cf_no();
            if (amb_ted_set(t ? (int)t - 1 : AMB_PLAY, n == 74u ? FM_ED_BRIGHT : n == 73u ? FM_ED_ATTACK
                                                  : n == 75u ? FM_ED_DECAY : FM_ED_LEVEL,
                        (int)(v * 15u / 128u) - 7))   /* (the track's touch, EDIT's: Play's on the other channels) */
                amb_midi_touch();                  /* (a sequencer's change: saved once it is quiet, as a knob's) */
        }
    }
    if (wheel >= 0)
        fm_play_bend((float)(wheel - 8192) * (200.0f / 8192.0f));   /* (two semitones each way, as a keyboard's first) */
}

#define HOME_HOLD_MS 600u
static int held_long(int b, uint32_t at)           /* button b, pressed at `at`, held long enough: once per press */
{
    if ((ui.btn >> b & 1u) && !(ui.btn_used >> b & 1u) && plat_ms() - at > HOME_HOLD_MS) {
        ui.btn_used |= 1u << b;
        return 1;
    }
    return 0;
}
static int home_held(void) { return held_long(B_HOME, ui.home_t); }   /* (the scene alone) */
static int play_held(void) { return held_long(B_PLAY, ui.play_t); }   /* (a new picture) */
static void save_hold(void);

/* ------------------------------------------------------------- screen --- */
static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

#if ZN_HUD
/* the load readout (dev builds), across the header:
 *   CPU now/peak   the audio render's share of its budget, smoothed over ~90 ms, and the peak of that
 *   MX             the slowest single render (5.8 ms of audio), unsmoothed: a short spike shows here
 *   X              xruns since boot     V voices sounding     S saves to flash     F screen frames a second
 * SAVE held with SEQ clears the peaks (amb_tool). */

/* the readout over MIDI (testing builds: tools/fm1_loadtest.py), asked for with CC 119 127 on channel 16 (0 stops it):
 * once a second, channel 16, CC 20 CPU now, 21 its peak, 22 MX, 23 and 24 the xruns (high and low 7 bits), 25 the
 * voices, 26 the frames a second, 27 the saves, and the slowest render's parts: 28 its commands, 29 its voices, 30 the
 * rest (effects, beds), % of the budget, 31 the voices then (each value at most 127) */
static void hud_cc(uint32_t cc, uint32_t v)
{
    plat_midi_thru(0x0Bu | 0xBFu << 8 | cc << 16 | (v > 127u ? 127u : v) << 24);   /* (the main loop's: queued safely) */
}
static void hud_report(void)
{
    uint32_t x = plat_xruns() > 16383u ? 16383u : plat_xruns();
    hud_cc(19, (uint32_t)amb_index());             /* (the scene: fm1_loadtest.py --scenes) */
    hud_cc(20, plat_cpu_pct());
    hud_cc(21, hud.peak);
    hud_cc(22, plat_cpu_max());
    hud_cc(23, x >> 7);
    hud_cc(24, x & 127u);
    hud_cc(25, fm_nvoices);
    hud_cc(26, hud.fps);
    hud_cc(28, plat_prof(0));
    hud_cc(29, plat_prof(1));
    hud_cc(30, plat_prof(2));
    hud_cc(31, plat_prof(3));
    hud_cc(27, hud.saves);                         /* (the second's last: fm1_loadtest.py takes the row on it) */
}

static void hud_tick(void)
{
    uint32_t c = plat_cpu_pct(), now = plat_ms();
    if (c > hud.peak)
        hud.peak = c;
    hud.frames++;
    if (now - hud.t0 >= 1000u) {
        hud.fps = hud.frames * 1000u / (now - hud.t0);
        hud.frames = 0;
        hud.t0 = now;
        if (hud.report)
            hud_report();
    }
}

static int32_t hud_num(char *b, int32_t k, const char *tag, uint32_t v)
{
    while (*tag)
        b[k++] = *tag++;
    itoa_u(v, b + k);
    while (b[k])
        k++;
    b[k++] = ' ';
    b[k] = 0;
    return k;
}

static void hud_line(char *b)
{
    int32_t k = 0;
    k = hud_num(b, k, "CPU ", plat_cpu_pct());
    b[k - 1] = '/';
    k = hud_num(b, k, "", hud.peak);
    k = hud_num(b, k, "MX ", plat_cpu_max());
    k = hud_num(b, k, "X ", plat_xruns());
    k = hud_num(b, k, "V ", fm_nvoices);
    k = hud_num(b, k, "S ", hud.saves);
    hud_num(b, k, "F ", hud.fps);
}

#endif

/* ------------------------------------------------------------ ambient --- */
/* Ambient mode: a scene fills the screen (render8.c) and plays itself. The keys and knobs are the scene's
 *: PRESETS picks the scene (the one the next power-on starts in: saved 3 s after; never the load test),
 * SELECT turns Activity and ALGORITHM the Mood from any page (the key and scale come with the mood), FX the next
 * page of four knobs and SEL the one before, GLO the global menu (the keys' lights too), ENV and
 * SEQ the answer (cd_answer), PLAY plays or stops the music (it starts stopped: amb_transport; held, a new picture), SAVE saves (held 3 s: asks to reset, amb_cf_open), HOME held the scene alone. Only the buttons with a use glow dim (amb_leds). OCT- + OCT+ held 5 s is update
 * mode, as everywhere (main_fm1.c). A scene's knobs are kept in the project (proj.knob), so they are as they were
 * left, after a reboot too.
 *
 * The picture (a scene's tree) is grown from a seed: a new one each time the scene starts, PLAY grows another
 * now (through a fade to dark), and the scene asks for one each night. (no keeping one: REC has
 * no use here.)
 *
 * Saving: a save goes to the journal (project.c: page programs, no pause) while it has room; only when it is full
 * does a save erase a sector, which stops everything (the audio and the key lights' scan, with the interrupts)
 * for up to a second, and a scene is never silent: then the breath below. On the FM-1 an autosave 6 s after each change made a pause every time
 * the player switched the Water knob back and forth. So in ambient mode a save comes at most once, 90 s
 * after the last change (or at once for SAVE and REC), and it is a breath: the sound fades out (0.7 s), the
 * flash is written in the silence, and the sound fades back in (0.9 s). The lights still blink off while it
 * writes: nothing can scan them then. */
#define AMB_FADE_MS 450u
#define AMB_AUTOSAVE_MS 90000u                  /* a save that will erase a sector (the journal is full) */
#define AMB_AUTOSAVE_QUICK_MS 20000u           /* a journal save (no pause): soon after the last change */
#define AMB_STOP_SAVE_MS 10000u                /* stopped, a save that erases: this long after the last input (PLAY
                                                * too; the tails gone) */
#define AMB_SCENE_SAVE_MS 3000u                /* a new scene: saved this long after the last turn (journal only) */
#define AMB_PRESET_MS 500u                     /* PRESETS: the scene shown is switched to this long after the last click */
#define AMB_PRESET_QUIET_MS 400u               /* and PRESETS rests this long after a scene has loaded */
#define AMB_SAVE_OUT_MS 700u
#define AMB_SAVE_IN_MS 900u
#define AMB_SAVE_RETRY_MS 600000u               /* an autosave that failed (the flash took no write): again after this */
#define AMB_SAVE_TRIES 3u                       /* .. and after this many in a row none until the next power-on (SAVE
                                                 * still tries): no breath again and again on a flash that cannot write */
static struct {
    const scene_t *sc;
    uint32_t last_ms, t_sec, frames, draw_us, blit_us, d10, b10;
#if ZN_HUD
    uint32_t step_us, s10;                     /* the step, ms a frame x10 */
    uint32_t sent_px, sent_pct;                /* the screen sent a frame (render8.c r8_sent), % */
#endif
    int8_t touched;
    uint32_t touch_until;
    uint32_t seed, regrows;
    int8_t fade_dir;                    /* -1 to dark (then a new picture), +1 back, 0 still */
    uint32_t save_at, act_t;            /* a save asked for (non-zero), the last input */
    uint8_t save_say, save_phase, save_again; /* the breath: 1 fading out, 3 writing, 2 fading back in; save_again: re-save after fade-in */
    uint8_t save_fails;                 /* saves failed in a row (AMB_SAVE_TRIES) */
    uint32_t save_retry;                /* .. the next autosave not before this */
    uint8_t jw, jw_say;                 /* a journal save under way, a piece a frame; SAVED when done */
    uint32_t welcome_until;             /* a first start (or a reset): the welcome card till then, or a touch */
    int8_t reset_m;                     /* the Mood knob on "Reset" this mood (or -1) */
    uint8_t cf, cf_sc, cf_mood;         /* a reset asking (amb_cf_open: 1 everything, 2 the mood cf_m, 3 the track
                                         * cf_m's sound edits), its scene and mood */
    int8_t cf_m;
    uint32_t cf_at;                     /* .. since */
    float save_lvl;                     /* 1 .. 0 .. 1 */
    uint8_t stopped;                    /* the scene's own music held (cd_hold): at power-on and on MIDI's Stop, till
                                         * Start, Continue or PLAY */
    uint8_t load;                       /* the audio's load as the bar shows it, %: once a second */
    uint8_t page;                       /* the knobs' page: 0 the scene's, 1 Mix, 2 Nature, 3 Music, 4 Key */
    uint8_t edit, etrack;               /* the track mode (EDIT: amb_tr), its track shown (0..3 the scene's, 4 Play) */
    uint8_t tpage;                      /* its page shown */
    uint8_t fxm, fxpage;                /* the FX mode (LFO): the effects on the card (amb_fx), the page shown */
    uint8_t menu, mpage;                /* the global menu (GLO: amb_menu), the whole screen; its page shown */
    uint8_t mix, mxpage;                /* the mixer (ENV), the whole screen; its page */
    int8_t mxt;                         /* the track last turned by hand in it since it opened (EDIT opens that one), -1 none */
    uint32_t an_t;                      /* the cards' slide (amb_anim): when it began */
    int8_t an_dir;                      /* .. from the right (1), the left (-1) */
    uint8_t bjump;                      /* a new page: the bars where they are, not sliding from the last page's */
    int16_t pl_x, pl_w, pl_y, pt_x, pt_w, pt_y;   /* the lit tab: as shown, as it should be (amb_ui_tick) */
    int16_t bd[AMB_NTRACK], bt[AMB_NTRACK];       /* the bars, 0..1000: as shown, as they should be */
    uint8_t scene_save;                 /* the scene was changed: saved soon (it is the one the next power-on starts) */
    int8_t pre_to;                      /* PRESETS: the scene chosen, not yet switched to (-1: none) */
    uint32_t pre_at, pre_quiet;         /* its last click; PRESETS ignored until (a scene just loaded) */
    int16_t kv[SC_NKNOB];               /* the scene's knobs (written back to the project after each turn) */
    uint32_t defer_at;                  /* "Not saved yet" said for the input at this time (the journal full,
                                         * playing: amb_save_tick) */
    uint8_t demo, demo_wait;            /* the demo (HOME held + PLAY: amb_demo_set), never saved; demo_wait: deferred until quiet-save write ends */
    uint8_t fxbyp;                      /* the effects' bypass (ARP held + the first five black keys: AMB_BYP_*), as the
                                         * mutes: every scene, never saved, the settings kept */
    uint32_t demo_el;                   /* ms played in this mood of it (the transport stopped: not counted) */
    uint8_t demo_mood[PROJ_NSLOT];      /* the scenes' moods before it, back when it ends */
    int8_t rv_from;                     /* the reverb's kind before the last turn of Type (-1 none), since */
    uint32_t rv_at;
} amb;
#define AMB_RV_SHOW_MS 600u                 /* (the engine's pass: ~60 ms down, ~0.4 s up) */

static int amb_index(void) { return proj.scene % NSCENES; }
#if ZN_HUD
static void amb_remote_scene(int s)                /* (testing builds: scene s, as PRESETS turns to it, first screen only) */
{
    if (s < NSCENES) {
        amb.pre_to = (int8_t)s;
        amb.pre_at = plat_ms() - AMB_PRESET_MS;
    }
}
#endif
static int amb_slot(void) { return SCENES[amb_index()]->slot % PROJ_NSLOT; }   /* the scene's own place in the project */

/* a scene's panel lights (no flash on the keys): the buttons with a use dim (FX, SEL, GLO, PLAY, SAVE, HOME, EDIT,
 * LFO, OCT- and OCT+; GLO bright while the global menu is open, PLAY while stopped, EDIT while editing, LFO in the FX
 * mode), the rest dark (ENV bright with the mixer open, SEQ with the answer on). The keys as the global menu's Lights (proj.leds) has them: Full all of
 * them dim (every white key sounds right in the scene's scale; each scene gives the black keys a use), Off none, Auto
 * the key of each note MIDI in holds, bright (the lowest key F3, an octave up or down into the 27); All the notes
 * sounding now, every track's (fm_notes_now), or High .. Play one track's */
enum { AMB_LEDS_OFF, AMB_LEDS_FULL, AMB_LEDS_AUTO, AMB_LEDS_ALL, AMB_LEDS_TRACK };   /* (proj.leds: as saved before, On
                                                                       * now Full; AMB_LEDS_TRACK + 0..4 the tracks) */
static int amb_led_key(uint32_t n)
{
    int k = (int)n - 53;
    while (k < 0)
        k += 12;
    while (k >= NKEYS)
        k -= 12;
    return k;
}
static int amb_mute_mode(void);
/* the bypass's five, the first five black keys with ARP held: the reverb (nothing new in, its tail rings out), the
 * delay (its echoes ring out), the chorus, the tape; the fifth turns the freeze the other way */
enum { AMB_BYP_REV, AMB_BYP_DLY, AMB_BYP_CHO, AMB_BYP_TAPE, AMB_BYP_FRZ, AMB_NBYP };
static int amb_byp_lit(int k);
static int amb_tpart(int t);
static int amb_leds(void)
{
    uint32_t b = 0, k = 0, db, dk = 0, i;
    if (!amb.sc)
        return 0;
    db = (1u << B_FX) | (1u << B_SEL) | (1u << B_GLO) | (1u << B_PLAY) | (1u << B_SAVE) | (1u << B_HOME) |
         (1u << B_EDIT) | (1u << B_LFO) | (1u << B_SEQ) | (1u << B_ENV) | (1u << B_OCTDN) | (1u << B_OCTUP) | (1u << B_ARP) | (1u << B_REC);
    if (amb.edit)
        b |= 1u << B_EDIT;                         /* (the tracks' touch on the card: bright) */
    if (amb.fxm)
        b |= 1u << B_LFO;                          /* (the effects on the card: bright) */
    if (amb.mix)
        b |= 1u << B_ENV;                          /* (the mixer open: bright) */
    if (proj.play[FM_TR_NOTES])
        b |= 1u << B_SEQ;                          /* (the answer on: bright) */
    if (proj.leds == AMB_LEDS_FULL) {
        for (i = 0; i < FM_NWHITE; i++)
            dk |= 1u << WHITE_K[i];
        for (i = 0; i < FM_NBLACK; i++)
            dk |= 1u << BLACK_K[i];
    } else if (proj.leds == AMB_LEDS_AUTO) {
        for (i = 0; i < MIDI_NSLOT; i++)
            if (midi_slot[i])
                k |= 1u << amb_led_key((midi_slot[i] - 1u) & 127u);
    } else if (proj.leds >= AMB_LEDS_ALL) {
        uint32_t n[4];
        fm_notes_now(proj.leds == AMB_LEDS_ALL ? -1 : amb_tpart((int)proj.leds - AMB_LEDS_TRACK), n);
        for (i = 0; i < 128u; i++)
            if (n[i >> 5] >> (i & 31u) & 1u)
                k |= 1u << amb_led_key(i);
    }
    if (amb.menu)
        b |= 1u << B_GLO;                          /* (the global menu open: bright) */
    if (amb.stopped)
        b |= 1u << B_PLAY;
    if (cd_umute)
        b |= 1u << B_ARP;                          /* (a track muted: bright; one waiting for its bar: REC) */
    if (cd_upend)
        b |= 1u << B_REC;
    if (amb_mute_mode())                           /* (ARP or REC held: the five keys, bright the tracks playing) */
        for (dk = k = 0, i = 0; i < AMB_NTRACK; i++)
            *(cd_umute >> amb_tpart((int)i) & 1u ? &dk : &k) |= 1u << WHITE_K[i];
    if (amb_mute_mode() == 1)                      /* (ARP: the five black keys, bright the effects on) */
        for (i = 0; i < AMB_NBYP; i++)
            *(amb_byp_lit((int)i) ? &k : &dk) |= 1u << BLACK_K[i];
    plat_leds_dim(db & ~b, dk & ~k);
    plat_leds(b, k);
    return 1;
}

static uint32_t amb_new_seed(void)
{
    uint32_t s = (plat_ms() ^ amb.seed ^ 0x6B6F6D6Fu) * 2654435761u + amb.regrows;
#ifndef OM_HOST
    s ^= plat_us() * 2246822519u;      /* booting straight into a scene, the FM-1 gets here at the same ms every time
                                        * (the same tree each power-on): its microseconds differ (the host stays
                                        * repeatable for the tests) */
#endif
    return s;
}

/* every mood keeps the player's tweaks (Custom gone): a scene's knobs are its mood's, as
 * it was made (scene_t.mood_kv) until a knob of it is turned, then as the player left them (proj.mk, a bit in
 * proj.tweak), across power-offs. A tweaked mood's name has a dot; the first tweak says so; on the Mood knob, a
 * tweaked mood is followed by "Reset" it: EDIT there asks, and a new EDIT makes it as made again (amb_cf_open) */
static int amb_mood(void) { return amb.sc && amb.kv[0] >= 0 && amb.kv[0] < amb.sc->nmood ? amb.kv[0] : 0; }
static int amb_tweaked(int m) { return (proj.tweak[amb_slot()] >> m & 1u) != 0; }
static void amb_kv_store(void)                     /* the scene's mood, and its tweaks if any, into the project */
{
    int i = amb_slot(), m = amb_mood(), j;
    proj.mood[i] = (uint8_t)m;
    if (amb_tweaked(m))
        for (j = 0; j < 16; j++)
            proj.mk[i][m][j] = (uint8_t)(amb.kv[j] < 0 ? 0 : amb.kv[j] > 255 ? 255 : amb.kv[j]);
}
static void amb_mood_kv(int m, int16_t *kv)        /* mood m's knobs: the player's, or as made */
{
    int i = amb_slot(), j;
    amb.sc->mood_kv(m, kv);                        /* (all 20: the unused ones too) */
    if (amb_tweaked(m))
        for (j = 1; j < 16; j++)
            kv[j] = (int16_t)proj.mk[i][m][j];
    kv[0] = (int16_t)m;
}
static void amb_mood_set(int m)                    /* to mood m: its knobs, every one to the sound (not saved) */
{
    int16_t kv[SC_NKNOB];
    int j;
    amb_mood_kv(m, kv);
    for (j = 0; j < SC_NKNOB; j++)
        if (j != 3)                                /* (Space: the reverb, the instrument's own: not a mood's) */
            amb.kv[j] = kv[j];
    amb.sc->knob(0, 0);
    amb_kv_store();
}
static void amb_mood_go(int m)                     /* .. the player's: saved */
{
    amb_mood_set(m);
    mark_dirty();
}
static int amb_full(void) { return amb.edit || amb.menu || amb.fxm || amb.mix; }   /* a whole screen open */
/* the mutes: ARP held (Track Mute) or REC held (Pattern Mute) on the first screen, the first five white keys the five tracks */
static int amb_mute_mode(void)
{
    uint32_t b = plat_buttons();
    return amb_full() ? 0 : b >> B_ARP & 1u ? 1 : b >> B_REC & 1u ? 2 : 0;
}
/* the Mood knob: each mood; a tweaked one is followed by its Reset, only while the scene's page shows the Mood (not on
 * another page, a whole screen or with the scene alone) and only turning on from that mood itself (from the next mood
 * back: the mood). On Reset, EDIT asks (amb_cf_open); waiting there or SAVE does nothing */
static int amb_card(void);
static int amb_mood_shown(void) { return amb_card() && amb.page == 0; }   /* (a turn puts the welcome card away) */
static void amb_mood_turn(int32_t e)
{
    int m = amb_mood(), r = amb.reset_m == m, d = e > 0 ? 1 : -1, n = amb.sc->nmood;
    for (; e; e -= d)
        if (d > 0 && !r && amb_tweaked(m) && amb_mood_shown())
            r = 1;
        else if (d < 0 && r)
            r = 0;
        else {
            m = (m + d + n) % n;
            r = 0;
        }
    if (m != amb_mood())
        amb_mood_go(m);
    amb.reset_m = (int8_t)(r ? m : -1);
    if (r)
        say("EDIT", "reset mood");
}
/* a reset asks first (amb.cf: 1 everything, SAVE held 3 s; 2 the mood on "Reset", EDIT): shown at the foot of whatever
 * screen is open, the scene alone too (amb_cf_draw), nothing changed yet. Only a new short EDIT with SAVE let go is its
 * yes, and not while a save is under way (nothing waits for it: EDIT again after). Any other button is a no (PLAY then
 * its own), as are 10 s, its scene or mood changing under it (the demo's turn), and a sequencer's CC or Program Change
 * (then taken). The knobs are read and let go; the keys and MIDI's notes, clock and Stop go on. In RAM only */
#define AMB_CF_MS 10000u
static void amb_demo_set(int on);
static void reset_all(void);
static void amb_tr_restore(int t);
static void amb_cf_open(int kind, int m)
{
    amb.cf = (uint8_t)kind;
    amb.cf_m = (int8_t)m;
    amb.cf_sc = (uint8_t)amb_index();
    amb.cf_mood = (uint8_t)amb_mood();
    amb.cf_at = plat_ms();
    amb.pre_to = -1;                               /* (no scene waiting to be switched to under it) */
    ui.msg_until = 0;                              /* (the bar's countdown or hint: said, the question is at the foot) */
    ui.btn_used |= ui.btn;                         /* (the buttons down now: not its yes, nor their own) */
    ui.btn_cf |= ui.btn;
}
static void amb_cf_no(void)
{
    if (amb.cf)
        say("Reset", "canceled");
    amb.cf = 0;
}
static void amb_cf_tick(void)                      /* (before the frame's input: a yes never meets another target) */
{
    if (amb.cf && (plat_ms() - amb.cf_at >= AMB_CF_MS || amb_index() != amb.cf_sc || amb_mood() != amb.cf_mood))
        amb_cf_no();
    if (amb.reset_m >= 0 && !amb.cf && (!amb_mood_shown() || amb.reset_m != amb_mood()))
        amb.reset_m = -1;                          /* (the Mood not shown any more: no Reset waiting unseen) */
}
static void amb_cf_yes(void)
{
#if ZN_HUD
    if (amb_auto.on)
        return;
#endif
    int kind = amb.cf, m = amb.cf_m;
    if (amb.jw || amb.save_at) {                   /* (a save's pieces or its breath: one flash write at a time) */
        say("Saving", "wait");
        return;
    }
    amb.cf = 0;
    if (kind == 3) {                               /* (a track's sound as made: amb_tr_restore) */
        amb_tr_restore(m);
        return;
    }
    amb_demo_set(0);                               /* (the demo's kept moods back first: none over the reset later) */
    if (kind == 1) {
        reset_all();
        return;
    }
    amb.reset_m = -1;
    proj.tweak[amb_slot()] &= (uint8_t)~(1u << m);
    amb_mood_go(m);
    say(amb.sc->mood_name(m), "as made");
    amb.touched = 0;
    amb.touch_until = plat_ms() + 3000u;
}
/* the Key page (knobs 16..19): one setting for every mood and scene, each as the mood has it at first (Mood,
 * Moving, Slow): Key a fixed key (C..B), Scale one of the three, Chord held on the home chord, Drift the
 * key's own moves in Natural (off, every third dawn, every dawn). Kept in the project (proj.key ..) */
static uint8_t *const AMB_KEYP[4] = {&proj.key, &proj.scale, &proj.chord, &proj.drift};
static const uint8_t AMB_KEYN[4] = {13, 17, 2, 3}, AMB_KEYO[4] = {0, 13, 30, 32};
static const char *const AMB_KEYS[] = {"Mood", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B",
                                       "Mood", "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolyd",
                                       "Locrian", "Penta Maj", "Penta Min", "Pyeongjo", "Harmonic", "Melodic",
                                       "Overtone", "Just", "Slendro", "Pelog",
                                       "Moving", "Held", "Off", "Slow", "Often",
                                       "Key", "Scale", "Harmony", "Modulate"};
#define AMB_KEYNAME 35                               /* (the Key page's knob names in AMB_KEYS) */
/* the scales in the order players look for them (major, minor, the modes, the pentatonics, the rest, then the four
 * off equal temperament), each kept as it always was (proj.scale: conductor.c cd_scale_of): Bright the major
 * pentatonic, Gyemyeon's steps the minor */
static const uint8_t AMB_SCALE_AT[17] = {0, 4, 9, 5, 6, 7, 8, 10, 2, 3, 1, 11, 12, 13, 14, 15, 16};
/* the mixer's Sound page: tracks 1..4's sounds (1 the high notes, 2 the drone, 3 the accent, 4 the low notes
 * and swells), each scene its own (proj.tsound); 0 the scene's own (track 1's: Tone), else one of the thirty-four built
 * in: seven FM patches, then the other engines' twenty (fumi.h FM_ES_*: eng.c). Program Change on a track's channel
 * sets the same (amb_sound), and the track mode's Sound (amb_tr). A sound's whole name has its engine first ("Modal
 * Wood": amb_sound_full, the track mode's title and the messages); the knobs' narrow cells show the rest */
#define AMB_NSOUND 46
#define AMB_NPC 34                              /* Program Change 0..33: the first thirty-four, as ever (34..127 the
                                                * scene's own); the ones after are the knobs' alone */
static const uint8_t AMB_SOUND_SLOT[AMB_NSOUND - 1] = {
    FM_P_HARP, ZN_SOFT_PAD, ZN_SOFT_SWELL, ZN_DEEP_PAD, ZN_DROP, ZN_MALLET, ZN_BELL, FM_ENG_SLOT + FM_ES_WOOD,
    FM_ENG_SLOT + FM_ES_STONE, FM_ENG_SLOT + FM_ES_GLASS, FM_ENG_SLOT + FM_ES_METAL, FM_ENG_SLOT + FM_ES_WIND,
    FM_ENG_SLOT + FM_ES_CHOIR, FM_ENG_SLOT + FM_ES_ANALOG, FM_ENG_SLOT + FM_ES_GAYAGEUM, FM_ENG_SLOT + FM_ES_ZITHER,
    FM_ENG_SLOT + FM_ES_BOWL, FM_ENG_SLOT + FM_ES_FLUTE, FM_ENG_SLOT + FM_ES_HUM, FM_ENG_SLOT + FM_ES_STRINGS,
    FM_ENG_SLOT + FM_ES_GLOW, FM_ENG_SLOT + FM_ES_TRI, FM_ENG_SLOT + FM_ES_SINE, FM_ENG_SLOT + FM_ES_TRIPAD,
    FM_ENG_SLOT + FM_ES_SINEPAD, FM_ENG_SLOT + FM_ES_HOLLOW, FM_ENG_SLOT + FM_ES_SINESWELL, ZN_CHIME, ZN_ORGAN,
    FM_ENG_SLOT + FM_ES_GEOMUN, FM_ENG_SLOT + FM_ES_REED, FM_ENG_SLOT + FM_ES_HALO, FM_ENG_SLOT + FM_ES_VEIL,
    FM_ENG_SLOT + FM_ES_GLINT, ZN_TINE, FM_ENG_SLOT + FM_ES_SOFTBASS,
    ZN_DAMJONG, ZN_INK, FM_ENG_SLOT + FM_ES_FOAM, FM_ENG_SLOT + FM_ES_DRIFT, FM_ENG_SLOT + FM_ES_DRIP,
    FM_ENG_SLOT + FM_ES_PIRI, FM_ENG_SLOT + FM_ES_UNDER, FM_ENG_SLOT + FM_ES_MUTE, FM_ENG_SLOT + FM_ES_TUBE};
static const char *const AMB_SOUND_VAL[AMB_NSOUND] = {"Scene", "Harp", "Soft Pad", "Soft Swell", "Deep Pad", "Drop",
                                                     "Mallet", "Bell", "Wood", "Stone", "Glass", "Metal", "Wind",
                                                     "Choir", "Pad", "Gaya", "Zither", "Bowl", "Flute", "Hum",
                                                     "Strings", "Glow", "Tri", "Sine", "Tri Pad", "Sine Pad",
                                                     "Hollow", "Sine Swell", "Chime", "Organ", "Komun", "Reed", "Halo", "Veil", "Glint",
                                                     "Tine", "Soft Bass",
                                                     "Dam Jong", "Ink", "Foam", "Drift", "Drip", "Piri", "Under", "Mute", "Tube"};   /* (the Warm Tine: its column's width) */
static const char *const AMB_ENG_NAME[FM_NENG] = {"FM", "Modal", "Noise", "Formant", "Analog", "String", "Phase"};   /* (fumi.h FM_ENG_*) */
/* the tracks: the scene's four (parts 1..4, each scene its own) and the Play track (the panel's keys and MIDI channel
 * 1: fumi.h FM_PLAY_PART, following part 1's sound, level and release; every scene's) */
static const char *const AMB_TRACK_NAME[AMB_NTRACK] = {"High", "Drone", "Accent", "Bass", "Play"};
/* each track's knob turns through its kind (High and Accent struck, Drone and Low held), after the scene's own, and
 * passes over a sound another track plays now (fm_part_patch_set); the Play track through all; Program Change picks
 * any of the thirty-four */
static const uint8_t AMB_TLIST[4][23] = {
    {0, 1, 5, 6, 7, 28, 35, 38, 8, 9, 10, 11, 15, 16, 30, 44, 34, 22, 23, 26, 27},
    {0, 2, 3, 4, 29, 37, 12, 39, 40, 13, 14, 31, 32, 33, 17, 18, 19, 20, 21, 24, 25},
    {0, 1, 5, 6, 7, 28, 35, 38, 8, 9, 10, 11, 45, 41, 42, 15, 16, 30, 34, 22, 23, 26, 27},
    {0, 2, 3, 4, 29, 36, 37, 43, 12, 13, 14, 31, 32, 33, 17, 18, 19, 20, 21, 24, 25}};
static const uint8_t AMB_TLIST_N[4] = {21, 21, 23, 21};   /* (High +Ink/Mute; Drone +Damjong/Foam/Drift; Accent +Ink/Tube/Drip/Piri; Bass +Damjong/Under) */
static int amb_tpart(int t) { return t == AMB_PLAY ? FM_PLAY_PART : t + 1; }
static int amb_tsound(int t)                      /* track t's, this scene's (the Play track's: every scene's) */
{
    uint8_t v = t == AMB_PLAY ? proj.psound : proj.tsound[amb_slot()][t];
    return v < AMB_NSOUND ? v : 0;
}
static uint8_t amb_tsound_lost;                    /* the tracks whose sound the engine's queue dropped (bit t) */
static void amb_tsound_apply(int t)
{
    if (fm_part_sound(amb_tpart(t), amb_tsound(t) ? AMB_SOUND_SLOT[amb_tsound(t) - 1] : -1))
        amb_tsound_lost &= (uint8_t)~(1u << t);
    else
        amb_tsound_lost |= (uint8_t)(1u << t);
}
static int amb_tsound_set(int t, int v)       /* 1: changed (the same again does nothing: a sequencer's loop) */
{
    if (amb_tsound(t) == v) {
        if (amb_tsound_lost >> t & 1u)
            amb_tsound_apply(t);                   /* (the same again, but the last never reached the engine) */
        return 0;
    }
    if (t == AMB_PLAY)
        proj.psound = (uint8_t)v;
    else
        proj.tsound[amb_slot()][t] = (uint8_t)v;
    amb_tsound_apply(t);
    mark_dirty();
    return 1;
}
static void amb_tsound_turn(int t, int32_t e)
{
    int n = t == AMB_PLAY ? AMB_NSOUND : AMB_TLIST_N[t], p = 0, k, o, d = e > 0 ? 1 : -1, steps = (int)(e > 0 ? e : -e) % n;
    if (t == AMB_PLAY) {
        amb_tsound_set(t, ((amb_tsound(t) + (int)(e % n)) % n + n) % n);
        return;
    }
    while (p < n && AMB_TLIST[t][p] != amb_tsound(t))
        p++;
    p = p < n ? p : 0;                             /* (one not of its kind, from Program Change: from the scene's own) */
    while (steps--)
        for (k = 0; k < n; k++) {
            int v = AMB_TLIST[t][p = (p + d + n) % n], used = 0;
            for (o = 1; v && o <= 4; o++)
                used |= o != t + 1 && fm_part_patch_set[o] == AMB_SOUND_SLOT[v - 1];
            if (!used)
                break;                             /* (the scene's own is never passed over: it ends there) */
        }
    amb_tsound_set(t, AMB_TLIST[t][p]);
}
static int amb_sound_now(int t)                    /* the sound track t plays now (the scene's own too), 1..27; 0 none */
{
    int k;
    for (k = 0; k < AMB_NSOUND - 1; k++)
        if (fm_part_patch_set[amb_tpart(t)] == AMB_SOUND_SLOT[k])
            return k + 1;
    return 0;
}
static void amb_sound_full(int v, char *d)          /* sound v's whole name: "Modal Wood" ("?": none of them) */
{
    int n = 0;
    if (v < 1 || v >= AMB_NSOUND) {
        copy_str(d, "?", 1);
        return;
    }
    copy_str(d, AMB_ENG_NAME[fm_slot_engine(AMB_SOUND_SLOT[v - 1])], 7);
    while (d[n])
        n++;
    d[n] = ' ';
    copy_str(d + n + 1, AMB_SOUND_VAL[v], 11);
}

/* EDIT's touch on each track's sound (Bright, Attack, Decay, Level, -7..7, 0 the patch as it is: fumi.h
 * fm_part_edit), each scene its own (proj.tedit, a nibble each; the Play track's proj.pedit): the track mode's Index,
 * Attack, Decay and Level. CC 74, 73, 75 and 7 on a track's channel set the same (midi_in) */
static uint16_t *amb_tedp(int t) { return t == AMB_PLAY ? &proj.pedit : &proj.tedit[amb_slot()][t]; }
static int amb_ted_of(uint16_t e, int i)
{
    int n = e >> (4 * i) & 15;
    return n < 8 ? n : n == 8 ? -7 : n - 16;
}
static void amb_ted_put(uint16_t *e, int i, int v)
{
    v = v < -7 ? -7 : v > 7 ? 7 : v;
    *e = (uint16_t)((*e & ~(15u << (4 * i))) | (uint32_t)(v & 15) << (4 * i));
}
static int amb_ted(int t, int i) { return amb_ted_of(*amb_tedp(t), i); }
static int amb_ted_set(int t, int i, int v)       /* 1: changed (the same again does nothing: a sequencer's loop) */
{
    v = v < -7 ? -7 : v > 7 ? 7 : v;
    if (amb_ted(t, i) == v)
        return 0;
    amb_ted_put(amb_tedp(t), i, v);
    fm_part_edit(amb_tpart(t), i, amb_ted(t, i));
    mark_dirty();
    return 1;
}
static void amb_ted_apply(int t)
{
    int i;
    for (i = 0; i < FM_NED; i++)
        fm_part_edit(amb_tpart(t), i, amb_ted(t, i));
}
/* the rest of a track's settings (fumi.h FM_TR_*), to the engine (it reads them where they are) and the conductor */
static int8_t *amb_trec(int t) { return t == AMB_PLAY ? proj.play : proj.trk[amb_slot()][t]; }
static void amb_trec_apply(int t)
{
    fm_part_rec(amb_tpart(t), amb_trec(t));
    if (amb_tpart(t) == 4)
        cd_bass_rec = amb_trec(t);                 /* (its Length: conductor.c cd_bass_note) */
    cd_notes(amb_tpart(t), t == AMB_PLAY ? 0 : amb_trec(t)[FM_TR_NOTES]);
    if (t == AMB_PLAY)
        sc_key_pic = !proj.play[FM_TR_PIC];
}
/* a track's sound as its instrument has it again (the track mode: EDIT held asks, a new EDIT is its yes: amb_cf_open
 * 3): its touch (Bright, Attack, Decay, Trim: the level may change) and the engine's, Timbre's, Sustain, Release and
 * Motion's fields back to "the instrument's" (0, not the number shown). The instrument chosen stays, as do Pan,
 * Velocity, Length, Notes, Octave, the fader, the sends, the keys. Nothing else restores them: picking another
 * instrument keeps a track's edits (they are the track's, read in the new engine's terms) */
#define AMB_TR_SOUND_F                                                                                              \
    (1u << FM_TR_ALG | 1u << FM_TR_RATIO | 1u << FM_TR_FB | 1u << FM_TR_PARTIAL | 1u << FM_TR_DETUNE | 1u << FM_TR_SNAP | \
     1u << FM_TR_TOUCH | 1u << FM_TR_SUSTAIN | 1u << FM_TR_RELEASE | 1u << FM_TR_RATE | 1u << FM_TR_WAVE | 1u << FM_TR_VIB | \
     1u << FM_TR_TREM)
static int amb_tr_edited(int t)
{
    const int8_t *r = amb_trec(t);
    int f, any = *amb_tedp(t) != 0;
    for (f = 0; f < FM_TRN; f++)
        any |= (AMB_TR_SOUND_F >> f & 1u) && r[f];
    return any;
}
static void amb_tr_restore(int t)
{
    int8_t *r = amb_trec(t);
    int f;
    for (f = 0; f < FM_TRN; f++)
        if (AMB_TR_SOUND_F >> f & 1u)
            r[f] = 0;
    *amb_tedp(t) = 0;
    amb_ted_apply(t);
    fm_part_reshape(amb_tpart(t));
    mark_dirty();
    say(AMB_TRACK_NAME[t], "sound as made");
}
static void amb_signed(int x, char *v)              /* +3, 0, -2 */
{
    v[0] = x > 0 ? '+' : '-';
    itoa_u((uint32_t)(x < 0 ? -x : x), x ? v + 1 : v);
}

/* a project bundle 17's build saved (756 bytes) had its own sounds where trk is now (User 1..8, 20 bytes each: the
 * base patch + 1, engine, level 2 dB a step, algorithm + 1, ratio, index 3 dB a step, feedback + 1, octave, partials,
 * detune, snap, attack, decay, sustain, release, rate + 1, wave + 1, vibrato + 1, tremolo + 1; a track played one as
 * tsound 8..15): each moved to the tracks that played it, its level and index, attack and decay into EDIT's */
#define AMB_B17_LEN 756u
typedef char amb_b17_at[offsetof(project_v5_t, trk) == 596u ? 1 : -1];   /* (loaded: project_upgrade put it at trk) */
static void amb_migrate(void)
{
    int8_t us[8][20];
    int s, t, k;
    if (project_len != AMB_B17_LEN)
        return;
    memcpy(us, proj.trk, sizeof us);
    memset(proj.trk, 0, sizeof proj.trk);
    for (s = 0; s < 4; s++)
        for (t = 0; t < 4; t++) {
            int v = proj.tsound[s][t];
            const int8_t *u;
            int8_t *r = proj.trk[s][t];
            if (v < 8)
                continue;
            proj.tsound[s][t] = 0;
            if (v >= 16 || us[v - 8][0] <= 0)
                continue;
            u = us[v - 8];
            for (k = 0; k < 7; k++)
                if (AMB_SOUND_SLOT[k] + 1 == u[0])
                    proj.tsound[s][t] = (uint8_t)(k + 1);
            r[FM_TR_ALG] = u[3];
            r[FM_TR_RATIO] = u[4];
            r[FM_TR_FB] = u[6];
            r[FM_TR_OCT] = u[7];
            r[FM_TR_PARTIAL] = u[8];
            r[FM_TR_DETUNE] = u[9];
            r[FM_TR_SNAP] = u[10];
            r[FM_TR_SUSTAIN] = u[13];
            r[FM_TR_RELEASE] = u[14];
            r[FM_TR_RATE] = u[15];
            r[FM_TR_WAVE] = u[16];
            r[FM_TR_VIB] = u[17];
            r[FM_TR_TREM] = u[18];
            {
                const int add[FM_NED] = {u[5] * 3 / 2, u[11], u[12], u[2] * 4 / 3};
                for (k = 0; k < FM_NED; k++)
                    amb_ted_put(&proj.tedit[s][t], k, amb_ted_of(proj.tedit[s][t], k) + add[k]);
            }
        }
}

/* the FX mode (LFO): each scene's effects (proj.fx, their kinds proj.fx2; a scene not yet set takes the defaults,
 * the sound as it was), six pages of four on the card: Reverb, Delay, Chorus, Air, Color, Drift; FX the page before,
 * SEL the next (PRESETS too); LFO again or EDIT put it away. Space is the scene page's (P_REVERB, every
 * scene's); the rest go to the engine (fumi.h FM_FX_*, the reverb's decay P_REV_SIZE, the color P_LOWCUT ..
 * P_CHARACTER, the tape fm_tape, the sends fm_part_send). The delay's tone comes with its kind (no knob: kept, unused).
 * Drift (a seventh page, proj.fx2's two spare bytes: 0 off, as made): five of them wander round where they are set, each
 * on a slow cycle of its own (amb_drift_tick), never saved */
enum { AMB_FX_DECAY, AMB_FX_TONE, AMB_FX_LOWS, AMB_FX_MOTION, AMB_FX_WIDTH, AMB_FX_FREEZE, AMB_FX_SEND,
       AMB_FX_CH_RATE = AMB_FX_SEND + 4, AMB_FX_CH_DEPTH, AMB_FX_CH_MIX, AMB_FX_CH_WIDTH, AMB_FX_DL_TIME, AMB_FX_DL_FB,
       AMB_FX_DL_TONE, AMB_FX_DL_MIX, AMB_FX_LOWCUT, AMB_FX_HIGHCUT, AMB_FX_CHAR, AMB_FX_TAPE,
       AMB_FX_RV_TYPE, AMB_FX_DL_TYPE, AMB_FX_DRIFT, AMB_FX_DRIFT_RATE, AMB_NFX };   /* (the kinds and the drift: in
                                                                                    * proj.fx2) */
typedef char amb_fx_fits[AMB_NFX == PROJ_NFX + 4 ? 1 : -1];
#define AMB_FX_SPACE (-1)                          /* (on a page: the scene page's Space; -2 none) */
#define AMB_NFXPAGE 6
static const int8_t AMB_FXPAGE[AMB_NFXPAGE][4] = {
    {AMB_FX_RV_TYPE, AMB_FX_SPACE, AMB_FX_DECAY, AMB_FX_TONE}, {AMB_FX_MOTION, AMB_FX_WIDTH, AMB_FX_LOWS, AMB_FX_FREEZE},
    {AMB_FX_DL_TYPE, AMB_FX_DL_TIME, AMB_FX_DL_FB, AMB_FX_DL_MIX}, {AMB_FX_CH_RATE, AMB_FX_CH_DEPTH, AMB_FX_CH_MIX, AMB_FX_CH_WIDTH},
    {AMB_FX_LOWCUT, AMB_FX_HIGHCUT, AMB_FX_CHAR, AMB_FX_TAPE},
    {AMB_FX_DRIFT, AMB_FX_DRIFT_RATE, -2, -2}};
/* (the tabs' words: Verb, so six fit with room round each; the reverb's two together, Tail its tail; the sends are the
 * mixer's Reverb and Delay pages, the delay's Send the whole of it) */
static const char *const AMB_FXPAGE_NAME[AMB_NFXPAGE] = {"Verb", "Tail", "Delay", "Chorus", "Color", "Drift"};
static const char *const AMB_FX_NAME[AMB_NFX] = {"Decay", "Bright", "Lows", "Flutter", "Width", "Freeze", "High", "Drone",
                                                 "Accent", "Low", "Rate", "Depth", "Mix", "Width", "Time", "Feedback",
                                                 "Tone", "Send", "Low cut", "High cut", "Character", "Tape", "Type", "Type",
                                                 "Amount", "Rate"};
static const char *const AMB_RV_NAME[FM_RV_N] = {"Plate", "Room", "Hall", "Cloud", "Shimmer"};
static const char *const AMB_DL_NAME[FM_DL_N] = {"Wide", "Ping-pong", "Tape", "Mono", "Grains"};
static const char *const AMB_BYP_NAME[AMB_NBYP] = {"REV", "DLY", "CHO", "TAPE", "FRZ"};
static uint8_t amb_fx_def(int i)                   /* the sound as it was */
{
    switch (i) {
    case AMB_FX_DECAY: return (uint8_t)fm_param_info(P_REV_SIZE)->def;
    case AMB_FX_LOWCUT: return (uint8_t)fm_param_info(P_LOWCUT)->def;
    case AMB_FX_HIGHCUT: return (uint8_t)fm_param_info(P_HIGHCUT)->def;
    case AMB_FX_CHAR: return (uint8_t)fm_param_info(P_CHARACTER)->def;
    case AMB_FX_LOWS: case AMB_FX_WIDTH: case AMB_FX_CH_WIDTH: return 100;
    case AMB_FX_FREEZE: case AMB_FX_CH_MIX: case AMB_FX_DL_MIX: case AMB_FX_TAPE: return 0;
    case AMB_FX_CH_RATE: return 40;
    case AMB_FX_DL_TIME: return 70;                /* (308 ms) */
    case AMB_FX_DL_FB: return 40;
    default: return i >= AMB_FX_SEND && i < AMB_FX_SEND + 4 ? 100 : 50;   /* (tone, motion, depth, the delay's tone) */
    }
}
static int amb_fx(int i)
{
    int v = i < PROJ_NFX ? proj.fx[amb_slot()][i] : proj.fx2[amb_slot()][i - PROJ_NFX];
    if (i == AMB_FX_RV_TYPE || i == AMB_FX_DL_TYPE)
        return v < (i == AMB_FX_RV_TYPE ? FM_RV_N : FM_DL_N) ? v : 0;
    return i == AMB_FX_FREEZE ? v != 0 : v > 100 ? 100 : v;
}
/* Fit a clocked eighth note to the delay line, halving again for slow clocks. */
static int amb_delay_time(void)
{
    if (!cd_clk_period)
        return amb_fx(AMB_FX_DL_TIME);
    float ms = 30000.0f / (float)cd_bpm;
    int max_ms = amb_fx(AMB_FX_DL_TYPE) == FM_DL_PING ? 375 : 740;
    while (ms > (float)max_ms)
        ms *= 0.5f;
    return (int)(fm_log2f(ms / 40.0f) * (100.0f / 4.209f) + 0.5f);
}
static int amb_delay_sent = -1;
static void amb_fx_put(int i, int v)
{
    if (i < PROJ_NFX)
        proj.fx[amb_slot()][i] = (uint8_t)v;
    else
        proj.fx2[amb_slot()][i - PROJ_NFX] = (uint8_t)v;
}
/* the drift (after Tessera's ORGANIC): Decay, Tone, Motion, the chorus's depth and the delay's
 * feedback, each moved round its setting by up to DRIFT_D x Amount %, on two sines of its own (periods minutes apart
 * at Rate 0, each 25 of Rate twice as fast: never quite the same twice). Sent to the engine only when a value moves,
 * never saved; Amount back to 0 puts them back as set */
#define AMB_NDRIFT 5
static const int8_t DRIFT_I[AMB_NDRIFT] = {AMB_FX_DECAY, AMB_FX_TONE, AMB_FX_MOTION, AMB_FX_CH_DEPTH, AMB_FX_DL_FB};
static const uint8_t DRIFT_D[AMB_NDRIFT] = {15, 20, 30, 30, 15};             /* the most it moves, of 100 */
static const float DRIFT_S[AMB_NDRIFT] = {263.0f, 197.0f, 151.0f, 331.0f, 229.0f};   /* s a turn at Rate 0 */
static struct {
    float ph[AMB_NDRIFT];                          /* turns */
    int8_t sent[AMB_NDRIFT];                       /* the offset sent last (-128: the setting itself, as applied) */
    uint8_t on;
} amb_dr;
static int amb_fx_send(int i, int v);
static void amb_drift_base(int i)                  /* effect i set as it is (amb_fx_apply): the drift sends again */
{
    int k;
    for (k = 0; k < AMB_NDRIFT; k++)
        if (DRIFT_I[k] == i)
            amb_dr.sent[k] = -128;
}
static void amb_drift_tick(uint32_t dt)
{
    int amt = amb_fx(AMB_FX_DRIFT), k;
    float speed = fm_exp2f((float)amb_fx(AMB_FX_DRIFT_RATE) * (1.0f / 25.0f)) * (float)dt * 0.001f;
    if (!amt) {
        if (amb_dr.on)                             /* (off again: each as set) */
            for (k = 0; k < AMB_NDRIFT; k++)
                if (amb_dr.sent[k] != -128 && amb_dr.sent[k] != 0)
                    amb_fx_send(DRIFT_I[k], amb_fx(DRIFT_I[k]));
        amb_dr.on = 0;
        for (k = 0; k < AMB_NDRIFT; k++)
            amb_dr.sent[k] = -128;
        return;
    }
    amb_dr.on = 1;
    for (k = 0; k < AMB_NDRIFT; k++) {
        float p = amb_dr.ph[k] + speed / DRIFT_S[k], w;
        int off, base = amb_fx(DRIFT_I[k]), v;
        amb_dr.ph[k] = p - fm_floorf(p);
        w = 0.62f * fm_sin_turns(amb_dr.ph[k]) + 0.38f * fm_sin_turns(amb_dr.ph[k] * 2.618f + 0.31f * (float)k);
        off = (int)(w * (float)(DRIFT_D[k] * amt) * 0.01f + (w < 0.0f ? -0.5f : 0.5f));
        v = base + off < 0 ? 0 : base + off > 100 ? 100 : base + off;
        off = v - base;                            /* (as heard: kept inside 0 .. 100) */
        if (off != amb_dr.sent[k] && amb_fx_send(DRIFT_I[k], v))
            amb_dr.sent[k] = (int8_t)off;          /* (dropped: sent again the next frame) */
    }
}
static void amb_fx_apply(int i)
{
    int v = amb_fx(i);
    if (i == AMB_FX_DL_TONE || i >= AMB_FX_DRIFT)
        return;                                    /* (the delay's kind sets its tone; the drift is amb_drift_tick's) */
    amb_drift_base(i);
    amb_fx_send(i, v);
}
static int amb_fx_send(int i, int v)               /* effect i to the engine at v (the drift's, or as set): 0 dropped */
{
    static const int8_t ENG[AMB_NFX] = {-1, FM_FX_TONE, FM_FX_LOWS, FM_FX_MOTION, FM_FX_WIDTH, FM_FX_FREEZE, -1, -1, -1, -1,
                                        FM_FX_CH_RATE, FM_FX_CH_DEPTH, FM_FX_CH_MIX, FM_FX_CH_WIDTH, FM_FX_DL_TIME,
                                        FM_FX_DL_FB, -1, FM_FX_DL_MIX, -1, -1, -1, -1, FM_FX_RV_TYPE, FM_FX_DL_TYPE,
                                        -1, -1};
    if ((i == AMB_FX_DL_MIX && amb.fxbyp >> AMB_BYP_DLY & 1u) || (i == AMB_FX_CH_MIX && amb.fxbyp >> AMB_BYP_CHO & 1u) ||
        (i == AMB_FX_TAPE && amb.fxbyp >> AMB_BYP_TAPE & 1u))
        v = 0;                                     /* (bypassed: off in the engine, the setting as it is) */
    if (i == AMB_FX_FREEZE)
        v ^= amb.fxbyp >> AMB_BYP_FRZ & 1u;        /* (its key: the freeze the other way) */
    if (i == AMB_FX_DL_TIME) {
        int time = amb_delay_time();
        if (!fm_fx(FM_FX_DL_TIME, time))
            return 0;
        amb_delay_sent = time;
        return 1;
    }
    if (ENG[i] >= 0)
        return fm_fx(ENG[i], v);
    if (i >= AMB_FX_SEND && i < AMB_FX_SEND + 4)
        fm_part_send(i - AMB_FX_SEND + 1, v);      /* (it keeps what it sent itself) */
    else if (i == AMB_FX_TAPE)
        fm_tape(v);
    else
        return fm_set(i == AMB_FX_DECAY ? P_REV_SIZE : i == AMB_FX_LOWCUT ? P_LOWCUT : i == AMB_FX_HIGHCUT ? P_HIGHCUT
                                                                                                    : P_CHARACTER, v);
    return 1;
}
static void amb_byp_tap(int k)                     /* ARP + black key k: that effect's bypass the other way */
{
    static const int8_t FX[AMB_NBYP] = {-1, AMB_FX_DL_MIX, AMB_FX_CH_MIX, AMB_FX_TAPE, AMB_FX_FREEZE};
    int on;
    amb.fxbyp ^= (uint8_t)(1u << k);
    on = amb.fxbyp >> k & 1u;
    if (k == AMB_BYP_REV)
        fm_fx(FM_FX_RV_BYP, on);
    else
        amb_fx_apply(FX[k]);
    say(AMB_BYP_NAME[k], k == AMB_BYP_FRZ ? (amb_byp_lit(k) ? "on" : "off") : on ? "bypass" : "on");
}
static int amb_byp_lit(int k)                      /* its key bright: the effect on (the freeze: holding) */
{
    return k == AMB_BYP_FRZ ? (int)(amb.fxbyp >> k & 1u) ^ amb_fx(AMB_FX_FREEZE) : !(amb.fxbyp >> k & 1u);
}
static void amb_fx_enter(void)                     /* the scene's effects (after its enter: it puts the tape at 0) */
{
    int s = amb_slot(), i;
    if (!proj.fxok[s]) {
        for (i = 0; i < PROJ_NFX; i++)
            proj.fx[s][i] = amb_fx_def(i);
        proj.fx2[s][0] = proj.fx2[s][1] = proj.fx2[s][2] = proj.fx2[s][3] = 0;   /* (the plate, wide, no drift) */
        proj.fxok[s] = 1;
    }
    for (i = 0; i < AMB_NFX; i++)
        amb_fx_apply(i);
}
#if ZN_HUD
/* the testing builds' settings to measure with (tools/fm1_loadtest.py), CC 118 on channel 16, never saved: its low two
 * bits the effects (0 as set; 1 dry: the plate, no delay, no chorus; 2 heavy: Shimmer, the delay and the chorus at 60),
 * the next two the sounds (0 as set; 1 every track the scene's own; 2 High, Accent and Play Modal Metal; 3 the same
 * three Phase Glint, Halo, Veil); 0 all back
 * as they were. No autosave starts meanwhile (amb_save_tick) */
#define AMB_METAL 11                            /* (AMB_SOUND_SLOT[10]: Modal Metal, Program Change 10) */
static const uint8_t AMB_TEST_SND[2][3] = {{AMB_METAL, AMB_METAL, AMB_METAL}, {34, 32, 33}};   /* (High, Accent, Play: Glint, Halo, Veil) */
static struct {
    uint8_t on, slot, fx[PROJ_NFX], fx2[4], ts[4], ps;
} amb_test;
static void amb_test_apply(void)
{
    int i;
    for (i = 0; i < AMB_NFX; i++)
        amb_fx_apply(i);
    for (i = 0; i <= AMB_PLAY; i++)
        amb_tsound_apply(i);
}
static void amb_test_set(int v)
{
    int s = amb_slot(), fx = v & 3, snd = v >> 2 & 3, i;
    if (amb_test.on) {                             /* (back as they were first) */
        memcpy(proj.fx[amb_test.slot], amb_test.fx, PROJ_NFX);
        memcpy(proj.fx2[amb_test.slot], amb_test.fx2, 4);
        memcpy(proj.tsound[amb_test.slot], amb_test.ts, 4);
        proj.psound = amb_test.ps;
        amb_test.on = 0;
    }
    if (fx || snd) {
        amb_test.on = 1;
        amb_test.slot = (uint8_t)s;
        memcpy(amb_test.fx, proj.fx[s], PROJ_NFX);
        memcpy(amb_test.fx2, proj.fx2[s], 4);
        memcpy(amb_test.ts, proj.tsound[s], 4);
        amb_test.ps = proj.psound;
        if (fx) {
            proj.fx2[s][0] = fx == 2 ? FM_RV_SHIMMER : FM_RV_PLATE;
            proj.fx[s][AMB_FX_DL_MIX] = proj.fx[s][AMB_FX_CH_MIX] = (uint8_t)(fx == 2 ? 60 : 0);
        }
        if (snd)
            for (i = 0; i < 4; i++)
                proj.tsound[s][i] = (uint8_t)(snd >= 2 && (i == 0 || i == 2) ? AMB_TEST_SND[snd - 2][i / 2] : snd >= 2 ? amb_test.ts[i] : 0);
        if (snd)
            proj.psound = (uint8_t)(snd >= 2 ? AMB_TEST_SND[snd - 2][2] : 0);
    }
    amb_test_apply();
}
#endif
static void amb_fx_text(int k, char *n, char *v)   /* FX knob k on the page shown: its name and value */
{
    int i = AMB_FXPAGE[amb.fxpage % AMB_NFXPAGE][k], x;
    if (i == -2) {
        n[0] = v[0] = 0;
        return;
    }
    if (i == AMB_FX_SPACE) {
        copy_str(n, "Space", 11);
        itoa_u((uint32_t)proj.par[P_REVERB], v);
        return;
    }
    copy_str(n, AMB_FX_NAME[i], 11);
    x = amb_fx(i);
    if (i == AMB_FX_RV_TYPE)
        copy_str(v, AMB_RV_NAME[x], 11);
    else if (i == AMB_FX_DL_TYPE)
        copy_str(v, AMB_DL_NAME[x], 11);
    else if (i == AMB_FX_FREEZE)
        copy_str(v, x ? "On" : "Off", 11);
    else if (i == AMB_FX_DL_FB && amb_fx(AMB_FX_DL_TYPE) == FM_DL_GRAINS) {   /* (fx.c grains: how many) */
        copy_str(n, "Density", 11);
        itoa_u(1u + (uint32_t)((float)x * 0.009f * 6.6f), v);
    } else if (i == AMB_FX_DL_TIME) {              /* (fx.c: 40 .. 740 ms; ping-pong at most 375; grains their size) */
        int e = 0, grain = amb_fx(AMB_FX_DL_TYPE) == FM_DL_GRAINS,
            ms = (int)(40.0f * fm_exp2f(4.209f * (float)amb_delay_time() * 0.01f) * (grain ? 0.55f : 1.0f) + 0.5f);
        if (grain)
            copy_str(n, "Size", 11);
        itoa_u((uint32_t)(amb_fx(AMB_FX_DL_TYPE) == FM_DL_PING && ms > 375 ? 375 : ms), v);
        while (v[e])
            e++;
        copy_str(v + e, " ms", 3);
    } else
        itoa_u((uint32_t)x, v);
}
static int amb_key_val(int j)                      /* (Drift kept as 0 slow, 1 off, 2 often: zero as made; Scale
                                                    * in its list's order, AMB_SCALE_AT) */
{
    int v = *AMB_KEYP[j], p;
    v = j == 3 && v < 2 ? v ^ 1 : v;
    if (j == 1)
        for (p = 0; p < AMB_KEYN[1]; p++)
            if (AMB_SCALE_AT[p] == v)
                return p;
    return v < AMB_KEYN[j] ? v : 0;
}
static void amb_key_turn(int j, int32_t e)
{
    int v = (amb_key_val(j) + (int)e % AMB_KEYN[j] + AMB_KEYN[j]) % AMB_KEYN[j];   /* (round, as every list) */
    *AMB_KEYP[j] = (uint8_t)(j == 1 ? AMB_SCALE_AT[v] : j == 3 && v < 2 ? v ^ 1 : v);
    cd_retune();
}
/* the track mode (EDIT): a track's settings on the whole screen (the scene not drawn under it): the tracks along its
 * top (PRESETS turns them: the scene's High, Drone, Accent, Low, then Play), six pages of four (FX the one before, SEL
 * the next): Track (Sound, Level, Pan, Reverb), Play (Notes, Octave, Velocity, Length; the Play track's Octave,
 * Velocity, Scale, Picture), FM (Algorithm, Ratio, Index, Feedback), Tone (Partials, Detune, Snap, Touch), Env
 * (Attack, Decay, Sustain, Release), Motion (Rate, Wave, Vibrato, Tremolo). Sound is the mixer's too, Index, Attack,
 * Decay and Level EDIT's touch (amb_ted), Reverb the sends (amb_fx); the rest the track's own (amb_trec). EDIT again
 * or LFO put it away */
enum { AMB_T_SOUND = FM_TRN, AMB_T_LEVEL, AMB_T_REVERB, AMB_T_INDEX, AMB_T_ATTACK, AMB_T_DECAY,
       AMB_T_FADER, AMB_T_DSEND,                    /* (the mixer's Level and Delay: proj.tlevel, proj.dnosend) */
       AMB_T_KLAY, AMB_T_KSNAP, AMB_T_KCHORD, AMB_T_KVOICE, AMB_NT };
#define AMB_NTPAGE 6
static const int8_t AMB_TPAGE[AMB_NTPAGE + 2][4] = {
    {AMB_T_SOUND, AMB_T_FADER, FM_TR_PAN, AMB_T_REVERB}, {FM_TR_NOTES, FM_TR_OCT, FM_TR_VEL, FM_TR_LEN},
    {FM_TR_ALG, FM_TR_RATIO, AMB_T_INDEX, FM_TR_FB},     {FM_TR_PARTIAL, FM_TR_DETUNE, FM_TR_SNAP, FM_TR_TOUCH},
    {AMB_T_ATTACK, AMB_T_DECAY, FM_TR_SUSTAIN, FM_TR_RELEASE}, {FM_TR_RATE, FM_TR_WAVE, FM_TR_VIB, FM_TR_TREM},
    {FM_TR_OCT, FM_TR_VEL, FM_TR_SCALE, FM_TR_PIC},     /* (the Play track's Play page) */
    {AMB_T_KLAY, AMB_T_KSNAP, AMB_T_KCHORD, AMB_T_KVOICE}};  /* (its seventh, Keys: conductor.c proj.kbd) */
static const char *const AMB_TPAGE_NAME[AMB_NTPAGE + 1] = {"Track", "Play", "FM", "Timbre", "Env", "Motion", "Keys"};
static const char *const AMB_T_NAME[AMB_NT] = {"Algorithm", "Ratio", "Feedback", "Octave", "Partials", "Detune",
                                               "Snap", "Touch", "Sustain", "Release", "Rate", "Wave", "Vibrato",
                                               "Tremolo", "Pan", "Velocity", "Length", "Notes", "Scale", "Picture",
                                               "Sound", "Trim", "Reverb", "Index", "Attack", "Decay", "Level",
                                               "Delay", "Layout", "To Scale",
                                               "Chord", "Voicing"};
static const int8_t AMB_T_LO[AMB_NT] = {0, -12, 0, -2, -12, 0, -7, -7, -7, -7, 0, 0, 0, 0, -7, -7, -7, -2, 0, 0,
                                        0, -7, 0, -7, -7, -7, 0, 0, 0, 0, 0, 0};
static const int8_t AMB_T_HI[AMB_NT] = {31, 12, 7, 2, 12, 7, 7, 7, 7, 7, 99, 5, 99, 99, 7, 7, 7, 2, 1, 1,
                                        AMB_NSOUND - 1, 7, 100, 7, 7, 7, 100, 100, 1, 1, 5, 2};
static const char *const AMB_KCHORD_NAME[6] = {"Off", "Triad", "Sus", "7th", "9th", "Fifth"};
static const char *const AMB_KVOICE_NAME[3] = {"Root", "Center", "Spread"};
static const char *const AMB_WAVE_NAME[6] = {"Triangle", "Falling", "Rising", "Square", "Sine", "Random"};
static const char *const AMB_NOTES_NAME[5] = {"Off", "Less", "Normal", "More", "Steady"};
/* a sound of another engine (fumi.h FM_ENG_*) plays its own on the FM and Tone pages (eng.c eng_params: the same
 * bytes, another meaning): the page named after the engine, its knobs' names ("": none, the knob does nothing), its
 * first knob's end; the Modal's Position from -4 (eng.c's). The Track page's Sound is named after its engine */
static const char *const AMB_ENG_T[FM_NENG - 1][8] = {
    {"Material", "Ring", "Bright", "Hits", "Position", "Bow", "Grit", "Touch"},
    {"Kind", "Tone", "Motion", "Grit", "", "", "", ""},
    {"Vowel", "Shift", "Buzz", "Breath", "", "", "", ""},
    {"Wave", "Detune", "Cutoff", "Reso", "", "", "", ""},
    {"Ring", "Tone", "Hard", "Pick", "Bend", "Shake", "", "Touch"},
    {"Wave", "Detune", "Bend", "Wave 2", "", "", "", ""}};
static const int8_t AMB_ENG_HI[FM_NENG] = {31, 31, 3, 16, 4, 31, 7};
static const char *const AMB_ENG_PD[8] = {"Saw", "Square", "Pulse", "2 Sine", "Saw Pls", "Rez Saw", "Rez Tri", "Rez Trap"};
static const char *const AMB_ENG_MAT[4] = {"Wood", "Stone", "Glass", "Metal"};
static const char *const AMB_ENG_KIND[4] = {"Wind", "Surf", "Rain", "Dust"};
static const char *const AMB_ENG_WAVE[5] = {"Saw", "Square", "Super", "Sine", "Tri"};
static const char *const AMB_ENG_HITS[8] = {"One", "2", "3", "4", "6", "10", "20", "40"};
static int amb_teng(int t) { return fm_slot_engine(fm_part_patch_set[amb_tpart(t)]); }
static const char *amb_t_name(int t, int f)
{
    int e = amb_teng(t), k;
    if (f == AMB_T_SOUND)
        return AMB_ENG_NAME[e];
    for (k = 0; e && k < 8; k++)
        if (AMB_TPAGE[2 + k / 4][k % 4] == f)
            return AMB_ENG_T[e - 1][k];
    return AMB_T_NAME[f];
}
static int amb_t_lo(int t, int f) { return f == FM_TR_PARTIAL && amb_teng(t) == FM_ENG_MODAL ? -4 : AMB_T_LO[f]; }
static int amb_t_hi(int t, int f) { return f == FM_TR_ALG ? AMB_ENG_HI[amb_teng(t)] : AMB_T_HI[f]; }
static int amb_ntp(int t) { return t == AMB_PLAY ? AMB_NTPAGE + 1 : AMB_NTPAGE; }   /* (Keys: the Play track's) */
static const char *amb_tpage_name(int t, int i) { return i == 2 ? AMB_ENG_NAME[amb_teng(t)] : AMB_TPAGE_NAME[i]; }
static int amb_tf(int k)                            /* the field on knob k of the page shown */
{
    return AMB_TPAGE[amb.etrack == AMB_PLAY && amb.tpage == 1 ? AMB_NTPAGE
                     : amb.tpage == AMB_NTPAGE ? AMB_NTPAGE + 1 : amb.tpage % AMB_NTPAGE][k];
}
/* the mixer's fader and delay send of track t (the Play track's every scene's): saved 0 the scene's level / all */
static int amb_natl(void) { return proj.natl ? proj.natl - 1 : 50; }   /* the nature's volume, every scene's (fm_bed_vol) */
static uint8_t *amb_fadp(int t) { return t == AMB_PLAY ? &proj.plevel : &proj.tlevel[amb_slot()][t]; }
static uint8_t *amb_dnsp(int t) { return t == AMB_PLAY ? &proj.pdnosend : &proj.dnosend[amb_slot()][t]; }
static void amb_fader_apply(int t)
{
    uint8_t f = *amb_fadp(t), d = *amb_dnsp(t);
    fm_part_fader(amb_tpart(t), f > 101u ? 100 : (int)f - 1);
    fm_part_dsend(amb_tpart(t), 100 - (d > 100u ? 100 : d));
}
static int amb_tr_get(int t, int f)                 /* track t's field f as shown (an absolute one at 0: the patch's) */
{
    int v;
    if (f >= AMB_T_KLAY)
        return proj.kbd[f - AMB_T_KLAY];
    switch (f) {
    case AMB_T_SOUND: return amb_tsound(t);
    case AMB_T_LEVEL: return amb_ted(t, FM_ED_LEVEL);
    case AMB_T_INDEX: return amb_ted(t, FM_ED_BRIGHT);
    case AMB_T_ATTACK: return amb_ted(t, FM_ED_ATTACK);
    case AMB_T_DECAY: return amb_ted(t, FM_ED_DECAY);
    case AMB_T_REVERB: return t == AMB_PLAY ? 100 - (proj.pnosend > 100 ? 100 : proj.pnosend) : amb_fx(AMB_FX_SEND + t);
    case AMB_T_FADER: return *amb_fadp(t) ? *amb_fadp(t) - 1 : fm_part_level_set[amb_tpart(t)];
    case AMB_T_DSEND: return 100 - (*amb_dnsp(t) > 100 ? 100 : *amb_dnsp(t));
    default: break;
    }
    v = amb_trec(t)[f];
    if (FM_TR_ABS >> f & 1u)
        v = v > 0 ? v - 1 : fm_sound_base(fm_part_patch_set[amb_tpart(t)], f);
    return v < amb_t_lo(t, f) ? amb_t_lo(t, f) : v > amb_t_hi(t, f) ? amb_t_hi(t, f) : v;
}
static void amb_tr_set(int t, int f, int v)
{
    int part = amb_tpart(t);
    v = v < amb_t_lo(t, f) ? amb_t_lo(t, f) : v > amb_t_hi(t, f) ? amb_t_hi(t, f) : v;
    if (f >= AMB_T_KLAY) {
        proj.kbd[f - AMB_T_KLAY] = (uint8_t)v;
        mark_dirty();
        return;
    }
    switch (f) {
    case AMB_T_SOUND: amb_tsound_set(t, v); return;
    case AMB_T_LEVEL: amb_ted_set(t, FM_ED_LEVEL, v); return;
    case AMB_T_INDEX: amb_ted_set(t, FM_ED_BRIGHT, v); return;
    case AMB_T_ATTACK: amb_ted_set(t, FM_ED_ATTACK, v); return;
    case AMB_T_DECAY: amb_ted_set(t, FM_ED_DECAY, v); return;
    case AMB_T_FADER:                               /* (on the scene's own level: following it again) */
        *amb_fadp(t) = (uint8_t)(v == fm_part_level_set[part] ? 0 : v + 1);
        amb_fader_apply(t);
        mark_dirty();
        return;
    case AMB_T_DSEND:
        *amb_dnsp(t) = (uint8_t)(100 - v);
        amb_fader_apply(t);
        mark_dirty();
        return;
    case AMB_T_REVERB:
        if (t == AMB_PLAY) {
            proj.pnosend = (uint8_t)(100 - v);
            fm_part_send(part, v);
        } else {
            amb_fx_put(AMB_FX_SEND + t, v);
            amb_fx_apply(AMB_FX_SEND + t);
        }
        mark_dirty();
        return;
    default: break;
    }
    amb_trec(t)[f] = (int8_t)((FM_TR_ABS >> f & 1u) ? v + 1 : v);
    if (f == FM_TR_NOTES)
        cd_notes(part, v);
    else if (f == FM_TR_PIC)
        sc_key_pic = !v;
    else if (f != FM_TR_SCALE)
        fm_part_reshape(part);
    mark_dirty();
}
static void amb_tr_text(int t, int f, char *v)      /* a value as the screen shows it */
{
    int x = amb_tr_get(t, f), e = amb_teng(t);
    if (!*amb_t_name(t, f)) {
        copy_str(v, "-", 11);
        return;
    }
    if (e && e != FM_ENG_STRING && f == FM_TR_ALG) {   /* Glass 5 (eng.c: 0..7 Wood .. 24..31 Metal), Rain, A-E, Saw */
        static const char VOW[] = "AEIOU";
        if (e == FM_ENG_MODAL) {
            int n = 0;
            copy_str(v, AMB_ENG_MAT[x >> 3], 11);
            while (v[n])
                n++;
            v[n] = ' ';
            itoa_u((uint32_t)(x & 7) + 1u, v + n + 1);
        } else if (e == FM_ENG_AIR)
            copy_str(v, AMB_ENG_KIND[x], 11);
        else if (e == FM_ENG_VA)
            copy_str(v, AMB_ENG_WAVE[x], 11);
        else if (e == FM_ENG_PHASE)
            copy_str(v, AMB_ENG_PD[x], 11);
        else {
            v[0] = VOW[x >> 2], v[1] = '-', v[2] = VOW[(x >> 2) + 1], v[3] = 0;
            if (!(x & 3))
                v[1] = 0;
        }
        return;
    }
    if (e == FM_ENG_MODAL && f == FM_TR_FB) {
        copy_str(v, AMB_ENG_HITS[x], 11);
        return;
    }
    switch (f) {
    case AMB_T_SOUND: copy_str(v, AMB_SOUND_VAL[x], 11); return;
    case FM_TR_WAVE: copy_str(v, AMB_WAVE_NAME[x], 11); return;
    case FM_TR_NOTES: copy_str(v, AMB_NOTES_NAME[x + 2], 11); return;
    case FM_TR_SCALE: case AMB_T_KSNAP: copy_str(v, x ? "On" : "Off", 11); return;
    case AMB_T_KLAY: copy_str(v, x ? "Piano" : "Fold", 11); return;
    case AMB_T_KCHORD: copy_str(v, AMB_KCHORD_NAME[x], 11); return;
    case AMB_T_KVOICE: copy_str(v, AMB_KVOICE_NAME[x], 11); return;
    case FM_TR_PIC: copy_str(v, x ? "Off" : "On", 11); return;
    case FM_TR_ALG: itoa_u((uint32_t)x + 1u, v); return;
    case FM_TR_PAN:                                 /* L3, C, R5 */
        v[0] = x < 0 ? 'L' : x > 0 ? 'R' : 'C';
        v[1] = 0;
        if (x)
            itoa_u((uint32_t)(x < 0 ? -x : x), v + 1);
        return;
    default: break;
    }
    if ((FM_TR_ABS >> f & 1u) || f == FM_TR_DETUNE || f == AMB_T_REVERB || f == AMB_T_FADER || f == AMB_T_DSEND)
        itoa_u((uint32_t)x, v);
    else
        amb_signed(x, v);
}
static void amb_tr_turn(int k, int enc, int32_t e)  /* the track mode: knob k (lists round, numbers stopping) */
{
    int t = amb.etrack, f = amb_tf(k), x = amb_tr_get(t, f);
    if (!*amb_t_name(t, f))
        return;                                    /* (none on this engine's page) */
    if (f == AMB_T_SOUND)
        amb_tsound_turn(t, e);
    else if (f == FM_TR_WAVE)
        amb_tr_set(t, f, (x + (int)(e % 6) + 6) % 6);
    else if (f == AMB_T_KCHORD || f == AMB_T_KVOICE) {
        int n = amb_t_hi(t, f) + 1;
        amb_tr_set(t, f, (x + (int)(e % n) + n) % n);
    }
    else if (f == FM_TR_SCALE || f == FM_TR_PIC)   /* (right on, left off) */
        amb_tr_set(t, f, f == FM_TR_SCALE ? e > 0 : e < 0);
    else
        amb_tr_set(t, f, x + (int)(f == FM_TR_RATE || f == FM_TR_VIB || f == FM_TR_TREM || f == AMB_T_REVERB
                                       ? accel(enc, e, 100) : e));
    amb.touched = (int8_t)k;
    amb.touch_until = plat_ms() + 3000u;
    amb.act_t = plat_ms();
    amb.welcome_until = 0;
}

#define AMB_K_BASSL (SC_NKNOB + 4)                    /* the Blend page's Bass level (amb_tempo_turn's 4) */
/* why a turn is not heard, shown where it is turned (nothing changed by showing it). A first-screen knob held from
 * another screen: Notes with the High's and the Accent's faders fixed, Bass and Drone with theirs, Tone with the High's
 * own Sound */
static int amb_card_fixed(int n)
{
    return n == 4 ? *amb_fadp(0) && *amb_fadp(2) : n == AMB_K_BASSL ? *amb_fadp(3) != 0 : n == 5 ? *amb_fadp(1) != 0
           : n == 2 ? amb_tsound(0) != 0 : 0;
}
/* a mixer column's track: 1 muted, 2 its mute or its return waiting for the bar, 4 left to MIDI (CC 80); on the Level
 * page 3 its Trim not 0 (CC 7, the track mode's Trim: over the fader) */
static int amb_mx_level_page(void);
static int amb_mx_state(int i)
{
    int p = amb_tpart(i);
    return cd_upend >> p & 1u ? 2 : cd_umute >> p & 1u ? 1 : cd_left(p) ? 4
           : amb_mx_level_page() && amb_ted(i, FM_ED_LEVEL) ? 3 : 0;
}
/* the effects bypassed (ARP + a black key on the first screen) that the page shown turns: their names in b ("REV DLY"),
 * 0 if none */
static int amb_fx_byp_page(char *b)
{
    static const uint8_t M[AMB_NFXPAGE] = {1u << AMB_BYP_REV, 1u << AMB_BYP_REV | 1u << AMB_BYP_FRZ, 1u << AMB_BYP_DLY,
                                           1u << AMB_BYP_CHO, 1u << AMB_BYP_TAPE, (1u << AMB_NBYP) - 1u};
    unsigned m = amb.fxbyp & M[amb.fxpage % AMB_NFXPAGE];
    int k, e = 0;
    for (k = 0; k < AMB_NBYP; k++)
        if (m >> k & 1u) {
            copy_str(b + e, AMB_BYP_NAME[k], 4);
            while (b[e])
                e++;
            b[e++] = ' ';
        }
    b[e] = 0;
    return m != 0;
}
static const char *const AMB_BASS_NAME[3] = {"Medium", "Slow", "Fast"};   /* (proj.bass's order) */
static int sc_bass_level(int slot, int notes)
{
    uint8_t b = proj.bassl[slot % PROJ_NSLOT];
    return b ? b - 1 : notes;
}
static const uint8_t AMB_BASS_SPEED[3] = {1, 0, 2};   /* proj.bass -> 0 Slow, 1 Medium, 2 Fast (cd_bass_mode) */
static int amb_bpm(const uint8_t *t) { return t[0] == 0 ? 80 : t[0] == 1 ? 0 : t[0]; }   /* (proj.tempo's BPM) */
static void amb_knob_text(int i, char *n, char *v) /* a knob's name and value, the Mood's Reset in its place */
{
    if (i >= SC_NKNOB) {                           /* (the Tempo page) */
        static const char *const GRID[3] = {"1/4", "1/8", "1/16"};
        const uint8_t *t = proj.tempo[amb_slot()];
        n[0] = v[0] = 0;
        if (i == SC_NKNOB) {
            copy_str(n, "BPM", 11);
            if (cd_bpm)
                itoa_u((uint32_t)cd_bpm, v);
            else
                copy_str(v, "Off", 11);
        } else if (i == SC_NKNOB + 1) {
            copy_str(n, "Grid", 11);
            copy_str(v, GRID[t[1]], 11);
        } else if (i == SC_NKNOB + 2) {
            copy_str(n, "Bassline", 11);
            copy_str(v, AMB_BASS_NAME[proj.bass[amb_slot()]], 11);
        } else if (i == AMB_K_BASSL) {
            copy_str(n, "Bass", 11);
            itoa_u((uint32_t)sc_bass_level(amb_slot(), amb.kv[4]), v);
        }
        return;
    }
    if (i >= SC_NUSED) {
        copy_str(n, AMB_KEYS[AMB_KEYNAME + i - SC_NUSED], 11);
        copy_str(v, AMB_KEYS[AMB_KEYO[i - SC_NUSED] + amb_key_val(i - SC_NUSED)], 11);
        return;
    }
    amb.sc->knob_text(i, n, v);
    if (i == 3)
        copy_str(n, "Space (all)", 11);            /* (the one knob of the scene's page that is every scene's) */
    if (i == 0 && amb.reset_m >= 0) {
        copy_str(n, "Reset", 11);
        copy_str(v, amb.sc->mood_name(amb.reset_m), 11);
    }
}

static void amb_theme(int dark)                     /* the UI's colors, the whole screen again (the scenes' stay) */
{
    memcpy(amb_k, AMB_THEME[dark != 0], sizeof amb_k);
    r8_full = 1;
}

/* the global menu (GLO): five pages of four knobs, each a bar item shown or not (0..), or one of AM_* */
enum { AMB_BAR_SCENE, AMB_BAR_PLAY, AMB_BAR_KEY, AMB_BAR_MIDI, AMB_BAR_LOAD, AMB_BAR_BATT, AMB_NBAR };
enum { AM_THEME = -1, AM_MSEND = -2, AM_USBIN = -3, AM_TRSIN = -4, AM_THRU = -5, AM_TRANSPORT = -6, AM_PROGRAM = -7,
       AM_CC = -8, AM_PLAYCH = -9, AM_TRACKCH = -10, AM_MLINE = -11, AM_LIGHTS = -12, AM_MLEN = -13, AM_MCH = -14,
       AM_NONE = -15 };                            /* (-3 .. -8: MF_* 1 .. 32) */
#define AMB_NMPAGE 5
static const char *const AMB_MPAGE_NAME[AMB_NMPAGE] = {"MIDI Out", "MIDI In", "Receive", "Screen", "Status"};
static const int8_t AMB_MENU[AMB_NMPAGE][4] = {{AM_MSEND, AM_MLINE, AM_MLEN, AM_MCH},   /* (what goes out, where: amb_midi_map) */
                                               {AM_USBIN, AM_TRSIN, AM_PLAYCH, AM_TRACKCH},   /* (MIDI in; Multi's out too) */
                                               {AM_TRANSPORT, AM_PROGRAM, AM_CC, AM_THRU},
                                               {AM_THEME, AMB_BAR_SCENE, AMB_BAR_PLAY, AMB_BAR_KEY},
                                               {AMB_BAR_MIDI, AMB_BAR_LOAD, AMB_BAR_BATT, AM_LIGHTS}};
static const char *const AMB_BAR_NAME[AMB_NBAR] = {"Scene", "Play", "Key", "MIDI", "Load", "Battery"};
static const char *const AMB_MNAME[15] = {"Theme", "Send", "USB In", "TRS In", "Thru", "Transport", "Program",
                                          "CC", "Play Ch", "Track Ch", "Line", "Lights", "Max Len", "Channel", ""};
static const char *const AMB_LIGHTS_NAME[9] = {"Off", "Full", "Auto", "All", "High", "Drone", "Accent", "Bass",
                                                "Play"};   /* (by proj.leds, the knob's order) */
static int amb_menu_f(int k) { return AMB_MENU[amb.mpage % AMB_NMPAGE][k]; }
static const char *amb_menu_name(int k)            /* knob k's name on the page shown */
{
    int f = amb_menu_f(k);
    return f < 0 ? AMB_MNAME[-f - 1] : AMB_BAR_NAME[f];
}
static int amb_menu_on(int f)                      /* an On / Off one's: on */
{
    if (f <= AM_USBIN && f >= AM_CC)
        return !(proj.midiflags >> (-f - 3) & 1u) ^ (f == AM_THRU);
    return !(proj.barhide >> f & 1u);
}
static void amb_menu_val(int k, char *v)            /* and its value */
{
    int f = amb_menu_f(k);
    if (f == AM_PLAYCH || f == AM_TRACKCH || (f == AM_MCH && amb_msend() != AMB_MS_MULTI))
        itoa_u((uint32_t)(f == AM_PLAYCH ? amb_pch() : f == AM_TRACKCH ? amb_tch() : (proj.mout[3] & 15) + 1), v);
    else if (f == AM_MCH) {                        /* (Multi: the tracks' channels, as MIDI In has them; no libc) */
        char *e;
        itoa_u((uint32_t)amb_tch(), v);
        for (e = v; *e; e++)
            ;
        *e++ = '-';
        itoa_u((uint32_t)amb_tch() + 4u, e);
    } else
        copy_str(v, f == AM_THEME ? proj.theme ? "Dark" : "Light" : f == AM_MSEND ? AMB_MSEND_NAME[amb_msend()]
                    : f == AM_MLINE ? proj.mout[1] ? "Counter" : "Same" : f == AM_MLEN ? AMB_MLEN_NAME[proj.mout[2] % 6u]
                    : f == AM_LIGHTS ? AMB_LIGHTS_NAME[proj.leds % 9u] : f == AM_NONE ? "-" : amb_menu_on(f) ? "On" : "Off", 7);
}
/* the demo: every mood of every scene in turn, AMB_DEMO_MS each played, from the first scene's first, then round
 * again. Its turns are never saved (no flash every five minutes, and a power-off ends it); when it ends the scenes'
 * moods are the player's again (the one playing stays) */
#define AMB_DEMO_MS 300000u
static uint32_t amb_demo_ms = AMB_DEMO_MS;          /* (the host's demoms) */
static void amb_transport(int run);
static void amb_enter(void);
static void amb_demo_go(int scene, int m)
{
    if (scene != amb_index()) {
        amb.sc->leave();
        sc_tone_reset();
        proj.scene = (uint8_t)scene;
        proj.mood[amb_slot()] = (uint8_t)m;
        amb_enter();
    } else
        amb_mood_set(m);
    amb.demo_el = 0;
    say(amb.sc->name, amb.sc->mood_name(amb_mood()));
}
static void amb_demo_set(int on)
{
    int i;
    if (on) {
        if (amb.demo)
            return;
        if (amb.save_phase == 1 || amb.save_phase == 3) {   /* (a quiet save fading out / writing: enter demo once the write ends) */
            amb.demo_wait = 1;
            return;
        }
        amb.demo_wait = 0;
        amb.demo = 1;
        memcpy(amb.demo_mood, proj.mood, sizeof amb.demo_mood);
        amb_transport(1);
        amb_demo_go(0, 0);
        return;
    }
    amb.demo_wait = 0;
    if (!amb.demo)
        return;
    amb.demo = 0;
    for (i = 0; i < PROJ_NSLOT; i++)
        if (i != amb_slot())
            proj.mood[i] = amb.demo_mood[i];
    say("Demo", "off");
}
static void amb_demo_tick(uint32_t ms)              /* ms on (a frame's) */
{
    if (!amb.demo || amb.stopped || !amb.sc || (amb.demo_el += ms) < amb_demo_ms)
        return;
    if (amb_mood() + 1 < amb.sc->nmood)
        amb_demo_go(amb_index(), amb_mood() + 1);
    else
        amb_demo_go((amb_index() + 1) % NSCENES, 0);
}
static int amb_ch_turn(int c, int32_t e, int hi, int a)   /* channel c, e steps on in 1..hi, past a..a + 4 (the
                                                          * other's: Play Ch and the tracks' never meet), held at the ends */
{
    int d = e > 0 ? 1 : -1;
    for (; e; e -= d) {
        int n = c + d;
        while (n >= a && n <= a + 4)
            n += d;
        if (n < 1 || n > hi)
            break;
        c = n;
    }
    return c;
}
static void amb_menu_turn(int k, int32_t e)        /* knob k turned: right the second (Dark, On), left the first */
{
    int f = amb_menu_f(k);
    if (f == AM_NONE)
        return;
    if (f == AM_THEME) {
        proj.theme = (uint8_t)(e > 0);
        amb_theme(proj.theme);
    } else if (f == AM_MSEND) {                    /* (held at the ends) */
        int a = amb_msend() + (int)e;
        proj.mout[0] = (uint8_t)(a < AMB_MS_OFF ? AMB_MS_OFF : a > AMB_MS_MULTI ? AMB_MS_MULTI : a);
        knob_set(P_MIDI_OUT, proj.mout[0] != AMB_MS_OFF);
        say("MIDI Out", AMB_MSEND_NAME[proj.mout[0]]);
    } else if (f == AM_MLINE)
        proj.mout[1] = (uint8_t)(e > 0);
    else if (f == AM_MLEN) {
        int a = (int)(proj.mout[2] % 6u) + (int)e;
        proj.mout[2] = (uint8_t)(a < 0 ? 0 : a > 5 ? 5 : a);
    } else if (f == AM_MCH) {
        int a = (int)(proj.mout[3] & 15) + (int)e;
        if (amb_msend() == AMB_MS_MULTI) {         /* (Multi's: MIDI In's Track Ch; shown, not turned here) */
            say("MIDI In", "Track Ch");
            return;
        }
        proj.mout[3] = (uint8_t)(a < 0 ? 0 : a > 15 ? 15 : a);
    } else if (f == AM_PLAYCH)
        proj.mplay = (uint8_t)amb_ch_turn(amb_pch(), e, 16, amb_tch());
    else if (f == AM_TRACKCH)
        proj.mtrack = (uint8_t)amb_ch_turn(amb_tch(), e, 12, amb_pch() - 4);
    else if (f == AM_LIGHTS) {                     /* (Off, Full, Auto, All, the tracks: held at the ends) */
        int a = (int)(proj.leds % 9u) + (e > 0 ? 1 : -1);
        proj.leds = (uint8_t)(a < 0 ? 0 : a > 8 ? 8 : a);
    }
    else if (f < 0) {                              /* (the MIDI flags: Thru's bit is its on, the others' their off) */
        proj.midiflags = (uint8_t)((proj.midiflags & ~(1u << (-f - 3))) | ((e > 0) == (f == AM_THRU)) << (-f - 3));
        if (f == AM_TRANSPORT && e < 0)
            cd_clock_from(-1, 0);
        if ((f == AM_USBIN || f == AM_TRSIN) && e < 0) {
            int p = f == AM_USBIN ? 1 : 2;
            midi_notes_off(p);                     /* (that port's notes) */
            cd_clock_from(-1, p);                  /* (release clock lock if held by this port) */
        }
    }
    else
        proj.barhide = (uint8_t)(e > 0 ? proj.barhide & ~(1u << f) : proj.barhide | 1u << f);
    amb_midi_map();
    mark_dirty();
    amb.touched = (int8_t)k;
    amb.touch_until = plat_ms() + 3000u;
    amb.act_t = plat_ms();
    amb.welcome_until = 0;
}
#define AMB_SCENE_GAIN 356                      /* the scenes +11 dB over the instrument (as loud at
                                                * 75 % MASTER as they were at full: the MASTER knob is squared, 0.75^2
                                                * = -5 dB; it was +6 dB) */
static void amb_tempo_apply(void);
static void amb_enter(void)
{
    fm_scene_gain(AMB_SCENE_GAIN);
    r8_dark(0);                                    /* (a scene that wants a dark curve asks in its enter) */
    amb.sc = SCENES[amb_index()];
    r8_full = 1;                                   /* (the whole screen at the next frame) */
    r8_fade = 256;
    amb.fade_dir = 0;
    amb.seed = amb_new_seed();
    amb.page = 0;
    amb.pre_to = -1;                               /* (no scene waiting to be switched to) */
    {
        int i = amb_slot();
        amb.reset_m = -1;
        amb_mood_kv(proj.mood[i] < amb.sc->nmood ? proj.mood[i] : 0, amb.kv);   /* (its mood: the player's, or as made) */
        proj.sound[i] = amb.sc->sound;
        amb_kv_store();
        amb.sc->enter(amb.seed, amb.kv);
        for (i = 0; i < AMB_NTRACK; i++) {
            amb_trec_apply(i);                     /* (their settings, the track mode's: taken with the sound) */
            amb_tsound_apply(i);                   /* (its tracks' sounds: over the scene's own) */
            amb_ted_apply(i);                      /* (their touch, EDIT's) */
            amb_fader_apply(i);                    /* (the mixer's fader and delay send) */
        }
        fm_part_send(FM_PLAY_PART, 100 - (proj.pnosend > 100 ? 100 : proj.pnosend));   /* (the Play track's send) */
        fm_bed_vol(amb_natl());                    /* (the nature's volume, every scene's) */
    }
    amb_fx_enter();                                /* (its effects, the FX mode's) */
    amb_tempo_apply();
    amb.edit = amb.fxm = amb.tpage = amb.menu = amb.mix = 0;   /* (a new scene: its own screen, no mode open; the effects'
                                                               * page shown stays till the power goes: the same page of
                                                               * each scene, side by side) */
    amb.sc->background();
    amb.sc->step(0);                               /* the palette, before the first frame */
    amb.last_ms = amb.t_sec = amb.act_t = plat_ms();
    amb.frames = amb.draw_us = amb.blit_us = 0;
    amb.touched = -1;
    amb.touch_until = 0;
}

static void amb_save_failed(uint32_t now);
static void amb_quiet_save(int say_it)
{
#if ZN_HUD
    if (amb_auto.on)
        return;
#endif
    if (amb.save_at) {
        if (amb.save_phase == 2)                   /* (already written, fading back in: save again right after fade-in) */
            amb.save_again |= (uint8_t)(say_it ? 2u : 1u);
        else
            amb.save_say |= (uint8_t)say_it;
        return;
    }
    if (amb.jw) {                                  /* (one under way: it says SAVED, and saves again after) */
        amb.jw_say |= (uint8_t)say_it;
        return;
    }
    if (!say_it && project_unchanged()) {          /* (an autosave of the project as saved: a knob at its end, a
                                                    * value turned and back; SAVE always writes) */
        ui.dirty = 0;
        return;
    }
    if (!project_can_save()) {                     /* (saves off this power-on: no breath for nothing) */
        amb_save_failed(plat_ms());
        return;
    }
    if (project_save_quick() && project_save_begin() == 0) {   /* the journal: a piece a frame (the lights
                                                    * scan between), no pause: no breath */
        ui.dirty = 0;                              /* (a change while it writes: dirty again, saved after) */
        amb.jw = 1;
        amb.jw_say = (uint8_t)say_it;
        return;
    }
    amb.save_at = plat_ms() | 1u;
    amb.save_phase = 1;
    amb.save_lvl = 1.0f;
    amb.save_say = (uint8_t)say_it;
    amb.save_again = 0;
}

/* the level for a point x (0..1) of the breath, even in decibels: -30 dB .. 0 (the level knob is squared) */
static int amb_save_level(float x)
{
    return (int)((float)proj.par[P_LEVEL] * fm_exp2f((x - 1.0f) * 2.4914f) + 0.5f);
}

static void amb_save_failed(uint32_t now)       /* a save took no write: the autosave waits, and after a few rests */
{
    if (amb.save_fails < 255u)
        amb.save_fails++;
    amb.save_retry = now + AMB_SAVE_RETRY_MS;
    say("Not saved", amb.save_fails >= AMB_SAVE_TRIES ? "autosave off" : "flash error");
}

static void amb_save_tick(uint32_t now, uint32_t dt)
{
    int32_t quiet;
#if ZN_HUD
    if (amb_auto.on)
        return;
#endif
    if (amb.jw) {                                  /* a journal save: its next piece */
        int r = project_save_step();
        if (r > 0)
            return;
        amb.jw = 0;
        if (r == 0) {
#if ZN_HUD
            hud.saves++;
#endif
            if (amb.jw_say && ui.dirty) {          /* (SAVE pressed while it wrote, a change since: that too,
                                                    * before SAVED) */
                amb_quiet_save(1);
                return;
            }
            if (amb.jw_say)
                say("Saved", 0);
            amb.save_fails = 0;
        } else {
            mark_dirty();                          /* (failed: the next save, as for a full journal) */
            amb_save_failed(now);
        }
        return;
    }
    if (amb.save_phase == 1) {                     /* fading out */
        amb.save_lvl -= (float)dt / (float)AMB_SAVE_OUT_MS;
        if (amb.save_lvl > 0.0f) {
            fm_set(P_LEVEL, amb_save_level(amb.save_lvl));
            return;
        }
        amb.save_lvl = 0.0f;
        if (!fm_set(P_LEVEL, 0))
            return;                                /* (dropped: nothing written under a sound still there) */
        amb.save_phase = 3;                        /* one more frame for the level to land at nothing */
        return;
    }
    if (amb.save_phase == 3) {                     /* silence: write (a full journal: a sector of it erased first) */
        int ok;
        if (!project_save_quick())
            project_reclaim();
        ok = project_save() == 0;
        amb.save_phase = 2;
        if (ok) {
            ui.dirty = 0;
#if ZN_HUD
            hud.saves++;
#endif
            if (amb.save_say)
                say("Saved", 0);
            amb.save_fails = 0;
        } else {
            amb_save_failed(now);
        }
        if (amb.demo_wait) {
            amb.demo_wait = 0;
            if (ok)
                amb_demo_set(1);
        }
        return;
    }
    if (amb.save_phase == 2) {                     /* fading back in */
        amb.save_lvl += (float)dt / (float)AMB_SAVE_IN_MS;
        if (amb.save_lvl < 1.0f) {
            fm_set(P_LEVEL, amb_save_level(amb.save_lvl));
            return;
        }
        if (!fm_set(P_LEVEL, amb_save_level(1.0f)))
            return;                                /* (dropped: the level, again the next frame) */
        amb.save_phase = 0;
        amb.save_at = 0;
        if (amb.save_again) {
            int say_it = (amb.save_again & 2u) != 0;
            amb.save_again = 0;
            amb_quiet_save(say_it);
            return;
        }
    }
    if (!ui.dirty)
        amb.scene_save = 0;
#if ZN_HUD
    if (amb_test.on)
        return;                                    /* (the settings to measure with: never saved) */
#endif
    if (amb.cf)
        return;                                    /* (a reset asking: no new save of its own; one under way ends) */
    if (amb.save_fails && (amb.save_fails >= AMB_SAVE_TRIES || (int32_t)(now - amb.save_retry) < 0))
        return;                                    /* (a failed save: wait, or none more this power-on) */
    if (amb.demo)
        return;                                    /* (the demo's turns are never saved: the player's wait for its end) */
    if ((int32_t)(now - amb.act_t) > 86400000)
        amb.act_t = now - 86400000u;               /* (a day quiet is quiet enough: never so long it reads as to come) */
    quiet = (int32_t)(now - amb.act_t);            /* (an input after now was read: not quiet yet) */
    if (ui.dirty && !project_save_quick() && !amb.stopped) {
        if (amb.defer_at != amb.act_t && quiet > (int32_t)AMB_AUTOSAVE_MS && !project_unchanged()) {
            amb.defer_at = amb.act_t;              /* a save now would erase (a breath in the music): it waits for */
            say("Not saved yet", "SAVE or stop");  /* a stop (PLAY, MIDI Stop) or SAVE; said again after each change */
        }
        return;
    }
    if (ui.dirty && !amb.save_at && quiet > (int32_t)(project_save_quick() ? AMB_AUTOSAVE_QUICK_MS : amb.stopped ?
                                                      AMB_STOP_SAVE_MS : AMB_AUTOSAVE_MS))
        amb_quiet_save(0);
    else if (amb.scene_save && !amb.save_at && project_save_quick() && quiet > (int32_t)AMB_SCENE_SAVE_MS)
        amb_quiet_save(0);                         /* the scene, soon: a power-off now still starts in it (no pause:
                                                    * the journal only; else the save above, as ever) */
}

/* the transport: the FM-1 starts stopped and waits for an outside sequencer's Start or Continue (midi_in), or PLAY;
 * MIDI's Stop, or PLAY again, holds the scene's own music, the picture going on (keys and MIDI in always play) */
static void amb_transport(int run)
{
    if ((run != 0) == !amb.stopped)
        return;
    amb.stopped = (uint8_t)!run;
    cd_hold(amb.stopped);
    if (run)
        say("Playing", "");
    else
        say("Stopped", "PLAY or MIDI Start");
}

/* a track left to MIDI or given back (CC 80 or 122 on its channel: midi_in), and its sound (Program Change), shown */
static void amb_track(int t, int scene)
{
    char a[8] = "Track 0";
    if (scene == !cd_left(t))
        return;
    cd_track(t, scene);
    a[6] = (char)('0' + t);
    say(a, scene ? "scene plays" : "MIDI only");
}
static void amb_sound(int t, uint32_t prog)        /* (t 0: the Play track, MIDI channel 1) */
{
    char a[8] = "Track 0", b[24];
    int v = prog < AMB_NPC ? (int)prog + 1 : 0;
    if (t <= 4) {
        if (amb_tsound_set(t ? t - 1 : AMB_PLAY, v))   /* (the Play track's every scene's, the mixer's Sound page this
                                                        * scene's: kept) */
            amb_midi_touch();
    } else
        fm_part_sound(t, v ? AMB_SOUND_SLOT[v - 1] : -1);
    a[6] = (char)('0' + t);
    amb_sound_full(v, b);
    say(t ? a : "Play", v ? b : "scene's own");
}

static void amb_midi_touch(void) { amb.act_t = plat_ms(); }   /* (the autosave waits for quiet) */

static void amb_regrow(int asked)                  /* asked: PLAY (says why not); else the scene's night */
{
    if (!amb.sc || !amb.sc->regrow || amb.fade_dir)
        return;
    (void)asked;
    amb.fade_dir = -1;
}

static void amb_fade_tick(uint32_t dt)
{
    if (!amb.fade_dir)
        return;
    r8_fade += amb.fade_dir * (int32_t)(dt * 256u / AMB_FADE_MS) + amb.fade_dir;
    if (r8_fade <= 0) {                            /* dark: the new picture, then back up */
        r8_fade = 0;
        amb.seed = amb_new_seed();
        amb.regrows++;
        amb.sc->regrow(amb.seed);
        amb.fade_dir = 1;
    } else if (r8_fade >= 256) {
        r8_fade = 256;
        amb.fade_dir = 0;
    }
}

/* the knobs where the pages show them (page * 4 + column -> the knob): Scene (Mood, Activity, Instrument, Space),
 * Blend (the layers' levels: Notes, Bass, Drone, Echo), Nature (Wind and its type, Water and its type), Music (the
 * scene's own two, Warmth, Tide), Key (16..19: the project's own, amb_key_turn), Tempo (20..22 and Phrase). The knobs
 * keep their numbers (the project and the moods hold them by number): only where they show is set here. 24: the
 * Bass level (a project's, amb_tempo_turn) */
static const uint8_t AMB_AT[SC_NPAGE * 4] = {0, 1, 2, 3, 4, AMB_K_BASSL, 5, 10, 6, 8, 7, 9, 12, 13, 11, 15,
                                             16, 17, 18, 19, 20, 21, 22, 14};
static int amb_knob_at(int p)
{
    return p >= 0 && p < SC_NPAGE * 4 ? AMB_AT[p] : p;
}
static int amb_knob_pos(int n)
{
    int p;
    for (p = 0; p < SC_NPAGE * 4; p++)
        if (amb_knob_at(p) == n)
            return p;
    return 0;
}

static const char *amb_page_name(int i)           /* a page's tab: the scene's name, then the pages' own */
{
    static const char *const PAGE[SC_NPAGE] = {0, "Blend", "Nature", "Music", "Key", "Tempo"};
    return i > 0 && i < SC_NPAGE ? PAGE[i] : amb.sc->name;
}

/* the screen in three (render8.c R8_STRIPS): the status bar along the top (amb_bar_draw), the scene, the knobs' card
 * at the foot (amb_card_draw). With the scene alone (HOME held, proj.bare) the bar and the card are empty */
#define AMB_BAR_H 24
#define AMB_VIEW_Y R8_VIEW_Y                    /* (24: the scene's 140 rows) */
#define AMB_VIEW_H R8_VIEW_H
#define AMB_CARD_Y 164
#define AMB_CARD_H 76
static int amb_ui_hidden(void) { return proj.bare; }
/* the knobs' card (their page, names and values) in its place, always but in the track mode and the menu (their own
 * whole screen) and with the scene alone */
static int amb_card(void) { return !(amb.edit || amb.menu || amb.fxm || amb.mix || amb_ui_hidden()); }

/* the screen moving (time, not frames: a slow frame only shows fewer steps): cards come in from the side a page or a
 * screen is on, one after the other; the lit tab and the bars glide after their values (amb_ui_tick, once a frame) */
#define AMB_AN_MS 170
static void amb_anim(int dir)
{
    amb.an_t = plat_ms();
    amb.an_dir = (int8_t)dir;
    amb.bjump = 1;
}
static int32_t amb_an_dx(int i)                    /* card i's offset now */
{
    int32_t t = (int32_t)(plat_ms() - amb.an_t) - i * 24, p;
    if (!amb.an_dir || t >= AMB_AN_MS)
        return 0;
    p = AMB_AN_MS - (t < 0 ? 0 : t);
    return amb.an_dir * 56 * p * p / (AMB_AN_MS * AMB_AN_MS);
}
static void amb_pill(int32_t x, int32_t y, int32_t w, int32_t h)   /* the page shown: an ink stroke (under its word) */
{
    amb.pt_x = (int16_t)x, amb.pt_w = (int16_t)w, amb.pt_y = (int16_t)y;
    if (amb.pl_y == y)
        x = amb.pl_x, w = amb.pl_w;
    cv_rect(x, y, w, h, K_TEXT);
}
/* the knob just turned: a short vermilion stroke under its column (the only warm mark on a card) */
static void amb_touch_mark(int32_t mid, int32_t y) { cv_rect(mid - 10, y, 20, 2, K_KOTO); }
static int32_t amb_bar(int i, int32_t v)           /* bar i, v of 1000: where to draw it */
{
    amb.bt[i] = (int16_t)v;
    if (amb.bjump)
        amb.bd[i] = (int16_t)v;
    return amb.bd[i];
}
static int16_t amb_glide(int16_t now, int16_t to)  /* half way a frame, and arriving */
{
    int d = to - now;
    return (int16_t)(now + (d + (d > 0) - (d < 0)) / 2);
}
static void amb_ui_tick(void)
{
    int i;
    if (amb.pl_y != amb.pt_y)
        amb.pl_y = amb.pt_y, amb.pl_x = amb.pt_x, amb.pl_w = amb.pt_w;
    else
        amb.pl_x = amb_glide(amb.pl_x, amb.pt_x), amb.pl_w = amb_glide(amb.pl_w, amb.pt_w);
    for (i = 0; i < AMB_NTRACK; i++)
        amb.bd[i] = amb_glide(amb.bd[i], amb.bt[i]);
    amb.bjump = 0;
}

static int amb_tab(int i, char *b)                 /* tab i's word (24 bytes): a page's; returns how many tabs */
{
    copy_str(b, amb_page_name(i), 23);
    return SC_NPAGE;
}

static void amb_etrack(int t)                       /* the track mode: track t (round), shown at once */
{
    amb.etrack = (uint8_t)((t % AMB_NTRACK + AMB_NTRACK) % AMB_NTRACK);
    if (amb.tpage >= amb_ntp(amb.etrack))
        amb.tpage = 0;
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}
static int amb_tp_empty(int t, int p)               /* track t's page p has no knob (an engine with nothing on Timbre) */
{
    int k;
    if (p != 2 && p != 3)
        return 0;
    for (k = 0; k < 4; k++)
        if (*amb_t_name(t, AMB_TPAGE[p][k]))
            return 0;
    return 1;
}
static void amb_tpage(int p)                        /* the track mode: page p (round); FX and SEL pass over an empty one,
                                                    * the numbers as they are (a page left empty under the player by a
                                                    * new sound stays shown: "No controls") */
{
    int n = amb_ntp(amb.etrack), d = p - (int)amb.tpage;
    p = (p + n) % n;
    if ((d == 1 || d == -1) && amb_tp_empty(amb.etrack, p))
        p = (p + d + n) % n;
    amb.tpage = (uint8_t)p;
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}
static void amb_mpage(int p)                        /* the global menu: page p (round) */
{
    amb.mpage = (uint8_t)((p + AMB_NMPAGE) % AMB_NMPAGE);
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}
static void amb_fxpage(int p)                       /* the FX mode: page p (round), shown at once */
{
    amb.fxpage = (uint8_t)((p + AMB_NFXPAGE) % AMB_NFXPAGE);
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}
static void amb_fx_turn(int k, int enc, int32_t e)  /* the FX mode: knob k, numbers stopping at either end */
{
    int i = AMB_FXPAGE[amb.fxpage % AMB_NFXPAGE][k];
    if (i == -2)
        return;
    if (i == AMB_FX_SPACE)
        knob_set(P_REVERB, proj.par[P_REVERB] + (int)accel(enc, e, 100));
    else if (i == AMB_FX_RV_TYPE || i == AMB_FX_DL_TYPE) {   /* (a list: one a detent, round) */
        int n = i == AMB_FX_RV_TYPE ? FM_RV_N : FM_DL_N;
        if (i == AMB_FX_RV_TYPE) {                 /* (the kind it leaves: shown while the engine passes over) */
            amb.rv_from = (int8_t)amb_fx(i);
            amb.rv_at = plat_ms();
        }
        amb_fx_put(i, (amb_fx(i) + (int)(e % n) + n) % n);
        amb_fx_apply(i);
    } else {
        int v = i == AMB_FX_FREEZE ? e > 0 : amb_fx(i) + (int)accel(enc, e, 100);
        amb_fx_put(i, v < 0 ? 0 : v > 100 ? 100 : v);
        amb_fx_apply(i);
    }
    mark_dirty();
    amb.touched = (int8_t)k;
    amb.touch_until = plat_ms() + 3000u;
    amb.act_t = plat_ms();
    amb.welcome_until = 0;
}

/* the mixer (ENV): the five tracks side by side on the whole screen, the track mode's own settings; six pages (FX the
 * one before, SEL the next): Level (the faders over the scenes' levels: a tick the scene's, a line what sounds),
 * Pan, Reverb, Delay (the sends), Nature (the scene's card's Nature knobs, four), Sound. K1..K4 hold the scene's
 * tracks, PRESETS the Play track */
#define AMB_NMXPAGE 6
#define AMB_MX_NATURE (-1)                         /* (the Nature page: the scene's own Nature knobs, as its card's) */
static const char *const AMB_MXPAGE_NAME[AMB_NMXPAGE] = {"Level", "Pan", "Reverb", "Delay", "Nature", "Sound"};
static const int8_t AMB_MXF[AMB_NMXPAGE] = {AMB_T_FADER, FM_TR_PAN, AMB_T_REVERB, AMB_T_DSEND, AMB_MX_NATURE, AMB_T_SOUND};
#define AMB_NATURE_AT 8                            /* (AMB_AT: the card's Nature page, its four knobs) */
static int amb_mx_level_page(void) { return AMB_MXF[amb.mxpage] == AMB_T_FADER; }
static void amb_answer_set(int on)                 /* the scene plays a phrase on the keys back (cd_answer) */
{
    proj.play[FM_TR_NOTES] = (int8_t)!!on;
    mark_dirty();
    say("Answer", on ? "on" : "off");
}
static void amb_sound_say(int t)                   /* the sound playing now, its whole name: "HIGH / MODAL WOOD" */
{
    char a[8], b[24];
    copy_str(a, AMB_TRACK_NAME[t], 7);
    amb_sound_full(amb_sound_now(t), b);
    say(a, b);
}
static void amb_two_words(const char *s, char *a, char *b)   /* a value split at its first space: two lines of a column */
{
    int i = 0;
    while (s[i] && s[i] != ' ' && i < 11) {
        a[i] = s[i];
        i++;
    }
    a[i] = 0;
    copy_str(b, s[i] == ' ' ? s + i + 1 : "", 11);
}
static void amb_mxpage(int p)
{
    amb.mxpage = (uint8_t)((p + AMB_NMXPAGE) % AMB_NMXPAGE);
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}
static void amb_turn(int n, int enc, int32_t e);
static void amb_mx_turn(int t, int enc, int32_t e)   /* (t: K1..K4 the scene's tracks, PRESETS Play: a knob each) */
{
    int f = AMB_MXF[amb.mxpage];
    if (f == AMB_MX_NATURE) {
        if (t == AMB_PLAY) {                       /* PRESETS: every scene's nature at once */
            int v = amb_natl() + (int)accel(enc, e, 100);
            char n[8];
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            proj.natl = (uint8_t)(v + 1);
            fm_bed_vol(v);
            mark_dirty();
            itoa_u((uint32_t)v, n);
            say("Nature all", n);
            return;
        }
        amb_turn(amb_knob_at(AMB_NATURE_AT + t), enc, e);
    } else if (f == AMB_T_SOUND) {
        amb_tsound_turn(t, e);
        amb_sound_say(t);
    } else
        amb_tr_set(t, f, amb_tr_get(t, f) + (int)(f == AMB_T_REVERB ? accel(enc, e, 100) : e));
    if (f != AMB_MX_NATURE)
        amb.mxt = (int8_t)t;                       /* (kept past the 3 s mark and the pages; the Nature knobs are no track's) */
    amb.touched = (int8_t)t;
    amb.touch_until = plat_ms() + 3000u;
    amb.act_t = plat_ms();
    amb.welcome_until = 0;
}

/* the Tempo page: BPM Off, then 40..200 (80 as made; out of Off at 80), Grid, Bassline (how often the bass moves: Slow,
 * Medium, Fast; saved 0 Medium, 1 Slow, 2 Fast); each scene its own */
static void amb_tempo_apply(void)
{
    const uint8_t *t = proj.tempo[amb_slot()];
    cd_tempo(amb_bpm(t), 1 << t[1]);
    cd_bass_mode(AMB_BASS_SPEED[proj.bass[amb_slot()]]);
}
static void amb_tempo_turn(int j, int enc, int32_t e)
{
    uint8_t *t = proj.tempo[amb_slot()];
    if (j == 0) {
        int b = amb_bpm(t), v = b ? b + (int)(enc >= 0 ? accel(enc, e, 160) : e) : e > 0 ? 80 : 0;
        v = v < 40 ? 0 : v > 200 ? 200 : v;
        t[0] = (uint8_t)(v == 80 ? 0 : v ? v : 1);
    } else if (j == 1)
        t[1] = (uint8_t)((t[1] + (int)e % 3 + 3) % 3);
    else if (j == 4) {                             /* (the Blend page's Bass level: the Notes' until turned) */
        int v = sc_bass_level(amb_slot(), amb.kv[4]) + (int)(enc >= 0 ? accel(enc, e, 100) : e);
        v = v < 0 ? 0 : v > 100 ? 100 : v;
        proj.bassl[amb_slot()] = (uint8_t)(v + 1);
        fm_part_level(4, v);
    } else if (j == 2) {                             /* (Slow, Medium, Fast: not round) */
        int k = AMB_BASS_SPEED[proj.bass[amb_slot()]] + (e > 0 ? 1 : -1);
        k = k < 0 ? 0 : k > 2 ? 2 : k;
        proj.bass[amb_slot()] = (uint8_t)(k == 1 ? 0 : k == 0 ? 1 : 2);
    }
    amb_tempo_apply();
}

static void amb_page(int p)                         /* a page of knobs, its bar shown at once */
{
    amb.page = (uint8_t)((p + SC_NPAGE) % SC_NPAGE);
    amb.touched = -1;
    amb.touch_until = plat_ms() + 3000u;
}

/* a scene's knob n turned e (enc: its encoder, for the speed-up; < 0 none): marked for 3 s if the page shown has it
 * (the page stays as it is, a whole screen too: SELECT and ALGORITHM turn theirs from anywhere) */
static void amb_turn(int n, int enc, int32_t e)
{
    if (n >= SC_NKNOB)
        amb_tempo_turn(n - SC_NKNOB, enc, e);
    else if (n >= SC_NUSED)
        amb_key_turn(n - SC_NUSED, e);             /* (the Key page: lists, one a detent, round) */
    else if (n == 0)
        amb_mood_turn(e);                          /* (the Mood: one a detent, round) */
    else {
        int16_t was[SC_NUSED];
        int j, moved = 0, m = amb_mood();
        for (j = 0; j < SC_NUSED; j++)
            was[j] = amb.kv[j];
        sc_knob_mul = enc >= 0 ? accel(enc, e, 100) / e : 1;   /* (a list turns one a detent whatever: sc_knob_wrap) */
        amb.sc->knob(n, e);
        sc_knob_mul = 1;
        for (j = 1; j < SC_NUSED; j++)
            moved |= j != 3 && amb.kv[j] != was[j];
        if (amb_card_fixed(n))                     /* (kept, not heard: where it is held) */
            say(n == 2 ? "Tone" : "Blend", n == 2 ? "Sound set in Mixer" : "level fixed in Mixer");
        if (moved) {                               /* a tweak: the mood the player's now (a word the first time) */
            amb.reset_m = -1;
            if (!amb_tweaked(m)) {
                proj.tweak[amb_slot()] |= (uint8_t)(1u << m);
                say(amb.sc->mood_name(m), "your own now");
                ui.msg_until = plat_ms() + 2000u;
            }
        }
    }
    if (n == AMB_K_BASSL && amb_card_fixed(n))
        say("Blend", "level fixed in Mixer");
    amb_kv_store();
    mark_dirty();                                  /* kept in the project: saved a few seconds after */
    if (!amb_full() && amb_knob_pos(n) / 4 == amb.page) {
        amb.touched = (int8_t)(amb_knob_pos(n) % 4);
        amb.touch_until = plat_ms() + 3000u;
    }
    amb.act_t = plat_ms();
    amb.welcome_until = 0;
}
/* SELECT, ALGORITHM: where the card doesn't show theirs (a whole screen, another page), a word for what moved; not over
 * a mood's first tweak's own ("your own now") */
static void amb_big_turn(int n, int enc, int32_t e)
{
    int first = n && !amb_tweaked(amb_mood());
    amb_turn(n, enc, e);
    if ((amb_full() || amb.page) && !(first && amb_tweaked(amb_mood()))) {
        char a[12], b[12];
        amb_knob_text(n, a, b);
        say(a, b);
    }
}

static void amb_button(int b)                      /* on release, unless the press was used */
{
    switch (b) {
    case B_SEQ:
        amb_answer_set(!proj.play[FM_TR_NOTES]);
        break;
    case B_FX:                                     /* the pages, as the buttons sit on the panel: FX (the left) the
                                                    * page before, round; with the card not shown (the scene alone),
                                                    * it shows it at the first page, the scene's. Tabs along the
                                                    * card show them all (EDIT: the track before) */
        if (amb.menu)
            amb_mpage(amb.mpage - 1);
        else if (amb.fxm)
            amb_fxpage(amb.fxpage - 1);
        else if (amb.mix)
            amb_mxpage(amb.mxpage - 1);
        else if (amb.edit)
            amb_tpage(amb.tpage - 1);
        else
            amb_page(amb_card() ? amb.page - 1 : 0);
        amb_anim(-1);
        break;
    case B_SEL:                                    /* SEL (the right) the next (with the card not shown: the first) */
        if (amb.menu)
            amb_mpage(amb.mpage + 1);
        else if (amb.fxm)
            amb_fxpage(amb.fxpage + 1);
        else if (amb.mix)
            amb_mxpage(amb.mxpage + 1);
        else if (amb.edit)
            amb_tpage(amb.tpage + 1);
        else
            amb_page(amb_card() ? amb.page + 1 : 0);
        amb_anim(1);
        break;
    case B_EDIT:                                   /* the track mode (from the mixer's track pages: the track last
                                                    * turned there), or the pages again */
        if (amb.reset_m >= 0) {                    /* (the Mood on its Reset: asks) */
            amb_cf_open(2, amb.reset_m);
            break;
        }
        if (amb.mix && AMB_MXF[amb.mxpage] != AMB_MX_NATURE && amb.mxt >= 0)
            amb.etrack = (uint8_t)amb.mxt;
        amb.menu = amb.mix = amb.fxm = 0;
        amb.edit = (uint8_t)!amb.edit;
        amb_etrack(amb.etrack);
        amb_anim(amb.edit ? 1 : -1);
        break;
    case B_LFO:                                    /* the FX mode: the scene's effects on the card, or the pages
                                                    * again */
        amb.fxm = (uint8_t)!amb.fxm;
        amb.edit = amb.menu = amb.mix = 0;
        amb_fxpage(amb.fxpage);
        amb_anim(amb.fxm ? 1 : -1);
        break;
    case B_ENV:                                    /* the mixer, or the pages again */
        amb.mix = (uint8_t)!amb.mix;
        amb.edit = amb.fxm = amb.menu = 0;
        amb_mxpage(amb.mxpage);
        amb_anim(amb.mix ? 1 : -1);
        break;
    case B_HOME:                                   /* the first screen, from anywhere: the scene and its first
                                                    * page, the card shown (held: the scene alone) */
        amb.edit = amb.fxm = amb.menu = amb.mix = 0;
        if (proj.bare) {
            proj.bare = 0;
            mark_dirty();
        }
        amb_page(0);
        amb_anim(-1);
        break;
    case B_PLAY:                                   /* the panel's transport: play, or stop (held: a new picture) */
        amb_transport(amb.stopped);
        break;
    case B_GLO:                                    /* the global menu (the screen, the bar, MIDI out), or the scene
                                                    * again */
        amb.menu = (uint8_t)!amb.menu;
        amb.edit = amb.fxm = amb.mix = 0;
        amb_mpage(amb.mpage);
        amb_anim(amb.menu ? 1 : -1);
        break;
    case B_SAVE:
        if (amb.demo || amb.demo_wait)
            amb_demo_set(0);                       /* (the demo's turns are never saved: it ends, and what plays is saved) */
        amb_quiet_save(1);
        break;
    default: break;
    }
}

#if ZN_HUD
static void amb_key_tap(int k)                     /* (a key from the computer, as ui.c's own: midi_in) */
{
    cd_kpress = (int8_t)k;
    amb.sc->key(k, 1);
    cd_kpress = -1;
}
/* Temporary, USB-only acceptance profiles. No project writes; a lost host restores in eight seconds. */
static void amb_auto_end(void)
{
    int i;
    if (!amb_auto.on) {
        amb_auto.state = 0;
        return;
    }
    midi_notes_off(0);
    fm_panic();
    if (amb.sc)
        amb.sc->leave();
    sc_tone_reset();
    proj = amb_auto.saved;
    project_apply();
    amb_theme(proj.theme);
    amb_midi_map();
    amb.fxbyp = amb_auto.fxbyp;
    amb.stopped = amb_auto.stopped;
    cd_mute = amb_auto.mute;
    cd_umute = amb_auto.umute;
    cd_upend = amb_auto.upend;
    for (i = 0; i < FM_NPART; i++)
        fm_part_mute(i, (cd_umute >> i & 1u) ? 1 : 0);
    cd_hold(amb.stopped);
    amb_enter();
    proj = amb_auto.saved;                        /* entering may fill lazy defaults: retain the original bytes */
    ui.dirty = amb_auto.dirty;
    amb.scene_save = amb_auto.scene_save;
    amb.act_t = plat_ms();
    amb_auto.on = amb_auto.state = 0;
    hud.remote = 0;
    hud.report = 0;
    say("Test", "settings restored");
}

static void amb_auto_report(void)
{
    int i, ghosts = 0;
    if (amb_index() == 5)
        for (i = 0; i < BB_NSN; i++)
            ghosts += bb.gh[i >> 3] >> (i & 7) & 1;
    hud_cc(18, 1);                                /* protocol version; older builds never send it */
    hud_cc(4, ui.dirty);
    hud_cc(5, amb.fxbyp);
    hud_cc(6, proj.kbd[2]);
    hud_cc(7, amb.stopped);
    hud_cc(8, (uint32_t)amb.kv[5]);
    hud_cc(9, (uint32_t)ghosts);
    hud_cc(10, (uint32_t)amb_mood());
    hud_cc(11, (uint32_t)AMB_BASS_SPEED[proj.bass[amb_slot()]]);
    hud_cc(3, (uint32_t)amb_bpm(proj.tempo[amb_slot()]) >> 7);
    hud_cc(12, (uint32_t)amb_bpm(proj.tempo[amb_slot()]) & 127u);
    hud_cc(13, proj.psound);
    hud_cc(14, proj.tsound[amb_slot()][3]);
    hud_cc(15, (uint32_t)amb.kv[10]);
    hud_cc(16, (uint32_t)amb_fx(AMB_FX_RV_TYPE));
    hud_cc(19, (uint32_t)amb_index());
    hud_cc(17, amb_auto.state);                   /* last: a complete status reply */
}

static void amb_auto_cmd(int v)
{
    int slot, i;
    if (v == 0) {
        amb_auto_end();
        return;
    }
    if (v == 1) {
        if (!amb_auto.on) {
            if (amb.jw || amb.save_at || amb.save_phase || amb.cf || amb.demo || amb_test.on ||
                amb.pre_to >= 0 || plat_buttons() || plat_keys()) {
                amb_auto.state = 127;             /* busy: do not take a snapshot during a pending save / gesture */
                return;
            }
            amb_auto.saved = proj;
            amb_auto.dirty = ui.dirty;
            amb_auto.scene_save = amb.scene_save;
            amb_auto.stopped = amb.stopped;
            amb_auto.mute = cd_mute;
            amb_auto.umute = cd_umute;
            amb_auto.upend = cd_upend;
            amb_auto.fxbyp = amb.fxbyp;
            amb_auto.on = amb_auto.state = 1;
        }
        amb_auto.ping = plat_ms();
        return;
    }
    if (!amb_auto.on || !(v == 2 || v == 3 || (v >= 10 && v < 10 + 2 * NSCENES)))
        return;
    amb_auto.ping = plat_ms();
    if (v == 3) {
        if (amb_auto.state != 2)
            return;
        amb_mood_set(3);                          /* Snow -> Cranes: retain the airborne flakes */
    } else {
        midi_notes_off(0);
        fm_panic();
        amb.sc->leave();
        sc_tone_reset();
        project_defaults();                      /* deterministic trial, only in RAM */
        proj.par[P_LEVEL] = amb_auto.saved.par[P_LEVEL];
        proj.scene = (uint8_t)(v == 2 ? 5 : (v - 10) / 2);
        proj.par[P_MIDI_OUT] = 0;                 /* do not drive other instruments during a trial */
        proj.mout[0] = AMB_MS_OFF;
        slot = amb_slot();
        if (v == 2)
            proj.mood[slot] = 4;
        else {
            proj.tsound[slot][3] = 36;             /* Soft Bass: existing append-only sound IDs */
            proj.psound = 35;                     /* Tine */
            proj.bass[slot] = 1;                  /* Slow, 80 BPM (default tempo encoding) */
            proj.bassl[slot] = 61;
            proj.kbd[2] = 4;                      /* seventh chord: four notes from one white key */
        }
        project_apply();
        amb_theme(proj.theme);
        amb_midi_map();
        amb.fxbyp = cd_mute = cd_umute = cd_upend = 0;
        for (i = 0; i < FM_NPART; i++)
            fm_part_mute(i, 0);
        amb.stopped = 0;
        cd_hold(0);
        amb_enter();
        if (v != 2) {
            amb.kv[5] = 40;                       /* Drone */
            amb.kv[10] = 40;                      /* Echo */
            amb.sc->knob(5, 0);
            amb.sc->knob(10, 0);
            amb_fx_put(AMB_FX_RV_TYPE, v & 1 ? FM_RV_SHIMMER : FM_RV_PLATE);
            amb_fx_put(AMB_FX_DL_MIX, v & 1 ? 60 : 0);
            amb_fx_put(AMB_FX_CH_MIX, v & 1 ? 60 : 0);
            for (i = 0; i < AMB_NFX; i++)
                amb_fx_apply(i);
        }
        ui.dirty = amb.scene_save = 0;
    }
    amb_auto.state = (uint8_t)v;
}

/* the testing builds' tools, SAVE held with a button (their buttons are the pages now): EDIT the load
 * readout (REC alone too), SEQ the CPU peak cleared */
static void amb_tool(int b)
{
    switch (b) {
    case B_EDIT:                                   /* the load readout over the scene, or not */
        hud.show = (uint8_t)!hud.show;             /* (every frame is drawn whole: nothing to clear) */
        break;
    case B_SEQ:
        hud.peak = 0;
        plat_cpu_max_reset();
        say("CPU peak", "cleared");
        break;
    default: break;
    }
}
#endif

static void amb_input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    int asked;
#if ZN_HUD
    if (amb_auto.on) {
        if (plat_ms() - amb_auto.ping >= 8000u || ((btn & ~ui.btn) & ((1u << B_HOME) | (1u << B_PLAY))))
            amb_auto_end();
        ui.btn = btn;
        ui.btn_used |= btn;                       /* a press taken by the trial: no hold or release action after it */
        ui.keys = keys;
        for (i = 0; i < NE; i++)
            (void)plat_enc((int)i);
        midi_in();
        return;
    }
#endif
    amb_cf_tick();
    asked = amb.cf;
    if (!amb.mix)
        amb.mxt = -1;                              /* (the mixer shut: opened again, no track turned yet) */
    if ((keys & ~ui.keys) || (btn & ~ui.btn))
        amb.welcome_until = 0;                     /* (a new press puts the welcome card away; not SAVE still held) */
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u)
        {
            if (keys >> i & 1u && amb_mute_mode()) {   /* (a key taken for a mute, its release too) */
                int t;
                ui.kmute |= 1u << i;
                for (t = 0; t < AMB_NTRACK; t++)
                    if (WHITE_K[t] == i)
                        cd_mute_tap(amb_tpart(t), amb_mute_mode() == 2);
                for (t = 0; t < AMB_NBYP; t++)
                    if (BLACK_K[t] == i && amb_mute_mode() == 1)
                        amb_byp_tap(t);
            }
            if (ui.kmute >> i & 1u) {
                if (!(keys >> i & 1u))
                    ui.kmute &= ~(1u << i);
                continue;
            }
            cd_kpress = (int8_t)i;
            amb.sc->key((int)i, (int)(keys >> i & 1u));
            cd_kpress = -1;
        }
    if (ch || btn != ui.btn || btn)
        amb.act_t = plat_ms();
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.btn_cf &= ~m;
            if (amb.cf) {                          /* a reset asking: EDIT (let go again) its yes, any other its no */
                if (i == B_EDIT) {
                    ui.edit_t = plat_ms();
                    continue;
                }
                amb_cf_no();
                if (i == B_OCTDN || i == B_OCTUP) {
                    ui.oct_role[i == B_OCTUP] = 2; /* (no octave; both held is still update mode's) */
                    continue;
                }
                if (i != B_PLAY) {                 /* (PLAY: then its own; the others nothing more) */
                    ui.btn_used |= m;
                    ui.btn_cf |= m;
                    if (i == B_SAVE)
                        ui.save_t = plat_ms();
                    continue;
                }
            }
            if (i == B_OCTDN || i == B_OCTUP)
                oct_press(i == B_OCTUP);           /* the octave of the scene's notes; both held: reserved */
            else if (i == B_HOME)
                ui.home_t = plat_ms();
            else if (i == B_PLAY) {
                ui.play_t = plat_ms();
                if ((btn >> B_HOME & 1u) && !(ui.btn_cf >> B_HOME & 1u) && !amb_full()) {   /* HOME held + PLAY, on the first screen: the demo on or
                                                              * off (neither button's own then, nor their holds) */
                    ui.btn_used |= (1u << B_HOME) | (1u << B_PLAY);
                    amb_demo_set(!(amb.demo || amb.demo_wait));
                }
            }
            else if (i == B_SAVE)
                ui.save_t = plat_ms();
            else if (i == B_EDIT)
                ui.edit_t = plat_ms();
        } else if (i == B_OCTDN || i == B_OCTUP) {
            oct_release(i == B_OCTUP);
        } else if (!(ui.btn_used & m)) {
            if (amb.cf) {                          /* (EDIT's alone gets here: short, SAVE let go: yes; long: no) */
                if (i == B_EDIT && plat_ms() - ui.edit_t > HOME_HOLD_MS)
                    amb_cf_no();
                else if (i == B_EDIT && !(btn >> B_SAVE & 1u))
                    amb_cf_yes();
                continue;
            }
#if ZN_HUD
            if ((btn >> B_SAVE & 1u) && i != B_SAVE) {   /* SAVE held: a testing tool, not the button's own */
                ui.btn_used |= 1u << B_SAVE;           /* (no save on SAVE's release, no reset count) */
                ui.save_t = plat_ms();
                amb_tool((int)i);
                continue;
            }
#endif
            amb_button((int)i);
        }
    }
    if (home_held()) {                             /* HOME held: the scene alone, from any screen, or the card kept */
        proj.bare = (uint8_t)(amb_full() || !proj.bare);
        amb.edit = amb.fxm = amb.menu = amb.mix = 0;
        amb.touch_until = 0;
        mark_dirty();
        say("Scene alone", proj.bare ? "on" : "off");
    }
    if (play_held())
        amb_regrow(1);
    if (amb.edit && !amb.cf && held_long(B_EDIT, ui.edit_t)) {   /* the track mode, EDIT held: its sound as made? */
        if (amb_tr_edited(amb.etrack))
            amb_cf_open(3, amb.etrack);
        else
            say(AMB_TRACK_NAME[amb.etrack], "nothing to restore");
    }
    save_hold();
    midi_in();
    if (asked) {                                   /* (a reset asking, or just answered: the knobs' turns let go) */
        for (i = 0; i < 4; i++)
            (void)plat_enc(EN_K1 + (int)i);
        (void)plat_enc(EN_SELECT);
        (void)plat_enc(EN_ALGO);
        (void)plat_enc(EN_PRESET);
        return;
    }
    if ((e = plat_enc(EN_SELECT)) != 0)            /* (SELECT Activity, ALGORITHM the */
        amb_big_turn(1, EN_SELECT, e);             /* Mood, from any page; the key and scale come with the mood) */
    if ((e = sel_step(EN_ALGO)) != 0)
        amb_big_turn(0, -1, e);
    /* PRESETS: a click only shows the next scene's
     * name, the one playing goes on; half a second after the last click it switches to the one shown. Clicks that
     * came in while a scene was loading (it takes a moment), and for a little after, are let go: one click is one
     * scene */
    e = sel_step(EN_PRESET);
    if (e != 0 && amb.edit)                         /* (the track mode: PRESETS turns the tracks) */
    {
        amb_etrack(amb.etrack + (int)e);
        amb_anim(e > 0 ? 1 : -1);
    } else if (e != 0 && amb.mix) {                   /* (the mixer: PRESETS the fifth knob, the Play track) */
        amb_mx_turn(AMB_PLAY, EN_PRESET, e);
    } else if (e != 0 && (amb.fxm || amb.menu)) {     /* (the effects, the global menu: their pages; the scene stays) */
        int d = e > 0 ? 1 : -1;
        if (amb.fxm)
            amb_fxpage(amb.fxpage + d);
        else
            amb_mpage(amb.mpage + d);
        amb_anim(d);
    }
    else if (e != 0 && NSCENES > 1 && (int32_t)(plat_ms() - amb.pre_quiet) >= 0) {
        int from = amb.pre_to >= 0 ? amb.pre_to : amb_index();
        amb.pre_to = (int8_t)((from + (e > 0 ? 1 : NSCENES - 1)) % NSCENES);
        amb.pre_at = plat_ms();
        amb.welcome_until = 0;
        amb.act_t = plat_ms();
        say("Scene", SCENES[amb.pre_to]->name);
    }
    if (amb_full())
        amb.pre_to = -1;                           /* (the scene changes on the first screen only) */
    if (amb.pre_to >= 0 && plat_ms() - amb.pre_at >= AMB_PRESET_MS) {
        if (amb.pre_to != amb_index()) {
            amb.sc->leave();
            sc_tone_reset();
            proj.scene = (uint8_t)amb.pre_to;
            mark_dirty();
            amb.scene_save = 1;
            amb_enter();
            say("Scene", amb.sc->name);
            (void)plat_enc(EN_PRESET);             /* (what came in while it loaded: let go) */
            amb.pre_quiet = plat_ms() + AMB_PRESET_QUIET_MS;
        }
        amb.pre_to = -1;
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            if (amb.menu)
                amb_menu_turn((int)i, e);
            else if (amb.fxm)
                amb_fx_turn((int)i, EN_K1 + (int)i, e);
            else if (amb.mix)
                amb_mx_turn((int)i, EN_K1 + (int)i, e);
            else if (amb.edit)
                amb_tr_turn((int)i, EN_K1 + (int)i, e);
            else
                amb_turn(amb_knob_at(amb.page * 4 + (int)i), EN_K1 + (int)i, e);
        }
}

static int amb_hits(int32_t sy, int32_t sh, int32_t y, int32_t h) { return y < sy + sh && sy < y + h; }

/* the battery (shown when asked, unobtrusive; warned when low). Its reading (plat_battery_raw) to a percentage
 * along a Li-ion cell's curve (its voltage falls slowly through the middle, quickly at either end), the readings
 * scaled from ZN_BATT_FULL, the reading when the charger shows full (green): 626 on the FM-1 (it showed 79 % with the
 * guess before, 527 .. 652). The empty end is still a guess (3.4 V on the same scale) */
#define ZN_BATT_FULL 626
static int amb_batt_pct(void)
{
    static const uint16_t MV[11] = {4200, 4100, 4000, 3900, 3800, 3750, 3700, 3650, 3600, 3500, 3400};
    static const uint8_t PCT[11] = {100, 90, 78, 65, 50, 40, 28, 18, 10, 4, 0};
    int32_t raw = plat_battery_raw(), mv, i;
    if (raw < 0)
        return -1;
    mv = raw * 4200 / ZN_BATT_FULL;                /* (as millivolts of the cell) */
    if (mv >= MV[0])
        return 100;
    for (i = 1; i < 11; i++)
        if (mv >= MV[i])
            return PCT[i] + (int)((mv - MV[i]) * (PCT[i - 1] - PCT[i]) / (MV[i - 1] - MV[i]));
    return 0;
}

/* the track mode's whole screen (in the strip [sy, sy + sh) render8 asks for): the tracks along the top (the one shown
 * lit), its name and sound, the pages (the one shown lit), and the four knobs as they sit on the panel, each with its
 * name, its value and where it sits between its ends */
/* a name on a track card: 13 px, else 11 (54 px; the host's textfit) */
static const felucca_font_t *amb_tname_font(const char *n) { return text_w(&FONT_S, n) <= 54 ? &FONT_S : &FONT_XS; }
/* a value on a track card (53 px): a number ("+12", "100", "L7") in 16 px, a word in 13 px, else 11 */
static const felucca_font_t *amb_tval_font(const char *v)
{
    int num = (v[0] >= '0' && v[0] <= '9') || ((v[0] == '+' || v[0] == '-' || v[0] == 'L' || v[0] == 'R') && v[1] >= '0' && v[1] <= '9');
    if (num && text_w(&FONT_M, v) <= 53)
        return &FONT_M;
    return text_w(&FONT_S, v) <= 53 ? &FONT_S : &FONT_XS;
}
/* knob i's column on a whole screen (the track mode, the menu) as it sits on the panel, no box: its name, its value,
 * and (num) where x sits between lo and hi, a bar from the low end or from 0 either side; just turned: a stroke under */
static const char *amb_kc_tag;                      /* the next amb_kcard's foot, not its knob's "K2" (once) */
static void amb_kcard(int i, const char *n, const char *v, int num, int x, int lo, int hi)
{
    int on = i == amb.touched;
    int32_t cx = 3 + i * 59 + amb_an_dx(i), mid = cx + 28, bx = mid - 21, p, z;
    const felucca_font_t *ft = amb_tval_font(v);
    char k[3] = {'K', (char)('1' + i), 0};
    text_c(mid, 113, amb_tname_font(n), n, on ? K_TEXT : K_DIM);
    text_c(mid, 162 - ft->h / 2, ft, v, K_TEXT);
    if (num) {
        p = bx + 42 * amb_bar(i, 1000 * (x - lo) / (hi - lo)) / 1000;
        z = lo < 0 ? bx + 42 * -lo / (hi - lo) : bx;
        cv_rect(bx, 199, 44, 1, K_PANEL);
        cv_rect(p < z ? p : z, 197, (p < z ? z - p : p - z) + 2, 5, K_TEXT);
        if (lo < 0)
            cv_rect(z, 193, 2, 13, K_TEXT);
    }
    text_c(mid, 213, &FONT_XS, amb_kc_tag ? amb_kc_tag : k, K_DIM);
    amb_kc_tag = 0;
    if (on)
        amb_touch_mark(mid, 229);
}
static void amb_page_pos(int lit, int n)            /* a whole screen's page: "3/6" at the right of its title */
{
    char b[6];
    itoa_u((uint32_t)lit + 1u, b);
    b[1] = '/';
    itoa_u((uint32_t)n, b + 2);
    cv_text(228 - text_w(&FONT_XS, b), 38, &FONT_XS, b, K_DIM);
}
static void amb_tr_draw(int32_t sy, int32_t sh)
{
    int t = amb.etrack, i;
    char v[56];
    cv_rect(0, sy, 240, sh, K_BG);
    if (amb_hits(sy, sh, 4, 24))
        for (i = 0; i < AMB_NTRACK; i++) {
            int32_t x = 5 + i * 46;
            if (i == t)
                cv_rect(x + 6, 21, 32, 2, K_TEXT);
            text_c(x + 22, 8, &FONT_XS, AMB_TRACK_NAME[i], i == t ? K_TEXT : K_DIM);
        }
    if (amb_hits(sy, sh, 32, 46)) {
        char snd[24];
        int32_t x = cv_text(12 + amb_an_dx(0) / 2, 33, &FONT_S, AMB_TRACK_NAME[t], K_TEXT) + 10;
        amb_sound_full(amb_sound_now(t), snd);
        cv_text(x, 33, &FONT_S, snd, K_DIM);
        amb_page_pos(amb.tpage, amb_ntp(t));
        {                                          /* (its MIDI channel: the global menu's) */
            int e = 0;
            copy_str(v, t == AMB_PLAY ? "All scenes: keys, MIDI not ch " : amb.sc->name, 30);
            while (v[e])                            /* (the Play track: every scene's; MIDI in on any channel but the
                                                    * tracks' five plays it. Play Ch is Multi's out) */
                e++;
            if (t != AMB_PLAY) {
                copy_str(v + e, " - MIDI ", 9);
                e += 8;
            }
            itoa_u((uint32_t)(t == AMB_PLAY ? amb_tch() : amb_tch() + t), v + e);
            while (v[e])
                e++;
            if (t == AMB_PLAY) {
                v[e++] = '-';
                itoa_u((uint32_t)amb_tch() + 4u, v + e);
                while (v[e])
                    e++;
                if (amb_tr_edited(t))               /* (its sound not as its instrument has it: EDIT held asks) */
                    copy_str(v + e, " - Edited", 9);
            } else
                copy_str(v + e, amb_tr_edited(t) ? " - Edited (hold EDIT)" : " - EDIT to close", 21);
        }
        cv_text(12 + amb_an_dx(0) / 2, 61, &FONT_XS, v, K_DIM);
    }
    if (amb_hits(sy, sh, 82, 21)) {
        char tb[8][12];
        int32_t sum = 0, pad, x = 6, cut;
        for (cut = 11; cut >= 3; cut -= cut == 5 ? 2 : 1) {   /* (too wide: the others' words cut short, the page shown
                                                    * whole; never to four: "Anal") */
            for (sum = 0, i = 0; i < amb_ntp(t); i++) {
                copy_str(tb[i], amb_tpage_name(t, i), i == amb.tpage ? 11 : cut);
                sum += text_w(&FONT_XS, tb[i]);
            }
            if (sum <= 228 - 4 * amb_ntp(t))
                break;
        }
        pad = (228 - sum) / amb_ntp(t);
        for (i = 0; i < amb_ntp(t); i++) {
            int32_t w = text_w(&FONT_XS, tb[i]) + pad;
            if (i == amb.tpage)
                amb_pill(x + pad / 2, 100, w - pad, 2);
            text_c(x + w / 2, 85, &FONT_XS, tb[i], i == amb.tpage ? K_TEXT : amb_tp_empty(t, i) ? K_PANEL : K_DIM);
            x += w;                                 /* (a page with no knob: faint, FX and SEL pass over it) */
        }
    }
    if (amb_hits(sy, sh, 108, 128) && amb_tp_empty(t, amb.tpage))
        text_c(120, 155, &FONT_S, "No controls", K_DIM);
    else if (amb_hits(sy, sh, 108, 128))
        for (i = 0; i < 4; i++) {
            int f = amb_tf(i);
            const char *n = amb_t_name(t, f);
            amb_tr_text(t, f, v);
            amb_kcard(i, n, v, f != AMB_T_SOUND && f != FM_TR_WAVE && f != FM_TR_SCALE && f != FM_TR_PIC && *n && f < AMB_T_KLAY,
                      amb_tr_get(t, f), amb_t_lo(t, f), amb_t_hi(t, f));
            if (f == AMB_T_SOUND && !amb_tsound(t)) {
                int mid = 31 + i * 59 + amb_an_dx(i), len = 1;
                const char *sound = AMB_SOUND_VAL[amb_sound_now(t)];
                v[0] = '(';
                while (*sound)
                    v[len++] = *sound++;
                v[len++] = ')';
                v[len] = 0;
                if (text_w(&FONT_XS, v) <= 53)
                    text_c(mid, 181, &FONT_XS, v, K_DIM);
                else {
                    char words[2][12];
                    amb_two_words(v, words[0], words[1]);
                    text_c(mid, 181, &FONT_XS, words[0], K_DIM);
                    text_c(mid, 194, &FONT_XS, words[1], K_DIM);
                }
            }
        }
}

/* the global menu's whole screen (as the track mode's): its name, the pages (the one shown lit), the four knobs */
/* a whole screen's head (the global menu, the effects, the mixer): its name, a line under it, the pages (the one shown
 * lit, as wide as their names: the track mode's tabs) */
static void amb_full_top(int32_t sy, int32_t sh, const char *name, const char *sub, const char *const *pg, int n, int lit)
{
    int i;
    cv_rect(0, sy, 240, sh, K_BG);
    if (amb_hits(sy, sh, 32, 46)) {
        char t[24];
        int e = 0;
        copy_str(t, name, 10);
        while (t[e])
            e++;
        copy_str(t + e, " - ", 3);
        copy_str(t + e + 3, pg[lit], 10);
        cv_text(12 + amb_an_dx(0) / 2, 33, &FONT_S, t, K_TEXT);
        cv_text(12 + amb_an_dx(0) / 2, 61, &FONT_XS, sub, K_DIM);
        amb_page_pos(lit, n);
    }
    if (amb_hits(sy, sh, 82, 21)) {
        int32_t sum = 0, pad, x = 6;
        for (i = 0; i < n; i++)
            sum += text_w(&FONT_XS, pg[i]);
        pad = (228 - sum) / n;
        for (i = 0; i < n; i++) {
            int32_t w = text_w(&FONT_XS, pg[i]) + pad;
            if (i == lit)
                amb_pill(x + pad / 2, 100, w - pad, 2);
            text_c(x + w / 2, 85, &FONT_XS, pg[i], i == lit ? K_TEXT : K_DIM);
            x += w;
        }
    }
}
static int amb_card_num(int k, const char *v, int *x);
static void amb_fx_draw(int32_t sy, int32_t sh)     /* the FX mode's whole screen */
{
    char sub[48];
    int i, e = 0;
    if (amb_fx_byp_page(sub)) {                    /* (why a turn is not heard: bypassed, and where to undo it) */
        if (amb.fxpage == AMB_NFXPAGE - 1)         /* (Drift moves them all: five names would not fit the line) */
            copy_str(sub, "Effects ", 8);
        while (sub[e])
            e++;
        copy_str(sub + e, "bypassed: HOME, ARP + key", 26);
    } else {
        copy_str(sub, amb.sc->name, 15);
        while (sub[e])
            e++;
        copy_str(sub + e, " - LFO to close", 16);
    }
    amb_full_top(sy, sh, "Effects", sub, AMB_FXPAGE_NAME, AMB_NFXPAGE, amb.fxpage);
    if (amb_hits(sy, sh, 108, 128))
        for (i = 0; i < 4; i++) {
            char n[12], v[12];
            int x, num;
            amb_fx_text(i, n, v);
            if (!n[0])
                continue;
            num = amb_card_num(i, v, &x);
            if (AMB_FXPAGE[amb.fxpage % AMB_NFXPAGE][i] == AMB_FX_SPACE)
                amb_kc_tag = "K2 all scenes";       /* (the one knob here that is every scene's) */
            amb_kcard(i, n, v, num, x, 0, 100);
            if (AMB_FXPAGE[amb.fxpage % AMB_NFXPAGE][i] == AMB_FX_RV_TYPE && amb.rv_at &&
                plat_ms() - amb.rv_at < AMB_RV_SHOW_MS) {   /* the kind it came from, the pass a short bar */
                char w[16] = "from ";
                int32_t mid = 3 + i * 59 + amb_an_dx(i) + 28, p = (int32_t)(42u * (plat_ms() - amb.rv_at) / AMB_RV_SHOW_MS);
                copy_str(w + 5, AMB_RV_NAME[amb.rv_from % FM_RV_N], 10);
                text_c(mid, 180, &FONT_XS, w, K_DIM);
                cv_rect(mid - 21, 199, 44, 1, K_PANEL);
                cv_rect(mid - 21, 198, p, 3, K_TEXT);
            }
        }
}
static void amb_mx_draw(int32_t sy, int32_t sh)     /* the mixer's whole screen: the tracks side by side */
{
    int i;
    char hint[40] = "PRESETS: all scenes ";
    if (AMB_MXF[amb.mxpage] == AMB_MX_NATURE)
        itoa_u((uint32_t)amb_natl(), hint + 20);
    amb_full_top(sy, sh, "Mixer", AMB_MXF[amb.mxpage] == AMB_MX_NATURE ? hint
                 : amb_mx_level_page() ? "Dim: the scene's level. Play: all scenes" : "PRESETS: Play, all scenes - ENV closes",
                 AMB_MXPAGE_NAME, AMB_NMXPAGE, amb.mxpage);
    if (!amb_hits(sy, sh, 108, 128))
        return;
    if (AMB_MXF[amb.mxpage] == AMB_MX_NATURE) {    /* the scene's Nature knobs, four cards as the menu's */
        for (i = 0; i < 4; i++) {
            char n[12], v[12];
            int k = amb_knob_at(AMB_NATURE_AT + i), num;
            amb_knob_text(k, n, v);
            num = k < SC_NUSED && v[0] >= '0' && v[0] <= '9';
            amb_kcard(i, n, v, num, num ? amb.kv[k] : 0, 0, 100);
        }
        return;
    }
    for (i = 0; i < AMB_NTRACK; i++) {
        int f = AMB_MXF[amb.mxpage], on = i == amb.touched, ans = i == AMB_PLAY && f == FM_TR_NOTES;
        int32_t cx = 5 + i * 46 + amb_an_dx(i), mid = cx + 22;
        char v[12], ks[3] = {'K', (char)('1' + i), 0};
        if (on)
            amb_touch_mark(mid, 229);
        if (i == AMB_PLAY)                          /* (PRESETS' column, not a knob's: a rule before it) */
            cv_rect(cx - 2, 112, 1, 112, K_PANEL);
        text_c(mid, 113, &FONT_XS, AMB_TRACK_NAME[i], on || i == amb.mxt ? K_TEXT : K_DIM);   /* (in ink: EDIT's) */
        if (ans)
            copy_str(v, proj.play[FM_TR_NOTES] ? "On" : "Off", 11);
        else
            amb_tr_text(i, f, v);
        if (f == AMB_T_SOUND) {                     /* (a column is narrow: two lines) */
            char w[2][12];
            amb_two_words(v, w[0], w[1]);
            text_c(mid, w[1][0] ? 150 : 160, &FONT_XS, w[0], K_TEXT);
            if (w[1][0])
                text_c(mid, 164, &FONT_XS, w[1], K_TEXT);
        } else if (f == FM_TR_NOTES)
            text_c(mid, 160, &FONT_XS, v, K_TEXT);
        else {
            int lo = amb_t_lo(i, f), hi = amb_t_hi(i, f), x = amb_tr_get(i, f);
            int32_t p = 190 - 58 * amb_bar(i, 1000 * (x - lo) / (hi - lo)) / 1000, z = lo < 0 ? 190 - 58 * -lo / (hi - lo) : 190;
            cv_rect(mid, 132, 1, 60, K_PANEL);
            cv_rect(mid - 4, p < z ? p : z, 9, (p < z ? z - p : p - z) + 2, K_TEXT);
            if (lo < 0)
                cv_rect(mid - 9, z, 18, 2, K_TEXT);
            if (f == AMB_T_FADER) {                 /* the scene's own level: a tick; what sounds now: a line */
                int part = amb_tpart(i), m = (int)(fm_part_meter[part] * (100.0f / 0.18f));
                int32_t ty = 190 - 58 * fm_part_level_set[part] / 100;
                cv_rect(mid - 10, ty, 20, 1, K_KOTO);
                m = m > 100 ? 100 : m;
                if (m > 0)
                    cv_rect(mid + 9, 190 - 58 * m / 100, 2, 58 * m / 100 + 2, K_KOTO);
            }
            text_c(mid, 196, &FONT_XS, v, f == AMB_T_FADER && !*amb_fadp(i) ? K_DIM : K_TEXT);   /* (dim: following
                                                    * the scene's level, the Blend page's; ink: fixed here) */
        }
        {                                           /* the column's foot: its knob, or why it is not heard */
            char st[8] = "Trim";
            int m = amb_mx_state(i);
            if (m == 3)
                amb_signed(amb_ted(i, FM_ED_LEVEL), st + 4);
            text_c(mid, 213, &FONT_XS, m == 1 ? "Mute" : m == 2 ? "Next" : m == 4 ? "MIDI" : m == 3 ? st
                                       : i == AMB_PLAY ? "PRESETS" : ks, m ? K_TEXT : K_DIM);
        }
    }
}
static void amb_menu_draw(int32_t sy, int32_t sh)
{
    int i;
    amb_full_top(sy, sh, "Global", amb.mpage == 1 ? "Play Ch: Multi's out. Other ch play Play" : APP_NAME " " FM_VERSION " - GLO to close",
                 AMB_MPAGE_NAME, AMB_NMPAGE, amb.mpage);
    if (amb_hits(sy, sh, 108, 128))
        for (i = 0; i < 4; i++) {
            int f = amb_menu_f(i);
            char v[8];
            amb_menu_val(i, v);
            if (f == AM_MCH && amb_msend() == AMB_MS_MULTI)
                amb_kc_tag = "MIDI In";             /* (read only here: MIDI In's Track Ch) */
            amb_kcard(i, amb_menu_name(i), v, f == AM_PLAYCH || f == AM_TRACKCH,
                      f == AM_PLAYCH ? amb_pch() : amb_tch(), 1, f == AM_PLAYCH ? 16 : 12);
        }
}

/* whether the UI is drawn on rows [sy, sy + sh) now (render8.c r8_blit: a UI strip always; a scene strip only under
 * the HUD) */
static int amb_over(int32_t sy, int32_t sh)
{
    if (r8_ui_only || sy < AMB_VIEW_Y || sy >= AMB_VIEW_Y + AMB_VIEW_H)
        return 1;                                  /* (the bar, the card; the track mode the whole screen) */
#if ZN_HUD
    return hud.show && amb_hits(sy, sh, AMB_VIEW_Y, 50);
#else
    (void)sh;
    return 0;
#endif
}

/* before a time to come (0: none): the wrap of the ms count (49.7 days on) taken in */
static int amb_before(uint32_t *until)
{
    if (*until && (int32_t)(plat_ms() - *until) >= 0)
        *until = 0;                                /* (gone: or 24.8 days on it would read as to come again) */
    return *until != 0;
}
static int amb_bar_msg(void) { return amb_before(&ui.msg_until) && ui.msg[0][0]; }   /* a message on the bar now */

/* a message, one sentence in ink from the left ("High: Modal Wood"), a short vermilion stroke before it, on the row y */
static void amb_msg_line(int32_t cy)
{
    const felucca_font_t *f = &FONT_S;
    char t[52];
    int e = 0;
    copy_str(t, ui.msg[0], 23);
    while (t[e])
        e++;
    if (ui.msg[1][0]) {
        copy_str(t + e, ": ", 2);
        copy_str(t + e + 2, ui.msg[1], 23);
    }
    if (text_w(f, t) > 220)
        f = &FONT_XS;
    cv_rect(6, cy - 6, 3, 12, K_KOTO);
    cv_text(14, cy - f->h / 2, f, t, K_TEXT);
}

/* the key and scale playing now, as the Key page names them ("C Pyeongjo"): the scale's first note (white key 0) and
 * the conductor's scale (each scale, tuning.h SC_*, where the Key page lists it: AMB_KEYS[13 + its place]) */
static const uint8_t AMB_SCALE_POS[SC_N] = {8, 10, 9, 1, 3, 4, 5, 6, 2, 7, 11, 12, 13, 14, 15, 16};
static void amb_key_now(char *b)
{
    int n = ((int)fm_floorf((cd_cents(0) + 900.0f) * 0.01f + 0.5f) % 12 + 12) % 12, e = 0;   /* (C4: 900 cents
                                                                                              * under A4) */
    copy_str(b, AMB_KEYS[1 + n], 2);
    while (b[e])
        e++;
    b[e++] = ' ';
    copy_str(b + e, AMB_KEYS[13 + AMB_SCALE_POS[cd.scale_cur >= 0 && cd.scale_cur < SC_N ? cd.scale_cur : SC_YO]], 11);
}

/* the bar's status (no message): from the left the scene's name and its mood, playing or stopped (play: 0 stopped,
 * 1 playing, 2 playing on external clock, -1 stopped on external clock), the key and scale; from the right the battery, the load and MIDI
 * out (if on: a small port, AMB_MIDI_MARK), each while it fits after the left ones (the right ones go first). Drawn if
 * draw; returns where the left ones end, and how many on the right were shown (the host's textfit: all three with
 * every scene's first mood) */
static const uint8_t AMB_MIDI_MARK[8] = {0x3C, 0x42, 0x99, 0x81, 0xA5, 0x81, 0x42, 0x24};   /* a 5-pin socket, 8 x 8:
                                                       * its ring, its pins (the top one higher), the notch below (bit 7
                                                       * the left) */
static int32_t amb_bar_items(const char *sc, const char *mood, int play, const char *key, const char *load, int midi,
                             int pct, int *nright, int draw, unsigned hide)   /* (hide: the items not shown, AMB_BAR_*) */
{
    int32_t x = 6, r = 234, w, k;
    char clock[8] = "EXT";
    if (cd_clk_period) {
        int e = 0;
        itoa_u((uint32_t)cd_bpm, clock);
        while (clock[e])
            e++;
        copy_str(clock + e, " EXT", 4);
    }
    if (!(hide >> AMB_BAR_SCENE & 1u)) {
        if (draw)
            cv_text(x, 4, &FONT_S, sc, K_TEXT);
        x += text_w(&FONT_S, sc) + 4;
        if (cd_clk_period && !(hide >> AMB_BAR_PLAY & 1u) &&
            x + text_w(&FONT_XS, mood) + text_w(&FONT_XS, clock) + text_w(&FONT_XS, key) + 23 > r)
            mood = "";
        if (draw)
            cv_text(x, 6, &FONT_XS, mood, K_DIM);   /* (a smaller face on the same line: 9 px down to its letters) */
        x += text_w(&FONT_XS, mood) + 6;
    }
    if (!(hide >> AMB_BAR_PLAY & 1u)) {
        if (draw && play > 0)                           /* a triangle (playing), a square (stopped): 8 px */
            for (k = 0; k < 9; k++)
                cv_rect(x, 8 + k, 1 + (4 - (k < 4 ? 4 - k : k - 4)) * 7 / 4, 1, K_KOTO);
        else if (draw)
            cv_rect(x, 9, 7, 7, K_TEXT);
        x += 8;
        if (play == 2 || play < 0) {
            if (draw)
                cv_text(x + 3, 6, &FONT_XS, clock, K_DIM);
            x += 3 + text_w(&FONT_XS, clock);
        }
        x += 6;
    }
    if (!(hide >> AMB_BAR_KEY & 1u)) {
        if (draw)
            cv_text(x, 6, &FONT_XS, key, K_DIM);
        x += text_w(&FONT_XS, key);
    }
    *nright = 0;
    if (!(hide >> AMB_BAR_BATT & 1u)) {
        if (r - 18 < x + 5)                         /* the battery: 18 x 9, warm when low (5 px after the left ones) */
            return x;
        if (draw) {
            int32_t f = pct < 0 ? 0 : (12 * pct + 50) / 100;
            cv_rect(r - 18, 8, 16, 1, K_TEXT);
            cv_rect(r - 18, 16, 16, 1, K_TEXT);
            cv_rect(r - 18, 8, 1, 9, K_TEXT);
            cv_rect(r - 3, 8, 1, 9, K_TEXT);
            cv_rect(r - 2, 11, 2, 3, K_TEXT);
            if (f > 0)
                cv_rect(r - 16, 10, f, 5, pct <= 15 ? K_KOTO : K_TEXT);
        }
        r -= 18 + 4;
        (*nright)++;
    }
    if (!(hide >> AMB_BAR_LOAD & 1u)) {
        if (r - (w = text_w(&FONT_XS, load)) < x + 5)   /* the load */
            return x;
        if (draw)
            cv_text(r - w, 6, &FONT_XS, load, K_DIM);
        r -= w + 4;
        (*nright)++;
    }
    if (!midi || (hide >> AMB_BAR_MIDI & 1u) || r - 8 < x + 5)   /* MIDI out */
        return x;
    for (k = 0; draw && k < 64; k++)
        if (AMB_MIDI_MARK[k >> 3] >> (7 - (k & 7)) & 1u)
            cv_pset(r - 8 + (k & 7), 8 + (k >> 3), K_DIM);
    (*nright)++;
    return x;
}

/* the status bar, rows 0..23: a message for a moment (say), else the status */
static void amb_bar_draw(int32_t sy, int32_t sh)
{
    char key[16], load[8];
    int n, e = 0;
    if (!amb_hits(sy, sh, 0, AMB_BAR_H) || amb_ui_hidden())
        return;
    cv_rect(0, sy, 240, (sh < AMB_BAR_H - sy ? sh : AMB_BAR_H - sy), K_BAR);
    cv_rect(0, AMB_BAR_H - 1, 240, 1, K_PANEL);   /* (a rule between it and the scene) */
    if (amb_bar_msg()) {
        amb_msg_line(AMB_BAR_H / 2);
        return;
    }
    amb_key_now(key);
    itoa_u(amb.load, load);
    while (load[e])
        e++;
    copy_str(load + e, "%", 1);
    amb_bar_items(amb.sc->name, amb.sc->mood_name(amb_mood()), cd_clk_period ? (amb.stopped ? -1 : 2) : !amb.stopped, key, load,
                  proj.par[P_MIDI_OUT] != 0, amb_batt_pct(), &n, 1, proj.barhide);
}

/* a knob's name on the card: the small face (every name fits its 56 px, the host's textfit) */
static const felucca_font_t *amb_name_font(const char *n)
{
    (void)n;
    return &FONT_XS;
}
/* a value on the card: the biggest face that fits its 56 px (16, then 13, then 11 px) */
static const felucca_font_t *amb_val_font(const char *v)
{
    return text_w(&FONT_M, v) <= 56 ? &FONT_M : text_w(&FONT_S, v) <= 56 ? &FONT_S : &FONT_XS;
}
/* knob k on the card: 1 a number, 0..100 (its value in x: a bar under it), 0 a list (the Mood, a kind, the Key
 * page, On and Off: "< >") */
static int amb_card_num(int k, const char *v, int *x)
{
    int i;
    if (amb.fxm) {
        i = AMB_FXPAGE[amb.fxpage % AMB_NFXPAGE][k];
        *x = i == AMB_FX_SPACE ? proj.par[P_REVERB] : i >= 0 ? amb_fx(i) : 0;
        return i == AMB_FX_SPACE || (i >= 0 && i != AMB_FX_RV_TYPE && i != AMB_FX_DL_TYPE && i != AMB_FX_FREEZE);
    }
    i = amb_knob_at(amb.page * 4 + k);
    *x = i == 3 ? proj.par[P_REVERB] : i == AMB_K_BASSL ? sc_bass_level(amb_slot(), amb.kv[4]) : i < SC_NKNOB ? amb.kv[i] : 0;
    return (i < SC_NUSED || i == AMB_K_BASSL) && v[0] >= '0' && v[0] <= '9';   /* (a scene's numbers are 0..100) */
}

/* the foot of the screen, rows 164..239, on the paper (no card): the welcome table (a first start) for a while, else the
 * page shown and the four knobs as they sit on the panel, each a column with its name, its value and under it where it
 * sits (a bar) or that it is a list */
static void amb_card_draw(int32_t sy, int32_t sh)
{
    int i;
    if (amb_mute_mode()) {                         /* the five tracks, as the first five white keys (over the scene alone too) */
        text_c(120, AMB_CARD_Y + 5, &FONT_S, amb_mute_mode() == 1 ? "Track Mute + FX Bypass" : "Pattern Mute", K_TEXT);
        if (amb_mute_mode() == 1) {                /* ARP: the tracks (white keys) over the effects (black keys) */
            for (i = 0; i < AMB_NTRACK; i++) {     /* (muted: ink filled, its word the paper's) */
                int off = cd_umute >> amb_tpart(i) & 1u;
                int32_t x = 8 + i * 45, y = AMB_CARD_Y + 22;
                cv_rect(x, y, 43, 24, off ? K_TEXT : K_BG);
                cv_rect(x, y + 23, 43, 1, off ? K_TEXT : K_PANEL);
                text_c(x + 21, y + 5, &FONT_XS, AMB_TRACK_NAME[i], off ? K_BG : K_TEXT);
            }
            for (i = 0; i < AMB_NBYP; i++) {       /* (lit as the key: on; a bypassed one dim, the freeze filled) */
                int lit = amb_byp_lit(i), fz = i == AMB_BYP_FRZ;
                int32_t x = 8 + i * 45, y = AMB_CARD_Y + 49;
                cv_rect(x, y, 43, 24, fz && lit ? K_TEXT : K_BG);
                cv_rect(x, y + 23, 43, 1, fz && lit ? K_TEXT : K_PANEL);
                text_c(x + 21, y + 5, &FONT_XS, AMB_BYP_NAME[i], fz && lit ? K_BG : lit || fz ? K_TEXT : K_DIM);
            }
            return;
        }
        for (i = 0; i < AMB_NTRACK; i++) {         /* (waiting for the bar: a vermilion stroke over it) */
            int p = amb_tpart(i), off = cd_umute >> p & 1u, wait = cd_upend >> p & 1u;
            int32_t x = 8 + i * 45, y = AMB_CARD_Y + 27;
            cv_rect(x, y, 43, 42, off ? K_TEXT : K_BG);
            cv_rect(x, y + 41, 43, 1, off ? K_TEXT : K_PANEL);
            if (wait)
                cv_rect(x, y - 3, 43, 2, K_KOTO);
            text_c(x + 21, y + 6, &FONT_XS, AMB_TRACK_NAME[i], off ? K_BG : K_TEXT);
            text_c(x + 21, y + 23, &FONT_XS, wait ? "Next" : off ? "Mute" : "On", off ? K_BG : K_DIM);
        }
        return;
    }
    if (amb_ui_hidden())
        return;
    cv_rect(0, AMB_CARD_Y, 240, 1, K_PANEL);       /* (a rule between the scene and the foot) */
    if (amb_before(&amb.welcome_until)) {           /* a first start: the four controls to begin with, a plain table */
        static const char *const W[4][2] = {{"PRESETS", "scene"}, {"PLAY", "play, stop"}, {"ALGORITHM", "mood"},
                                            {"FX SEL", "pages"}};
        cv_text(8, AMB_CARD_Y + 5, &FONT_S, APP_NAME, K_TEXT);
        for (i = 0; i < 4; i++) {
            int32_t x = i & 1 ? 136 : 8, y = AMB_CARD_Y + 28 + 21 * (i / 2);
            x = cv_text(x, y, &FONT_S, W[i][0], K_TEXT);
            cv_text(x + 5, y, &FONT_S, W[i][1], K_DIM);
        }
        return;
    }
    if (!amb_card())
        return;
    if (amb_hits(sy, sh, AMB_CARD_Y, 18)) {        /* the page shown: its name (the first: the scene's own knobs), then
                                                    * at the right a tick a page (the one shown an ink stroke) and "2/6" */
        char tb[24], b[6];
        int nt = amb_tab(amb.page, tb), lit = amb.page;
        int32_t x;
        cv_text(6 + amb_an_dx(0) / 2, AMB_CARD_Y + 3, &FONT_S, lit ? tb : "Scene", K_TEXT);
        itoa_u((uint32_t)lit + 1u, b);
        b[1] = '/';
        itoa_u((uint32_t)nt, b + 2);
        x = 234 - text_w(&FONT_XS, b);
        cv_text(x, AMB_CARD_Y + 4, &FONT_XS, b, K_DIM);
        x -= 6 + nt * 13;
        for (i = 0; i < nt; i++)
            cv_rect(x + i * 13, AMB_CARD_Y + 11, 10, 1, K_DIM);
        amb_pill(x + lit * 13, AMB_CARD_Y + 10, 10, 3);
    }
    for (i = 0; i < 4; i++) {                       /* the knobs' columns, 57 x 54 each (rows 184..237), no box */
        char n[12], v[12];
        int32_t cx = 3 + i * 59 + amb_an_dx(i), mid = cx + 28, y = AMB_CARD_Y + 20, w, x0;
        int on = i == amb.touched && amb_before(&amb.touch_until), x,
            dot = amb.page == 0 && i == 0 && amb_tweaked(amb_mood()) && amb.reset_m < 0;
        const felucca_font_t *f;
        amb_knob_text(amb_knob_at(amb.page * 4 + i), n, v);
        if (!n[0])
            continue;
        text_c(mid, y + 2, amb_name_font(n), n, on ? K_TEXT : K_DIM);
        if (dot)                                    /* the player's tweaks: a dot after the name ("Mood"), where there
                                                    * is room (after "Blue Hour" there is none, even in 11 px) */
            cv_rect(mid + text_w(amb_name_font(n), n) / 2 + 3, y + 8, 3, 3, K_TEXT);
        f = amb_val_font(v);                        /* its value, centered, inside */
        w = text_w(f, v);
        x0 = mid - w / 2;
        x0 = x0 < cx + 1 ? cx + 1 : x0 + w > cx + 56 ? cx + 56 - w : x0;
        cv_text(x0, y + 26 - f->h / 2, f, v, amb_card_fixed(amb_knob_at(amb.page * 4 + i)) ? K_DIM : K_TEXT);
        if (amb_card_fixed(amb_knob_at(amb.page * 4 + i)))   /* (held in the mixer: kept, not heard) */
            text_c(mid, y + 39, &FONT_XS, "Fixed", K_DIM);
        else if (amb_card_num(i, v, &x)) {               /* a bar from the low end (the track mode's), on a faint groove */
            int32_t bx = mid - 21, p = bx + 42 * amb_bar(i, 10 * (x < 0 ? 0 : x > 100 ? 100 : x)) / 1000;
            cv_rect(bx, y + 44, 44, 1, K_PANEL);
            cv_rect(bx, y + 42, p - bx + 2, 5, K_TEXT);
        } else
            text_c(mid, y + 39, &FONT_XS, "<      >", K_DIM);
        if (on)
            amb_touch_mark(mid, y + 51);
    }
}

/* the UI, one strip at a time (render8.c r8_blit): the track mode or the menu (the whole screen), else
 * the status bar and the knobs' card, and the HUD over the scene (testing builds) */
static void amb_cf_draw(int32_t sy, int32_t sh)   /* a reset asking: the foot of the screen, over whatever is there */
{
    char t[40];
    int e = 0;
    if (!amb_hits(sy, sh, AMB_CARD_Y, AMB_CARD_H))
        return;
    cv_rect(0, AMB_CARD_Y, 240, AMB_CARD_H, K_BG);
    cv_rect(0, AMB_CARD_Y, 240, 1, K_TEXT);
    cv_rect(6, AMB_CARD_Y + 9, 3, 12, K_KOTO);
    if (amb.cf == 3) {
        copy_str(t, "Restore ", 8);
        copy_str(t + 8, AMB_TRACK_NAME[amb.cf_m], 7);
        while (t[e])
            e++;
        copy_str(t + e, "'s sound?", 9);
        e = 0;
    }
    cv_text(14, AMB_CARD_Y + 8, &FONT_S, amb.cf == 1 ? "Reset ALL settings?" : amb.cf == 3 ? t : "Reset this mood?", K_TEXT);
    if (amb.cf == 1)
        copy_str(t, "Every scene, the mixer, MIDI", 39);
    else if (amb.cf == 3) {                        /* (whose it is, and that the level goes with it) */
        copy_str(t, amb.cf_m == AMB_PLAY ? "All scenes" : amb.sc->name, 12);
        while (t[e])
            e++;
        copy_str(t + e, ". Trim too: level may change", 28);
    } else {
        copy_str(t, amb.sc->name, 12);
        while (t[e])
            e++;
        copy_str(t + e, ": ", 2);
        copy_str(t + e + 2, amb.sc->mood_name(amb.cf_m), 23);
    }
    cv_text(14, AMB_CARD_Y + 28, &FONT_XS, t, K_DIM);
    if (amb.jw || amb.save_at)
        cv_text(14, AMB_CARD_Y + 51, &FONT_S, "Saving - wait", K_TEXT);
    else {
        cv_text(14, AMB_CARD_Y + 51, &FONT_S, "EDIT confirm", K_TEXT);
        cv_text(132, AMB_CARD_Y + 51, &FONT_S, "HOME cancel", K_DIM);
    }
}
static void amb_overlay(int32_t sy, int32_t sh)
{
    if (amb.cf && sy >= AMB_CARD_Y) {
        amb_cf_draw(sy, sh);
        return;
    }
    if (r8_ui_only) {
        if (amb.menu)
            amb_menu_draw(sy, sh);
        else if (amb.fxm)
            amb_fx_draw(sy, sh);
        else if (amb.mix)
            amb_mx_draw(sy, sh);
        else
            amb_tr_draw(sy, sh);
        if (amb_bar_msg() && amb_hits(sy, sh, 0, AMB_BAR_H)) {   /* (a message: the top line, as over a scene; the
                                                                  * track mode's tracks give way for the moment) */
            cv_rect(0, 0, 240, AMB_BAR_H - 1, K_BG);
            cv_rect(0, AMB_BAR_H - 1, 240, 1, K_PANEL);
            amb_msg_line(AMB_BAR_H / 2);
        }
        return;
    }
#if ZN_HUD
    if (hud.show && amb_hits(sy, sh, AMB_VIEW_Y, 50)) {   /* the load readout, over the top of the scene */
        char b[64];
        int32_t k = 0, y = AMB_VIEW_Y;
        cv_rect(0, y, 240, 49, K_BG);
        hud_line(b);
        cv_text(6, y + 2, &FONT_XS, b, plat_xruns() ? K_KOTO : K_TEXT);
        copy_str(b, amb.sc->name, 12);
        while (b[k])
            k++;
        b[k++] = ' ';
        k = hud_num(b, k, "D ", amb.d10 / 10u);    /* draw and blit, ms a frame (x.y) */
        b[k - 1] = '.';
        k = hud_num(b, k, "", amb.d10 % 10u);
        k = hud_num(b, k, "B ", amb.b10 / 10u);
        b[k - 1] = '.';
        k = hud_num(b, k, "", amb.b10 % 10u);
        k = hud_num(b, k, "U ", amb.sent_pct);     /* the share of the screen sent a frame, % */
        {   /* the save journal's longest page program so far, ms (x.y): it holds the interrupts */
            uint32_t w = (plat_jr_prog_us_max() + 50u) / 100u;
            k = hud_num(b, k, "W ", w / 10u);
            b[k - 1] = '.';
            k = hud_num(b, k, "", w % 10u);
        }
        cv_text(6, y + 17, &FONT_XS, b, K_TEXT);
        k = hud_num(b, 0, "s ", amb.s10 / 10u);    /* the scene's step, ms a frame (x.y) */
        b[k - 1] = '.';
        hud_num(b, k, "", amb.s10 % 10u);
        cv_text(6, y + 32, &FONT_XS, b, K_TEXT);
    }
#endif
    if (sy < AMB_BAR_H)
        amb_bar_draw(sy, sh);
    else if (sy >= AMB_CARD_Y)
        amb_card_draw(sy, sh);
}

#define AMB_STEP_MAX_MS 300u                   /* a frame's scene time at most (a load, an erase: not caught up) */
static void amb_frame(void)
{
    uint32_t now = plat_ms(), dt = now - amb.last_ms, left = dt > AMB_STEP_MAX_MS ? AMB_STEP_MAX_MS : dt, t0, t1, t2;
    amb.last_ms = now;
    if (dt > 50u)
        dt = 50u;
    amb_input();
    amb_save_tick(now, dt);
    if (amb_tsound_lost) {                         /* (a track's sound the engine's queue dropped: again, one a frame) */
        int t = 0;
        while (!(amb_tsound_lost >> t & 1u))
            t++;
        amb_tsound_apply(t);
    }
    amb_demo_tick(left);
    amb_fade_tick(dt);
    amb_drift_tick(dt);
    t0 = plat_us();
    do {                                           /* (the scene's time in steps of 50 ms at most, none of it lost: the
                                                    * music is timed here, and a heavy screen must not slow it) */
        uint32_t d = left > 50u ? 50u : left;
        amb.sc->step(d);
        left -= d;
    } while (left);
#if ZN_HUD
    amb.step_us += plat_us() - t0;
#endif
    if (amb_delay_sent != amb_delay_time())
        amb_fx_apply(AMB_FX_DL_TIME);
    r8_ui_only = (uint8_t)amb_full();              /* (the whole screen the UI's) */
    r8_ui_bg = K_BG;
    if (!r8_ui_only)
        amb.sc->draw();                            /* (the track mode covers it: not drawn) */
    t1 = plat_us();
    r8_blit(amb_overlay, amb_over);
    amb_ui_tick();
    t2 = plat_us();
    amb.draw_us += t1 - t0;
    amb.blit_us += t2 - t1;
#if ZN_HUD
    amb.sent_px += r8_sent;
#endif
    amb.frames++;
    if ((int32_t)(now - amb.t_sec) >= 1000) {      /* (a scene entered after now was read: not a second yet) */
        amb.d10 = amb.draw_us / (amb.frames * 100u);
        amb.b10 = amb.blit_us / (amb.frames * 100u);
#if ZN_HUD
        amb.s10 = amb.step_us / (amb.frames * 100u);
        amb.sent_pct = amb.sent_px / (amb.frames * (R8_W * R8_SCR_H / 100u));
        amb.sent_px = 0;
        amb.step_us = 0;
#endif
        amb.frames = amb.draw_us = amb.blit_us = 0;
        amb.t_sec = now;
        amb.load = (uint8_t)(plat_cpu_pct() > 255u ? 255u : plat_cpu_pct());   /* (the bar's: a number to read) */
    }
}

/* SAVE held 3 s asks (amb_cf_open; its yes, a new EDIT: amb_cf_yes): every setting back to the defaults: the knobs of
 * every scene and the mix, the instrument, the tuning, the style. From 0.8 s the bar counts down; letting go before the
 * end cancels (and does not save). It starts again in a scene, as at power-on. */
#define RESET_SHOW_MS 800u
#define RESET_HOLD_MS 3000u
static void reset_all(void)
{
    fm_panic();
    if (amb.sc) {
        amb.sc->leave();
        sc_tone_reset();
        amb.sc = 0;
    }
    amb.save_at = 0;
    amb.save_phase = 0;
    amb.save_again = 0;
    amb.demo_wait = 0;
    amb.jw = 0;                                    /* (a journal save under way: left, its slot without a record) */
    {
        uint32_t seq = proj.save_seq;              /* the count goes on: the reset must be newer than every save */
        uint8_t scene = proj.scene;
        project_defaults();                        /* before it, or the next power-on loads one of them */
        proj.save_seq = seq;
        proj.scene = scene;                        /* the scene stays */
    }
    project_apply();
    amb_theme(proj.theme);
    amb_midi_map();
    fm_bed_vol(amb_natl());
    r8_fade = 256;
    if (!project_save_quick())
        project_reclaim();                         /* (a full journal: a sector of it, as the breath does; the sound is
                                                    * off now anyway) */
    ui.dirty = (uint8_t)(project_save() != 0);     /* (not written: said so, and the next save tries again) */
#if ZN_HUD
    if (!ui.dirty)
        hud.saves++;
#endif
    lcd_sync();
    lcd_fill(0, 0, 240, 240, K_BG);
    amb_enter();
    say("Reset", ui.dirty ? "not saved" : "all defaults");
    amb.welcome_until = plat_ms() + 15000u;
}

static void save_hold(void)
{
    uint32_t held;
    if (!(ui.btn >> B_SAVE & 1u)) {
        if (ui.reset_shown && !ui.reset_done)
            say("Reset", "canceled");
        ui.reset_shown = ui.reset_done = 0;
        return;
    }
    held = plat_ms() - ui.save_t;
    if (ui.reset_done || held < RESET_SHOW_MS)
        return;
    ui.btn_used |= 1u << B_SAVE;                   /* no save on release now */
    if (held >= RESET_HOLD_MS) {
        amb_cf_open(1, 0);                         /* (nothing reset yet) */
        ui.reset_done = 1;
        return;
    }
    {
        uint32_t left = (RESET_HOLD_MS - held + 999u) / 1000u;
        if (left != ui.reset_shown) {
            char d[4] = {(char)('0' + left), '.', '.', 0};
            say("Reset asks in", d);
            ui.reset_shown = (uint8_t)left;
        }
    }
}

void ui_init(void)
{
#if ZN_HUD
    memset(&amb_auto, 0, sizeof amb_auto);
#endif
    memset(&ui, 0, sizeof ui);
    amb.demo = 0;                                  /* (never on at power-on: the host's reboot keeps the RAM) */
    amb.demo_wait = 0;
    amb.save_again = 0;
    amb.defer_at = 0;
    cd_clock_from(-1, 0);
    fm_part_follow(FM_PLAY_PART, 1);               /* (the Play track: the High's sound, level and release, as made) */
    amb_migrate();
    amb_mout_init();
    amb_theme(proj.theme);
    amb_midi_map();
    lcd_fill(0, 0, 240, 240, K_BG);
    amb.sc = 0;
    amb.stopped = 1;                               /* (it waits: a sequencer's Start, or PLAY) */
    amb.fxbyp = 0;                                 /* (the bypass: never kept) */
    amb.fxpage = 0;                                /* (the effects' page: the first at power-on) */
    fm_fx(FM_FX_RV_BYP, 0);
    cd_hold(1);
    amb_enter();
    if (project_fresh)
        amb.welcome_until = plat_ms() + 15000u;
    say("Stopped", "PLAY or MIDI Start");
    ui.msg_until = plat_ms() + 4000u;
}

void ui_frame(void)
{
#if ZN_HUD
    hud_tick();
#endif
    amb_frame();
    (void)amb_leds();
}

void ui_input_only(void)
{
    amb_input();
}
