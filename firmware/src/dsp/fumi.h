/* SPDX-License-Identifier: GPL-3.0-only */
/* FuMi-1: the instrument. A shigin conductor after the Suiko ST-50, on 6-operator FM (fm6_core.c).
 *
 *   Keys     white keys 0..15 = mi fa la ti do three times and a top mi (tuning.h); black keys 0..10 = the
 *            ST-50's upper row, or ornaments (the app decides: fm_key / fm_ornament).
 *   Pitch    tuning.c (本数, scale, 調律, 微調) -> a target in cents per voice -> smooth.c (no steps reach an
 *            oscillator) -> + vibrato -> fm6_logfreq_cents. The bend buttons (bend.c) move the most recent note.
 *   Voices   FM_NVOICE notes of the current patch (a 155-byte voice, fm6_patch.c); re-plucking a key
 *            re-excites its own voice; stealing retriggers without a phase reset (no click).
 *   余韻      a release gain per voice after key-up, 20 ms .. 8 s. トリラー re-plucks the held note at a rate with
 *            a little variation. ビブラート a sine on the pitch. 単音 last-note priority.
 *   Output   low cut, high cut, character (tilt and warmth), the plate reverb (reverb.c), soft clip.
 *
 * Threads: fm_render() runs in the audio interrupt; everything else posts commands that the render drains at
 * the start of a block. The state marked (UI) is written by the render and only read elsewhere. Float only,
 * no libm (fastmath.h), no double. */
#pragma once
#include <stdint.h>
#include "tuning.h"

#define FM_SR 44100.0f
#define FM_NVOICE 12                             /* 8 koto + reverb measured 38 % on the FM-1 (K0): 12 is ~60 % */
#define FM_NWHITE 16
#define FM_NBLACK 11
#define FM_NKEY (FM_NWHITE + FM_NBLACK)          /* fm_key ids: 0..15 white, 16..26 black */
#include "fumi_patch_ids.h"                   /* FM_P_HARP: the built-in patch's slot */
#define FM_NOTE_ID 32                            /* fm_note ids start here (MIDI, the bench) */
#define FM_VOICE_ID 160                          /* fm_voice ids: 160..255 (ZEN-1's scenes) */
#define FM_MIDI_VID 240                          /* of them 240..255: MIDI in's notes on a scene's parts (ui.c), kept
                                                  * when a scene leaves and never sent back out */
#define FM_NPART 8                               /* part 0: the instrument (P_VOICE); 1..7: a scene's layers */

/* parameters (the project saves them; ranges and defaults in fm_param_info) */
enum {
    P_HON, P_SCALE, P_TUNING, P_DEPTH, P_FINE, P_A4, P_OCTAVE,           /* 本数, scale, 調律, depth %, 微調, A, octave */
    P_VOICE, P_YOIN, P_LEVEL,                                            /* patch slot, 余韻, output level */
    P_VIB_ON, P_VIB_RATE, P_VIB_DEPTH,                                   /* ビブラート */
    P_TRILL_ON, P_TRILL_RATE, P_TRILL_VAR,                               /* トリラー: re-plucks at a rate, with variation */
    P_MONO, P_BLACK, P_BEND_UP, P_BEND_DOWN, P_BEND_TIME, P_SLIDE, P_SLIDE_TIME,
    P_LOWCUT, P_HIGHCUT, P_CHARACTER, P_REVERB, P_REV_SIZE, P_MIDI_OUT,
    P_USER0, P_USER1, P_USER2, P_USER3, P_USER4, P_USER5, P_USER6, P_USER7, P_USER8, P_USER9, P_USER10, P_USER11,
    P_NPARAMS
};
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} fm_param_t;
const fm_param_t *fm_param_info(int p);
void fm_param_text(int p, int v, char *buf);     /* as the screen shows it (12 bytes) */

enum { BEND_T_SEMI, BEND_T_WHOLE, BEND_T_SCALE };          /* P_BEND_UP */
enum { ORN_VIB, ORN_TRILL, ORN_DAMP, ORN_STRONG, ORN_N };   /* fm_ornament */

