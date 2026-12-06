/* SPDX-License-Identifier: GPL-3.0-only */
/* ZEN-1 app: the project (everything that is saved) and the app's entry points. Included by the unity
 * build after gfx.c (drawing helpers in scope) and by the host simulator. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "../dsp/fumi.h"

#ifndef ZN_HUD                           /* the load readout in the header: dev builds (ZN_HUD=0|1 ./build.sh overrides) */
#ifdef FM_VERSION
#define ZN_HUD 0
#else
#define ZN_HUD 1
#endif
#endif
#if defined(FM_VERSION) && ZN_HUD                 /* a release with the USB testing tools in: never (review4) */
#error "a release build (FM_VERSION) leaves out the testing tools: unset ZN_HUD"
#endif
#define APP_NAME "NOEULIM"                /* on the screen (boot, crash, safe mode, welcome) */
#ifndef FM_VERSION                       /* a release build passes its own (tools/build.py --release) */
#define FM_VERSION "DEV"
#endif
#define PROJ_MAGIC 0x314D624Bu           /* "KbM1": ZEN-1 (FuMi's "FuM1" saved setup is not loaded) */
#define PROJ_FORMAT 6u                   /* (6: room for PROJ_NSLOT scenes; a format 5 project (four) is moved into
                                          * this layout as it loads: project.c project_upgrade. 5: NOEULIM's own scenes,
                                          * each in its slot; one from before 5 is not read: the defaults) */
#define PROJ_NSLOT 6                     /* the scenes' places in the project (scene.h slot 0..5) */

#define PROJ_NFX 22                      /* each scene's effects (ui.c AMB_FX_*) */

typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];              /* fumi.h P_* */
    uint8_t leds;                        /* the keys' lights (the global menu's Lights): 0 off, 1 full, 2 auto (the
                                          * keys of the notes MIDI in holds), 3 every track's notes sounding, 4..8
                                          * one track's (High, Drone, Accent, Bass, Play: ui.c AMB_LEDS_*) */
    uint8_t rsv_mode;                    /* (spare: FuMi's instrument or a scene, always a scene now; kept in place) */
    uint8_t scene;                       /* which scene */
    uint8_t rsv_style;                   /* (spare: the pixel art style, gone; kept in place) */
    uint8_t sound[PROJ_NSLOT];                    /* each scene's sounds' version its knobs were saved with (scene.h) */
    uint8_t frogs;                       /* (Hotaru's frogs, recorded or synthesized; unused now) */
    uint8_t key, scale, chord, drift;    /* the scenes' Key page, every mood and scene (0 each: as the mood has it):
                                          * key 1..12 C..B; scale 1..12 Pyeongjo, Bright, Gyemyeon, then the seven-note ones (cd_scale_of; the page lists them in its own order); chord 1 held; drift 1 off, 2 often */
    uint8_t bare;                        /* 1: the scene alone (HOME held; the knobs' card only while one turns), 0 the card kept */
    uint8_t rsv[2];                      /* room to grow: an older, shorter project loads (zeros here) */
    uint8_t mood[PROJ_NSLOT];                     /* each scene's mood (by its slot; 0 Natural) */
    uint8_t tweak[PROJ_NSLOT];                    /* bit m: scene's mood m has the player's tweaks (mk), else as it was made */
    uint8_t mk[PROJ_NSLOT][5][16];                /* each scene's moods' knobs as the player left them (each 0..255) */
    uint32_t save_seq;                   /* counts every save: at boot the newest of the journal and OBJ_PROJ wins */
    uint8_t tsound[PROJ_NSLOT][4];                /* each scene's tracks 1..4 sounds (the Sounds page, Program Change): 0 the scene's
                                          * own, 1..27 ui.c AMB_SOUND_SLOT[v - 1]; after save_seq: an older, shorter project
                                          * loads zeros (no new format) */
    uint16_t tedit[PROJ_NSLOT][4];                /* each scene's tracks 1..4 touch (EDIT): Bright, Attack, Decay, Level a 4-bit
                                          * nibble each from the lowest, -7..7 (0 the patch as it is; fumi.h FM_ED_*) */
    uint8_t fxok[PROJ_NSLOT];                     /* each scene's effects set (1), or not yet (0: the defaults, ui.c amb_fx_enter);
                                          * from here on past the 512-byte journal records (project.c) */
    uint8_t fx[PROJ_NSLOT][PROJ_NFX];             /* each scene's effects (the FX mode: ui.c AMB_FX_*), 0..100 each */
    uint8_t fx2[PROJ_NSLOT][4];                   /* and their kinds: the reverb's, the delay's (fumi.h FM_RV_*, FM_DL_*; 0 the
                                          * plate, wide), two spare (after fx: a project saved before loads zeros) */
    int8_t trk[PROJ_NSLOT][4][FM_TRN];            /* each scene's tracks 1..4: the track mode's settings past tsound, tedit and
                                          * the sends (fumi.h FM_TR_*, 0 as the sound is; after fx2, where bundle 17's
                                          * own sounds were: ui.c amb_migrate) */
    int8_t play[FM_TRN];                 /* the Play track's (the panel's keys, MIDI channel 1), every scene's */
    uint8_t psound;                      /* its sound: 0 the scene's High's, 1..27 as tsound */
    uint8_t pnosend;                     /* its reverb send, 100 less it (0: all) */
    uint16_t pedit;                      /* its touch, as tedit's */
    uint8_t theme;                       /* the UI's colors (the global menu): 0 light, 1 dark (after pedit: an older
                                          * project loads zeros, the light theme and everything on the bar) */
    uint8_t barhide;                     /* the bar's items hidden, a bit each (ui.c AMB_BAR_*), 0 shown */
    uint8_t midiflags;                   /* the global menu's MIDI (MF_*; after barhide: an older project loads zeros,
                                          * every port and message on, Thru off) */
    uint8_t mplay;                       /* Play Ch: the Play track's channel out, 0 channel 1, else 1..16 */
    uint8_t mtrack;                      /* Track Ch: tracks 1..5's first channel, in and out, 0 channel 2, else 1..12 */
    uint8_t msend;                       /* Send: 0 both, 1 the scene's notes only, 2 the keys' (the Play track's) */
    uint8_t kbd[4];                      /* the panel's keys (the Play track's Keys page, ui.c): Layout, Snap, Chord,
                                          * Voicing (after msend: an older project loads zeros, the keys as they were) */
    uint8_t tempo[PROJ_NSLOT][2];                 /* each scene's Tempo page: BPM (0 80, the default; 1 off; 40..200), Grid (0 1/4,
                                          * 1 1/8, 2 1/16; after kbd: an older project loads zeros, 80 on quarters) */
    uint8_t bass[PROJ_NSLOT];                     /* each scene's Bass (the Tempo page): 0 Medium, 1 Slow, 2 Fast (after tempo: an
                                          * older project loads zeros) */
    uint8_t bassl[PROJ_NSLOT];                    /* each scene's bass level (the Blend page): 0 as its Notes, else 1 + 0..100 */
    uint8_t tlevel[PROJ_NSLOT][4];                /* each scene's tracks 1..4 faders (the mixer's Level): 0 the scene's level,
                                                   * else 1 + 0..100 (after bassl: an older project loads zeros, as it was) */
    uint8_t plevel;                               /* the Play track's fader, every scene's: as tlevel (0: as High's level) */
    uint8_t dnosend[PROJ_NSLOT][4];               /* each scene's tracks 1..4 delay sends (the mixer's Delay), 100 less it */
    uint8_t pdnosend;                             /* the Play track's, every scene's */
    uint8_t tmidi[5];                             /* each track's MIDI out, every scene's (the track mode's MIDI page): bits 0..1
                                                   * Out (0 Both, 1 Internal, 2 MIDI), 2 Line (Counter), 3..5 Max Len (0 Off);
                                                   * no longer read (mout: the global menu's MIDI Out page) */
    uint8_t mout[4];                              /* MIDI Out (the global menu): Send (0 not yet: an older project, moved
                                                   * as it loads, ui.c amb_mout_init; 1 Off, 2 Melody, 3 High, 4 Accent,
                                                   * 5 Drone, 6 Bass, 7 Keys, 8 All, 9 Multi), Line (0 Same, 1 Counter),
                                                   * Max Len (0..5: 0.5, 1, 2, 4, 8 s, Full), Channel - 1 */
    uint8_t natl;                                 /* the nature's volume, every scene's (the mixer's Nature page, PRESETS):
                                                   * 0 as made (50), else 1 + 0..100 (after mout: an older project loads 0) */
} project_t;
enum { MF_USB_OFF = 1, MF_TRS_OFF = 2, MF_THRU = 4, MF_NO_TRANSPORT = 8, MF_NO_PROGRAM = 16, MF_NO_CC = 32 };
extern uint16_t project_len;             /* the bytes of the project loaded (an older one: fewer) */

extern project_t proj;

void project_defaults(void);
int project_load(void);                  /* 0 = loaded; else defaults are in place */
extern uint8_t project_fresh;            /* nothing was saved (a first start): the welcome card */
int project_save(void);                  /* 0 = saved and verified (the journal: no pause; else a sector erase) */
int project_save_quick(void);            /* 1: the next save goes to the journal (no pause in the sound) */
int project_save_begin(void);            /* a journal save a piece at a time: 0 begun, -1 no room */
int project_save_step(void);             /* its next piece: 1 more to come, 0 saved and verified, -1 failed */
int project_unchanged(void);             /* 1: the project is as last saved or loaded (saving it again: no use) */
int project_can_save(void);              /* 0: saves are off this power-on (the boot scan failed: both stores kept) */
int project_reclaim(void);               /* the journal full: erase a sector of it (a pause: call it in the quiet) */
void project_apply(void);                /* every value to the engine (boot, load) */

void ui_init(void);
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);