/* commands (main loop -> render) */
void fm_init(void);
int fm_set(int param, int value);                /* (these: 1 posted, 0 dropped, the queue full) */
extern uint32_t fm_cmd_drops;                    /* commands dropped so far (the queue full; the host's tests) */
void fm_key(int key, int on);                    /* a panel key, FM_NKEY ids */
void fm_note(int id, int on, float cents);       /* any pitch (cents from A4): MIDI, the bench; id >= FM_NOTE_ID */
void fm_note_vel(int id, int on, float cents, int vel);   /* the same at a velocity (MIDI in: 1..127) */
void fm_ornament(int orn, int on);               /* momentary techniques on the sounding notes */
void fm_bend(int which, int down, int note_held);   /* OCT- / OCT+ (bend.h BEND_DOWN / BEND_UP) */
void fm_panic(void);
/* ZEN-1's parts: layers of a scene, each its own patch, release and level. Part 0 is the instrument and
 * follows P_VOICE and 余韻; fm_part_* on part 0 is ignored. */
void fm_part_patch(int part, int slot);          /* a built-in patch on part 1..7: P_VOICE numbering, or
                                                  * ZN_PATCH_BASE + n for ZEN-1's own (zen_patches.h) */
int fm_part_sound(int part, int slot);          /* the player's patch for part 1..7 (MIDI Program Change), over
                                                  * the scene's (kept over a scene change); slot < 0: the scene's own */
void fm_part_release(int part, int ms);          /* after a note's end: the time to -60 dB, 20 .. 8000 ms */
int fm_part_level(int part, int pct);           /* 0 .. 100 */
void fm_part_mute(int part, int how);            /* 0 plays; no new notes, sounding ones 1 ring out, 2 cut (~10 ms) */
extern uint8_t fm_part_patch_set[FM_NPART];      /* the patch each part was last given (tests, ui.c Sounds page) */
extern uint8_t fm_part_level_set[FM_NPART];      /* each part's level, as last set (for tests) */
void fm_part_keep(int part, int on);             /* 1: the part's held notes are never stolen (a drone) */
/* the mixer's fader for a part (0..100, over its scene's level; < 0: the scene's level again) and its delay send
 * (0..100, 100 as the mix: every part at 100, the delay takes the whole mix as before); the meters: each part's peak
 * now, a full voice at its level about its level / 100 x 0.18, falling */
void fm_part_fader(int part, int pct);
void fm_part_dsend(int part, int pct);
/* a part's MIDI out: its channel (0..15, -1 none: nothing of it goes out), FM_MO_* bits, and its longest note in ms
 * (0 none). NOCOPY its own notes are not sent (the conductor's counter line instead: fm_midi_note). A change of
 * channel or mode ends what it had out; of its longest, cuts those short */
#define FM_MO_NOCOPY 2
void fm_part_midi(int part, int ch, int mode, int lim_ms);
void fm_midi_note(int part, float cents, int vel, int dur_ms);   /* a note out on part's channel alone (a counter line) */
extern uint8_t fm_part_midi_set[FM_NPART];       /* (the host's tests: its mode) */
extern int8_t fm_part_mch_set[FM_NPART];          /* (and its channel, -1 none) */
extern int8_t fm_part_fader_set[FM_NPART];
extern uint8_t fm_part_dsend_set[FM_NPART];
extern float fm_part_meter[FM_NPART];
/* the player's touch on a part's patch, -7 .. 7 a step each (0: the patch as it is; kept over a patch change):
 * Bright the operators that are not carriers (2 dB a step), Attack slower (+) or faster (-), Decay longer (+) or
 * shorter (-) (the envelopes' rates), Level the part's (1.5 dB a step) */
enum { FM_ED_BRIGHT, FM_ED_ATTACK, FM_ED_DECAY, FM_ED_LEVEL, FM_NED };
void fm_part_edit(int part, int what, int v);
/* a part's slow motion (NOEULIM's bass): its brightness (the modulators, as Bright) rises and falls over 37 s, depth
 * steps of 2 dB each way (0..7, 0 none), the patch's own tremolo still (a track's Tremolo heard); never the pitch.
 * Every engine's sound hears it too (fm_part_tone's way) */
void fm_part_motion(int part, int depth);
/* a part's tone moved by its scene: -100 (darker) .. 0 (as the sound is) .. 100 (brighter),
 * reached over ~0.8 s. Each engine moves its own: FM the modulators (±6 dB at 100), Analog its filter (a sine or a
 * triangle: a second harmonic blooming in, above 0 only), Modal its brightness, Formant its vowel and buzz, String
 * its string's tone, Noise its band. 0: the sound exactly as it was */
void fm_part_tone(int part, int pct);
extern int8_t fm_part_tone_set[FM_NPART];        /* as last set (the host's tests) */
extern int8_t fm_part_edit_set[FM_NPART][FM_NED];   /* as last set (the host's tests) */
/* each track's settings (NOEULIM's track mode: ui.c amb_tr), FM_TRN bytes the UI keeps (the project's) for a part: the
 * absolute ones (FM_TR_ABS) kept + 1, 0 the patch's own; the rest steps from the patch (0 as it is). Algorithm 0..31;
 * Ratio and Partials the modulators' and the carriers' (not operator 1's) coarse ratio, -12..12; Feedback 0..7;
 * Octave -2..2; Detune the carriers' spread 0..7; Snap the modulators' decay faster (+); Touch the operators'
 * velocity reach; Sustain the carriers' sustain level; Release every operator's last rate and the part's release (a
 * third of an octave a step); Rate, Wave (0..5: triangle, saw down, saw up, square, sine, random), Vibrato and
 * Tremolo the LFO (0..99); Pan, Velocity and Length the notes it begins (16 of pan's 0..127, 9 of velocity, a third
 * of an octave of length a step). Notes is the conductor's, Scale and Picture the Play track's (ui.c) */
enum { FM_TR_ALG, FM_TR_RATIO, FM_TR_FB, FM_TR_OCT, FM_TR_PARTIAL, FM_TR_DETUNE, FM_TR_SNAP, FM_TR_TOUCH, FM_TR_SUSTAIN,
       FM_TR_RELEASE, FM_TR_RATE, FM_TR_WAVE, FM_TR_VIB, FM_TR_TREM, FM_TR_PAN, FM_TR_VEL, FM_TR_LEN, FM_TR_NOTES,
       FM_TR_SCALE, FM_TR_PIC, FM_TRN };
#define FM_TR_ABS ((1u << FM_TR_ALG) | (1u << FM_TR_FB) | (1u << FM_TR_RATE) | (1u << FM_TR_WAVE) | (1u << FM_TR_VIB) | \
                   (1u << FM_TR_TREM))
#define FM_PLAY_PART 6                           /* the Play track's: the panel's keys, MIDI channel 1 (ui.c) */
void fm_part_rec(int part, const int8_t *rec);   /* part 1..7's track settings (0: none), taken with its next patch
                                                  * (fm_part_sound, fm_part_patch) or fm_part_reshape; the render reads
                                                  * them where they are */
void fm_part_reshape(int part);                  /* a byte of them changed: taken again (its sounding notes too) */
void fm_play_bend(float cents);                  /* the Play track's pitch bend, on its held and new notes (MIDI's wheel) */
void fm_part_follow(int part, int src);          /* part takes src's scene patch, level and release from now on (the
                                                  * player's patch, fm_part_sound, over it); src < 1: its own */
int fm_sound_base(int slot, int what);           /* a built-in patch's own value of an absolute one (FM_TR_ABS; an
                                                  * engine's sound: its own of the two its page keeps there) */
/* NOEULIM's engines besides FM (eng.c): their sounds are the slots FM_ENG_SLOT + FM_ES_* (fm_part_patch, fm_part_sound),
 * each an engine and its own values. The track mode's FM and Tone pages (FM_TR_ALG .. FM_TR_TOUCH and EDIT's Bright)
 * are the engine's there (eng.c eng_params), the rest as an FM patch's */
enum { FM_ENG_FM, FM_ENG_MODAL, FM_ENG_AIR, FM_ENG_VOICE, FM_ENG_VA, FM_ENG_STRING, FM_ENG_PHASE, FM_NENG };
#define FM_ENG_SLOT 200
enum { FM_ES_WOOD, FM_ES_STONE, FM_ES_GLASS, FM_ES_METAL, FM_ES_WIND, FM_ES_CHOIR, FM_ES_ANALOG, FM_ES_GAYAGEUM,
       FM_ES_ZITHER, FM_ES_BOWL, FM_ES_FLUTE, FM_ES_HUM, FM_ES_STRINGS, FM_ES_GLOW,
       FM_ES_TRI, FM_ES_SINE, FM_ES_TRIPAD, FM_ES_SINEPAD, FM_ES_HOLLOW, FM_ES_SINESWELL, FM_ES_GEOMUN, FM_ES_REED, FM_ES_HALO, FM_ES_VEIL,
       FM_ES_GLINT, FM_ES_SOFTBASS,
       FM_ES_FOAM, FM_ES_DRIFT, FM_ES_DRIP, FM_ES_PIRI, FM_ES_UNDER, FM_ES_MUTE, FM_ES_TUBE, FM_NESND };
int fm_slot_engine(int slot);                    /* the engine a slot's sound plays (FM_ENG_*) */
/* the notes part `part` sounds now (part < 0: every part's), a bit each of the 128 in n[4]: held, or letting go still
 * above -20 dB (the keys' lights; read outside the audio: a block late at worst) */
void fm_notes_now(int part, uint32_t n[4]);
int fm_part_byte(int part, int at);              /* a part's patch as it plays, unpacked (the host's tests) */
/* a scene note: id FM_VOICE_ID..255 (the same id again re-plucks its voice); vel 1..127 (the patch's velocity
 * sensitivity: louder and brighter); pan 0 (left) .. 64 (center) .. 127 (right); dur_ms > 0 releases by itself
 * after that long, 0 holds until fm_voice_off */
void fm_voice(int id, int part, float cents, int vel, int pan, int dur_ms);
void fm_voice_off(int id);
void fm_voice_all_off(void);                     /* every scene note lets go: one command (a scene's leave) */
void fm_bed_vol(int pct);                        /* every bed's volume, 0..100 (50 as made; 100 the beds as tuned before, +6 dB) */
extern uint8_t fm_bed_vol_set;                   /* (as last set: the host's tests) */
void fm_beds_hush(int on);                       /* 1: the beds fade out (MIDI's Stop), whatever their levels; 0: back */
void fm_tape(int pct);                           /* tape warmth 0..100: softer highs, a ducked hiss, wow (scenes) */
/* the effects (NOEULIM's FX mode), 0..100 each (each one's default the sound as it was; mix 0: the effect off): the
 * reverb's tone (darker .. brighter, 50 as it was), the lows it takes in (100 all), its motion (the tank's waver, 50
 * as it was), width (0 mono .. 100 as it was), freeze (1: the tail held, nothing new in); the chorus (rate, depth, mix,
 * width); the delay (time 40 .. 740 ms, feedback, tone, mix: two taps, the right at three quarters of the time). The
 * reverb's send is P_REVERB, its decay P_REV_SIZE; the color P_LOWCUT, P_HIGHCUT, P_CHARACTER; the tape fm_tape */
enum { FM_FX_TONE, FM_FX_LOWS, FM_FX_MOTION, FM_FX_WIDTH, FM_FX_FREEZE, FM_FX_CH_RATE, FM_FX_CH_DEPTH, FM_FX_CH_MIX,
       FM_FX_CH_WIDTH, FM_FX_DL_TIME, FM_FX_DL_FB, FM_FX_DL_TONE, FM_FX_DL_MIX, FM_FX_RV_TYPE, FM_FX_DL_TYPE,
       FM_FX_RV_BYP, FM_NFX };   /* (RV_BYP: 1 = nothing new into the reverb, its tail rings out; the first screen's bypass) */
/* the reverb's kinds (FM_FX_RV_TYPE; reverb.c plate_kind) and the delay's (FM_FX_DL_TYPE; fx.c, each its own tone:
 * FM_FX_DL_TONE sets it again): two taps wide (the right at 3/4), ping-pong (left and right in turn: at most
 * 375 ms), tape (two heads, at the time and half of it, wavering, dark, a little driven), mono (one, in the middle), grains
 * (pieces of the line played over each other: Time their size, Feedback how many) */
enum { FM_RV_PLATE, FM_RV_ROOM, FM_RV_HALL, FM_RV_CLOUD, FM_RV_SHIMMER, FM_RV_N };
enum { FM_DL_WIDE, FM_DL_PING, FM_DL_TAPE, FM_DL_MONO, FM_DL_GRAINS, FM_DL_N };
int fm_fx(int what, int v);
extern uint8_t fm_fx_set[FM_NFX];                /* as last set (the host's tests) */
extern uint8_t fm_tape_set;                      /* (the same, the tape) */
void fm_part_send(int part, int pct);            /* part 1..7's reverb send, 0..100 (100: as the mix) */
extern uint8_t fm_part_send_set[FM_NPART];       /* (the host's tests) */
void fm_depth(int pct);                          /* depth 0..100: the scene's sound bright to mellow */
void fm_scene_gain(int pct);                     /* the scenes' loudness, % (25..400; 100 the instrument's own) */
int fm_voice_held(int id);                       /* main loop: 1 if scene note id sounds, not yet released (a glance) */
void fm_voice_glide(int id, float cents, int ms);   /* a sounding scene note moves to a new pitch, no new attack,
                                                     * there (within 1 % of the way) in about ms */
/* the nature beds (bed.c): level 0..100 glides in about a second; the amount (0..100) is the scene's: wind
 * gusts, the stream's rush, how hard it rains */
enum { FM_BED_WIND, FM_BED_STREAM, FM_BED_RAIN, FM_NBED };
extern uint8_t fm_bed_mod_set[FM_NBED];          /* each bed's modulation, as last set (for tests) */
extern uint8_t fm_bed_level_set[FM_NBED];        /* and its level */
void fm_bed(int which, int pct);
void fm_bed_mod(int which, int pct);
void fm_bed_style(int which, int style);          /* FM_BED_STREAM: FM_WATER_*; FM_BED_WIND: FM_AIR_* */
enum { FM_WATER_BUBBLES, FM_WATER_BROOK, FM_WATER_NOISE, FM_WATER_PINK, FM_WATER_DEEP, FM_WATER_RAIN,
       FM_NWATER };                                /* (the first three keep their numbers: saved knobs hold them) */
enum { FM_AIR_BREEZE_SYNTH, FM_AIR_BREEZE, FM_AIR_LEAVES, FM_AIR_INSECTS };
void fm_patch_set(const uint8_t *packed128);     /* the current patch (a DX7-format packed voice) */
void fm_patch_get(uint8_t *packed128);           /* main loop: the patch the render uses */
int fm_patch_count(void);                        /* FuMi's own patches (P_VOICE) */
const char *fm_patch_name(int i);
const uint8_t *fm_patch_builtin(int i);          /* its packed record */
float fm_key_cents(int key);                     /* main loop: the pitch a panel key plays now, cents from A4 */

/* the render (audio ISR): n stereo frames (a multiple of 32), 24-bit in int32; gain Q12 (MASTER) */
void fm_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);

/* MIDI out, from the render: the platform sends it (status, data 1, data 2). With P_MIDI_OUT on: each part's notes on
 * its channel (fm_part_midi; until set, the keys on 1 and a scene part p on p + 1), each note's off when its voice
 * lets go (MIDI in's not) */
void fm_midi_out(uint32_t st, uint32_t d1, uint32_t d2);

/* state for the screen (UI) */
extern volatile float fm_bend_cents;             /* the bend now */
extern volatile float fm_play_bend_now;          /* the Play track's */
extern volatile float fm_peak;                   /* output peak of the last block before the soft clip (1 = full scale) */
extern volatile uint8_t fm_nvoices;              /* voices sounding */
extern uint32_t (*fm_ticks)(void);               /* the platform's clock, for fm_prof (the FM-1's; the host: none) */
extern volatile uint32_t fm_prof[4];             /* the slowest fm_render since zeroed: its commands, voices, the rest
                                                  * (ticks), the voices then (the testing builds' readout) */
extern volatile uint16_t fm_load_q8;             /* the platform's: the last render's time, of its budget x 256 (fm_render
                                                  * lets a voice go fast past ~85 %; 0, the host: never) */
extern volatile char fm_patch_label[11];         /* the current patch's name */
extern volatile uint8_t fm_patch_custom;         /* 1: a patch sent by fm_patch_set, not a P_VOICE slot */
