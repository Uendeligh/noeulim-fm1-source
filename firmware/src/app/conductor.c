/* SPDX-License-Identifier: GPL-3.0-only */
/* Portions Copyright (C) 2026 Uendeligh (changed since 2026-10-27: LICENSING.md) */
/* ZEN-1's conductor: between a scene's world and the engine. A scene reports what happened (a petal landed
 * here, this hard; two touched; a gust began); the conductor decides what, if anything, is heard. It is what
 * keeps a scene relaxing however busy its world gets. Included by ui.c.
 *
 *   pitch     always a note of the instrument's tuning (fm_key_cents of a white key: 本数, the scale, 純正律),
 *             so nothing that touches is ever a wrong note. A position (0..1) picks a degree across a range;
 *             the harmony (below) pulls it toward the chord's tones.
 *   harmony   a chord: three of the five scale degrees, moving every one to three minutes. A drone (part 2)
 *             holds its root and fifth and glides when it moves.
 *   density   a token bucket (notes a second, set by the scene's activity), a minimum gap between notes, and
 *             no degree twice running: a burst of events becomes a few well-spaced notes, never a clatter.
 *   runs      a few notes in a row, queued at their own times (a gust's harp).
 *   breath    the drone is never a steady tone (on the FM-1 a steady one was "a fan whine"). Now (after
 *             AMB-1's pad, after Eno's tape loops of unequal length) it is three voices, each breathing on its
 *             own cycle (~11-19 s: in, held, out, a rest), each taking its chord note as it starts: the chord
 *             forms and dissolves. A chord's move: a voice on a note the new chord shares holds to the end of its
 *             breath, the others let go and come back on their new notes. Now and then a voice sits a breath out
 *             (never every one: a rest, more with the arc). Its voices are kept: nothing steals them
 *             (fm_part_keep).
 *   motif     the notes a scene plays come from a small set (5..7 of the range, the chord's tones among them),
 *             so phrases come back; one or two of them change when the chord moves. A position picks among them.
 *             (after Tessera's GRAVITY) The motif as it was made is its home: now and then a change brings back
 *             a note of home instead, so hours of drifting never leave the scene's own phrase far behind.
 *   echo      a note comes back, softer, some seconds later (now and then an octave up), and with a high echo
 *             again: the long delay of ambalek's "fall" (MIT), done with notes, since the FM-1 has no RAM for
 *             seconds of audio. Echoes spend no tokens, never steal a voice (dropped when the voices are full),
 *             and are counted apart (cd.echoes).
 *
 *   drift     every few dawns (the scene's day; Change: off, slow every third, often every one) the key moves a
 *             fourth or a fifth (never more than a fifth from the instrument's), or the scale turns to one of
 *             the others, and the drone glides there (ambalek's "fall" moves its root and scale too). The key is
 *             an offset here; the scale is the engine's, for the scene only: leaving puts the instrument's back,
 *             and turning SELECT or ALGORITHM makes the player's choice the place to drift from again.
 *   rests     (after AMB-1) every few minutes the notes go quiet for 8-18 s (15-30 s was
 *             long enough to wonder; the world goes on, unheard);
 *             more often the more the scene rests (cd.rest_amt: the arc, the activity)
 *   arc       (after AMB-1) a slow tide, 3-6 min end to end, between sparse (fewer notes, more echo, a
 *             darker sound: the scene adds cd_arc_depth to its Depth, more rests) and full; Arc is how far it swings
 *   loops     (after AMB-1, after Eno's tape loops) Melody: Loops: four loops of unequal length (13, 17, 23
 *             and 29 steps of ~0.75 s at Time 100), each with a few of the motif's notes: the scene's events say
 *             when, the loop at the event's place which (its note now, or its next): the melody comes back but never
 *             quite repeats. A chord's move changes a note of each, and now and then (after Tessera's SERIAL)
 *             turns a loop round: backwards, upside down (in the motif's order) or rotated
 *   tracks    four, each a role in every scene: 1 the high notes (plucks, the keys), 2 the drone, 3 the accent (runs,
 *             chimes, touches, a heavy fall's bowl), 4 the bass; part 5 is MIDI in's alone (ui.c)
 *   bass      part 4 is the bass in every scene: phrases of bars, a held chord note or a rest (cd_bass_tick, the Tempo
 *             page's Bass), 62..163 Hz, the octave nearest its last, its brightness drifting (fm_part_motion); bloomed on by the
 *             scene's swells (the chord's root again, through the tokens) and heavy falls (outside the token count
 *             but never closer than 4 s to the last).
 *
 * Voice ids: the drone FM_VOICE_ID + 0..5 (three voices, two ids each, a breath on the other), plucks and swells
 * + 16..31 (round robin), runs + 32..39, heavy + 40..43, the bass + 44 and + 46.
 * Parts: 1 the plucks, 2 the drone, 3 the accents, 4 the swells, 5 a bowl or a bell (a heavy fall's, an octave up). */
#define CD_NRUN 8
#define CD_NANS 6                               /* the keys an answer remembers (cd_answer) */
#define CD_NDV 3                           /* the drone's voices */
#define CD_NLOOP 4
#define CD_LOOPMAX 29
static const uint8_t CD_LOOP_LEN[CD_NLOOP] = {13, 17, 23, 29};
#define CD_NECHO 12
#define CD_MOTIF 7
#define CD_DRONE (FM_VOICE_ID + 0)
#define CD_PLUCK (FM_VOICE_ID + 16)
#define CD_RUN (FM_VOICE_ID + 32)
#define CD_HEAVY (FM_VOICE_ID + 40)
#define CD_BASS (FM_VOICE_ID + 44)               /* and + 46: a breath on the other, the last one fading under it */
#define CD_NQ 8
#define CD_QSTEP 2                              /* notes a step at most: their starts together are what costs the FM-1 */

static const uint8_t CD_CHORDS[5][3] = {{0, 2, 4}, {0, 3, 4}, {1, 3, 0}, {2, 4, 1}, {0, 2, 3}};   /* degrees 0..4 */
static const uint8_t CD_CHORDS7[5][3] = {{0, 2, 4}, {3, 5, 0}, {5, 0, 2}, {1, 3, 5}, {4, 6, 1}};  /* a seven-note
                                                  * scale's: I, IV, vi, ii, V (the root first, as above) */
/* where a chord goes next, one of three (the way common progressions lean: I to IV, vi or V; IV to V, ii or home; vi to
 * ii or IV; ii to V; V home or to vi), so the bass's root walks by fourths and steps, not at random */
static const uint8_t CD_CHORD_NEXT[5][3] = {{1, 2, 4}, {4, 3, 0}, {3, 1, 1}, {4, 4, 1}, {0, 0, 2}};

static struct {
    float tokens, rate;                    /* notes available, notes a second */
    uint32_t gap;                          /* the least time between two plucks, ms */
    uint32_t last_ms, now_ms;              /* the last note, the conductor's clock */
    int last_deg, pluck_n, run_n;
    int lo, n;                             /* the range: white keys lo .. lo+n-1 of the scale now (cd_span) */
    int lo5, n5;                           /* the scene's (cd_range), in a five-note scale's keys (0..15) */
    int chord, chord_bars;                 /* the chord now, the bars it has left (changing on a fourth bar) */
    int drone_on;
    float drone_lvl;
    int drone_sent;
    struct {                               /* a drone voice: breathing on its own */
        int on, bank, sit;                 /* sounding; which of its two ids; sitting this breath out */
        float t, len, hold;                /* seconds into this breath, its length, how long it sounds */
        float cents;                       /* its note, sounding or the last */
    } dv[CD_NDV];
    float rest_amt;                        /* 0..1: how much the drone and the notes rest (the arc, the activity) */
    uint32_t dv_breaths, dv_sits;          /* (the host's tests count them) */
    float act;                             /* the activity, 0..1 */
    float arc_amt, arc_ph, arc_per, arc;   /* the arc: how far (0..1), where (turns), a tide's length (s), now (-1..1) */
    float quiet_next, quiet_left;          /* the notes' rest: seconds to the next, seconds left of this one */
    uint32_t quiets;
    int loops_on;                          /* Melody: Loops */
    int8_t loop[CD_NLOOP][CD_LOOPMAX];     /* each loop's notes (white keys), -1 a silent step */
    uint8_t loop_pos[CD_NLOOP];
    float loop_acc;                        /* seconds into the step */
    uint32_t loop_notes;
    int depth_sent;                        /* the filter last asked for (the scene's Depth, and the arc's) */
    struct {
        uint32_t at;
        int key, part, vel, pan, dur;
    } run[CD_NRUN];
    uint32_t notes;                        /* every note played (the host's tests count them), echoes apart */
    int motif[CD_MOTIF], nmotif;           /* white keys, ascending */
    int home[CD_MOTIF], nhome;             /* the motif as made (cd_motif_new): where a shift may come back to */
    float echo_amt;                        /* 0..1 (the scene's Echo knob) */
    uint32_t echo_ms;                      /* this harmony's echo time */
    struct {
        uint32_t at;
        float cents;
        int vel, pan, left, part;
    } echo[CD_NECHO];
    uint32_t heavy_ms;                     /* the last heavy note */
    struct {
        uint8_t id, part, vel, pan;
        int16_t dur;
        float c;
    } q[CD_NQ];                            /* the scene's notes waiting for the grid (cd_play) */
    uint8_t qn;
    uint8_t bass_on, bass_bank;            /* the held bass (cd_bass_tick): sounding, which of its two ids, since, its pitch */
    int bass_left, bass_deg;               /* bars left of its phrase (sounding or resting), its key, */
    int bass_chord;                        /* the chord it was given on */
    float bass_c;
    float key_off;                         /* the drift's key, cents from the instrument's (0, +-500, +-700) */
    float m_key;                           /* the mood's key and scale (cd_tune), for the Key page's Mood again */
    int m_scale;
    int scale_cur, change_mode, dawns;     /* the drift's scale (the engine's for now), off/slow/often, dawns seen */
    int drone_wait;                        /* ms until the drone glides to a new key or scale (the engine's turn) */
    uint32_t light_since;                  /* Natural: since when the light's scale has differed (0: it does not) */
    int light_now;                         /* Natural just chosen: the light's scale at once */
    uint32_t changes;                      /* key or scale moves (the host's tests count them) */
    int heavy_n;
    uint32_t echoes;
    int8_t ans[CD_NANS];                   /* the last keys played, oldest first (the SEQ button's answer) */
    uint8_t ans_n;
    uint32_t ans_ms;                       /* .. the last one's time */
} cd;
/* the transport (ui.c amb_transport: held at power-on and by MIDI's Stop): the scene's own music holds (no note of its own, the drone let go,
 * the beds faded); a key's notes and MIDI in's still sound. Outside cd: kept over a scene change (cd_init clears cd) */
static uint8_t cd_halt;
/* each track left to MIDI (ui.c: CC 80 or 122, 0 on its channel; 127 gives it back): bit p set, the scene
 * plays nothing of its own on part p (an outside sequencer plays it); a key's notes still sound. Outside cd, as
 * cd_halt; all the scene's at power-on */
static uint8_t cd_mute;
static int cd_left(int part) { return (int)(cd_mute >> part & 1u); }
/* each track's Notes (the track mode, ui.c: fumi.h FM_TR_NOTES): -2 off (the scene plays nothing on it, saved),
 * -1 fewer (half its plucks, runs and touches let go), 0 as the scene has it, 1 more (a pluck or a touch spends half a
 * token), 2 steady (it plays through the rests: a pluck goes on, the drone never sits a breath out). Outside cd, as
 * cd_mute */
static int8_t cd_tn[FM_NPART];
/* the tempo (the Tempo page, each scene its own, 0 off: no meter, as made): the scene's events as ever, their notes on a
 * grid of cd_div a quarter. A step falls on a frame, so it is as exact as the frames are (17..60 ms) */
static int cd_bpm, cd_internal_bpm, cd_div = 1;
/* the player's mutes (ARP, REC with a key: ui.c), bits by part, not saved; muted now, to change at the next bar */
static uint8_t cd_umute, cd_upend;
static int cd_off(int part) { return cd_left(part) || cd_tn[part] <= -2 || (cd_umute >> part & 1u); }
/* the scale's degrees an octave (5, or 7 for the Key page's modes) and the keys of three octaves and one: the
 * conductor's white keys, beyond the panel's 16 by octaves (cd_cents) */
static int cd_nd(void) { return TN_SCALE_N[cd.scale_cur >= 0 && cd.scale_cur < SC_N ? cd.scale_cur : SC_YO]; }
static int cd_nw(void) { return 3 * cd_nd() + 1; }
static const uint8_t *cd_chord_now(void) { return cd_nd() == 7 ? CD_CHORDS7[cd.chord] : CD_CHORDS[cd.chord]; }

/* the Key page's key (proj.key 1..12: C..B): the scale's first note (white key 0, the drone's home) on it, the
 * nearest way, whatever the mood, 本数 or the drift; 0: the mood's (and the drift's) */
static float cd_koff(void)
{
    float c;
    if (!proj.key || proj.key > 12u)
        return cd.key_off;
    c = (float)proj.key * 100.0f - 1000.0f - fm_key_cents(0);   /* (C4 is 900 cents under A4) */
    return c - 1200.0f * fm_floorf(c / 1200.0f + 0.5f);
}
/* the Key page's scale (proj.scale 1..16: Pyeongjo, Bright, Gyemyeon, the seven-note ones, then the four off equal
 * temperament), else s (the mood's, or the light's) */
static int cd_scale_of(int s)
{
    static const int8_t S[16] = {SC_YO, SC_BRIGHT, SC_MINYO, SC_MAJOR, SC_DORIAN, SC_PHRYGIAN, SC_LYDIAN, SC_MIXOLYDIAN,
                                 SC_MINOR, SC_LOCRIAN, SC_HARMONIC, SC_MELODIC, SC_OVERTONE, SC_JUST, SC_SLENDRO,
                                 SC_PELOG};
    return proj.scale && proj.scale <= 16u ? S[proj.scale - 1u] : s;
}
static int cd_drift(void) { return proj.drift < 2u ? proj.drift ^ 1u : 2; }   /* 0 off, 1 slow, 2 often */

/* a note's pitch: white key k of the scale (beyond the 16 keys, by octaves: five or seven notes an octave) */
static float cd_cents(int white);
static float cd_echo_up(int k) { return cd_cents(k + cd_nd()); }   /* a key's echo: an octave up, five notes or seven */
static float cd_cents(int white)
{
    float o = 0.0f;
    int nd = cd_nd();
    while (white >= FM_NWHITE) {
        white -= nd;
        o += 1200.0f;
    }
    while (white < 0) {
        white += nd;
        o -= 1200.0f;
    }
    return fm_key_cents(white) + o + cd_koff();
}
static float cd_snap(float c)                   /* the nearest note of the scale (its key too), in any octave */
{
    float best = c, bd = 1e9f;
    int k;
    for (k = 0; k < cd_nd(); k++) {
        float s = cd_cents(k), d;
        while (s - c > 600.0f)
            s -= 1200.0f;
        while (c - s > 600.0f)
            s += 1200.0f;
        d = fm_fabsf(s - c);
        if (d < bd) {
            bd = d;
            best = s;
        }
    }
    return best;
}

/* the counter lines (a track's MIDI Line: Counter, cd_counter_on): each note a track plays is answered on MIDI alone
 * (fm_midi_note) by one moving the other way: the track's step mirrored from the line's last note, kept to the scale,
 * within a fifth or so of where the line began (a fourth under the track; over the bass), never the track's own note,
 * and a little after it (0.25 .. 1 s, half a beat with a tempo). Its own randomness: the scene's is not touched */
#define CD_NCQ 8
static struct {
    float last_in, last_out, home;
    uint8_t started;
} cd_cl[FM_NPART];
static struct {
    uint32_t at;
    float c;
    int16_t dur;
    uint8_t part, vel;
} cd_cq[CD_NCQ];
static uint8_t cd_cqn, cd_cmask;
static uint32_t cd_crnd = 0x9E3779B9u;
void cd_counter_on(int part, int on)               /* (ui.c: the track's Line) */
{
    if (part < 1 || part >= FM_NPART || (int)(cd_cmask >> part & 1u) == (on != 0))
        return;
    cd_cmask = (uint8_t)(on ? cd_cmask | 1u << part : cd_cmask & ~(1u << part));
    cd_cl[part].started = 0;
    if (!on) {                                     /* (off: its notes waiting go too) */
        int i, n = 0;
        for (i = 0; i < cd_cqn; i++)
            if (cd_cq[i].part != part)
                cd_cq[n++] = cd_cq[i];
        cd_cqn = (uint8_t)n;
    }
}
static void cd_counter(int part, float c, int vel, int dur_ms)
{
    float d, o;
    uint32_t r;
    if (part < 1 || part >= FM_NPART || !(cd_cmask >> part & 1u) || cd_cqn >= CD_NCQ)
        return;
    cd_crnd ^= cd_crnd << 13, cd_crnd ^= cd_crnd >> 17, cd_crnd ^= cd_crnd << 5;
    r = cd_crnd;
    if (!cd_cl[part].started) {
        cd_cl[part].home = cd_snap(c + (c < -1500.0f ? 700.0f : -500.0f));
        cd_cl[part].last_out = cd_cl[part].home;
        cd_cl[part].last_in = c;
        cd_cl[part].started = 1;
    }
    d = c - cd_cl[part].last_in;
    cd_cl[part].last_in = c;
    o = fm_fabsf(d) < 50.0f ? cd_cl[part].last_out + (r & 1u ? 200.0f : -200.0f)   /* (the track again: a step) */
                            : cd_cl[part].last_out - d;
    while (o > cd_cl[part].home + 800.0f)
        o -= 1200.0f;
    while (o < cd_cl[part].home - 800.0f)
        o += 1200.0f;
    o = cd_snap(o);
    if (fm_fabsf(o - c) < 50.0f)
        o = cd_snap(o + (o > cd_cl[part].home ? -250.0f : 250.0f));   /* (not with it: the next note of the scale) */
    cd_cl[part].last_out = o;
    cd_cq[cd_cqn].at = cd.now_ms + (cd_bpm ? 30000u / (uint32_t)cd_bpm : 250u + (r >> 8) % 750u);
    cd_cq[cd_cqn].c = o;
    cd_cq[cd_cqn].dur = (int16_t)(dur_ms > 0 ? (dur_ms * 3 / 4 < 200 ? 200 : dur_ms * 3 / 4 > 6000 ? 6000 : dur_ms * 3 / 4) : 3000);
    cd_cq[cd_cqn].part = (uint8_t)part;
    cd_cq[cd_cqn++].vel = (uint8_t)(vel * 85 / 100 < 1 ? 1 : vel * 85 / 100);
}
static void cd_counter_tick(void)                  /* the counter notes due: out (stopped: none) */
{
    int i = 0, n;
    while (i < cd_cqn)
        if (cd_halt || (int32_t)(cd.now_ms - cd_cq[i].at) >= 0) {
            if (!cd_halt)
                fm_midi_note(cd_cq[i].part, cd_cq[i].c, cd_cq[i].vel, cd_cq[i].dur);
            for (n = i + 1; n < cd_cqn; n++)
                cd_cq[n - 1] = cd_cq[n];
            cd_cqn--;
        } else
            i++;
}
static void cd_voice(int id, int part, float c, int vel, int pan, int dur_ms)   /* a scene's note, and its counter */
{
    fm_voice(id, part, c, vel, pan, dur_ms);
    cd_counter(part, c, vel, dur_ms);
}
static int cd_in_chord(int white)
{
    int d = white % cd_nd(), i;
    const uint8_t *ch = cd_chord_now();
    for (i = 0; i < 3; i++)
        if (ch[i] == d)
            return 1;
    return 0;
}

/* the drone's two notes, kept low and warm ("a little too high pitched at times"): the root
 * is the chord root's octave that falls in 190..300 Hz (the nearest to ~240 Hz if none does, whatever the key),
 * and the second note the lowest chord tone a minor third to a fifth above it, never above 400 Hz (failing that,
 * a scale tone in that span; failing that, the root again). Cents from A4: 190 Hz -1453, 300 Hz -663, 400 Hz -165 */
#define CD_DRONE_LO (-1453.0f)
#define CD_DRONE_HI (-663.0f)
#define CD_DRONE_TOP (-165.0f)
static void cd_drone_pick(int *lo, int *hi)
{
    int root = cd_chord_now()[0], k, best = root, pass;
    float bd = 1e9f, r;
    for (k = root; k < cd_nw(); k += cd_nd()) {
        float c = cd_cents(k), d = c < CD_DRONE_LO ? CD_DRONE_LO - c : c > CD_DRONE_HI ? c - CD_DRONE_HI : 0.0f;
        d = d * 4.0f + fm_fabsf(c + 1049.0f) * 0.001f;          /* in the window first, then nearest ~240 Hz */
        if (d < bd) {
            bd = d;
            best = k;
        }
    }
    *lo = best;
    *hi = best;
    r = cd_cents(best);
    for (pass = 0; pass < 2; pass++)                 /* a chord tone first, then any scale tone */
        for (k = best + 1; k < cd_nw(); k++) {
            float c = cd_cents(k);
            if (c - r < 250.0f)
                continue;
            if (c - r > 710.0f || c > CD_DRONE_TOP)
                break;
            if (pass == 1 || cd_in_chord(k)) {
                *hi = k;
                return;
            }
        }
}

/* the two pitches (cents from A4), in the window whatever the octave setting (OCT- / OCT+ move a scene's notes) */
static void cd_drone_cents(float *c)            /* c[0] the root, c[1] the upper note, c[2] a third note between */
{
    int lo, hi, k, mid = -1;
    cd_drone_pick(&lo, &hi);
    for (k = lo + 1; k < cd_nw() && k < hi; k++)    /* a chord tone between the two, if any */
        if (cd_in_chord(k)) {
            mid = k;
            break;
        }
    c[0] = cd_cents(lo);
    c[1] = cd_cents(hi);
    c[2] = mid >= 0 ? cd_cents(mid) : cd_cents(lo) + 1200.0f;   /* (else the root's octave, sung softer) */
    while (c[0] > CD_DRONE_HI) {                     /* whole octaves, all together */
        c[0] -= 1200.0f;
        c[1] -= 1200.0f;
        c[2] -= 1200.0f;
    }
    while (c[0] + 1200.0f <= CD_DRONE_HI && c[0] < CD_DRONE_LO) {
        c[0] += 1200.0f;
        c[1] += 1200.0f;
        c[2] += 1200.0f;
    }
    if (c[1] > CD_DRONE_TOP)
        c[1] = c[1] - 1200.0f > c[0] ? c[1] - 1200.0f : c[0];
    if (c[2] > CD_DRONE_TOP)
        c[2] = c[2] - 1200.0f > c[0] ? c[2] - 1200.0f : c[1];
}

/* a drone voice's new breath: its note (the chord's now), its length, whether it sits this one out */
static void cd_dv_breath(int i, const float *cents)
{
    int k, others = 0;
    for (k = 0; k < CD_NDV; k++)
        others += k != i && cd.dv[k].on;
    cd.dv[i].t = 0.0f;
    cd.dv[i].len = (11.0f + 2.5f * (float)i) * (0.85f + 0.3f * sc_frand());   /* (unequal: ~11, ~13.5, ~16 s, each
                                                                              * breath a little different) */
    cd.dv[i].hold = cd.dv[i].len * (0.55f + 0.1f * sc_frand());
    cd.dv[i].sit = others > 0 && sc_frand() < 0.08f + 0.3f * cd.rest_amt && cd_tn[2] != 2;   /* (a rest: never every voice) */
    cd.dv[i].cents = cents[i];
    cd.dv_breaths++;
    if (cd.dv[i].sit) {
        cd.dv_sits++;
        return;
    }
    cd.dv[i].bank ^= 1;
    cd_voice(CD_DRONE + 2 * i + cd.dv[i].bank, 2, cents[i], i == 2 ? 50 : 60 + (int)(sc_rnd() % 8u),
             i == 0 ? 64 : i == 1 ? 84 : 44, 0);
    cd.dv[i].on = 1;
}
static void cd_dv_off(int i)
{
    if (cd.dv[i].on)
        fm_voice_off(CD_DRONE + 2 * i + cd.dv[i].bank);   /* (part 2's release, ~4 s: it fades) */
    cd.dv[i].on = 0;
}

/* the drone to the chord now (breathing voices). change 0: the first breaths, staggered; 1: the chord (or
 * the key, the scale) moved: a voice whose note the new chord keeps holds on; the others let go and breathe in
 * again on their new notes in 1-3 s (a chord change never slides) */
static void cd_drone_set(int change)
{
    int i;
    float cents[3];
    if (!cd.drone_on || cd_halt || cd_off(2))
        return;
    cd_drone_cents(cents);
    for (i = 0; i < CD_NDV; i++) {
        if (!change) {
            cd.dv[i].on = 0;
            cd.dv[i].cents = cents[i];
            cd.dv[i].t = 0.0f;
            cd.dv[i].len = 1.0f + 2.5f * (float)i;   /* (the first breaths staggered: 1, 3.5, 6 s) */
            cd.dv[i].hold = 0.0f;
            continue;
        }
        if (fm_fabsf(cd.dv[i].cents - cents[i]) < 1.0f)
            continue;                                 /* (the new chord keeps it) */
        cd_dv_off(i);
        cd.dv[i].cents = cents[i];
        cd.dv[i].t = 0.0f;
        cd.dv[i].hold = 0.0f;
        cd.dv[i].len = 1.0f + 2.0f * sc_frand();      /* (back in soon, on its new note) */
    }
    if (!change)
        cd_dv_breath(0, cents);                       /* (one at once: the scene is never without its drone) */
}

static void cd_activity(float a);

static void cd_motif_sort(void)
{
    int i, j;
    for (i = 1; i < cd.nmotif; i++)
        for (j = i; j > 0 && cd.motif[j - 1] > cd.motif[j]; j--) {
            int t = cd.motif[j];
            cd.motif[j] = cd.motif[j - 1];
            cd.motif[j - 1] = t;
        }
}
static int cd_motif_has(int k)
{
    int i;
    for (i = 0; i < cd.nmotif; i++)
        if (cd.motif[i] == k)
            return 1;
    return 0;
}
/* a note of the range not yet in the motif, a chord tone more often than not (bounded: 24 tries) */
static int cd_motif_candidate(void)
{
    int t, k = cd.lo;
    for (t = 0; t < 24; t++) {
        k = cd.lo + (int)(sc_rnd() % (uint32_t)cd.n);
        if (cd_motif_has(k))
            continue;
        if (cd_in_chord(k) || sc_frand() < 0.35f)
            return k;
    }
    return cd_motif_has(k) ? -1 : k;
}
static void cd_motif_new(void)
{
    int i, want = 5 + (int)(sc_rnd() % 3u);
    if (want > cd.n)
        want = cd.n;
    cd.nmotif = 0;
    for (i = 0; i < 48 && cd.nmotif < want; i++) {
        int k = cd_motif_candidate();
        if (k >= 0)
            cd.motif[cd.nmotif++] = k;
    }
    cd_motif_sort();
    for (i = 0; i < cd.nmotif; i++)
        cd.home[i] = cd.motif[i];
    cd.nhome = cd.nmotif;
}
static int cd_home_has(int k)
{
    int i;
    for (i = 0; i < cd.nhome; i++)
        if (cd.home[i] == k)
            return 1;
    return 0;
}
/* a change back home: a note away from home replaced by a home note the motif lacks (0: it is home already) */
static int cd_motif_home(void)
{
    int away[CD_MOTIF], back[CD_MOTIF], na = 0, nb = 0, i;
    for (i = 0; i < cd.nmotif; i++)
        if (!cd_home_has(cd.motif[i]))
            away[na++] = i;
    for (i = 0; i < cd.nhome; i++)
        if (!cd_motif_has(cd.home[i]))
            back[nb++] = cd.home[i];
    if (!na || !nb)
        return 0;
    cd.motif[away[sc_rnd() % (uint32_t)na]] = back[sc_rnd() % (uint32_t)nb];
    return 1;
}
static void cd_motif_shift(void)            /* the chord moved: one or two notes change, the rest stay */
{
    int c = 1 + (int)(sc_rnd() & 1u), i;
    for (i = 0; i < c && cd.nmotif > 0; i++) {
        int k;
        if (sc_frand() < 0.4f && cd_motif_home())
            continue;
        k = cd_motif_candidate();
        if (k >= 0)
            cd.motif[sc_rnd() % (uint32_t)cd.nmotif] = k;
    }
    cd_motif_sort();
}

/* the scene's range (cd_range: in a five-note scale's keys) in the scale's own: a seven-note scale's as high and as
 * wide, with more keys in it */
static void cd_span(void)
{
    int nd = cd_nd(), lo = (cd.lo5 * nd + 2) / 5, n = (cd.n5 * nd + 2) / 5;
    cd.lo = lo;
    cd.n = n > cd_nw() - lo ? cd_nw() - lo : n;
}
static void cd_loops_fill(void);
/* the scale now (the engine's too): from five notes an octave to seven, or back, the range, the motif and the loops
 * anew in the new scale's keys */
static void cd_scale_set(int s)
{
    int was = cd_nd(), j;
    cd.scale_cur = s;
    fm_set(P_SCALE, s);
    if (cd_nd() == was)
        return;
    cd_span();
    cd_motif_new();
    if (cd.loops_on)
        cd_loops_fill();
    cd.last_deg = -1;
    for (j = 0; j < CD_NRUN; j++)
        cd.run[j].at = 0;
}

static void cd_change_mode(int m) { cd.change_mode = m < 0 ? 0 : m > 2 ? 2 : m; }
/* a scene's scale (fixed across moods in the same scene; Key page overrides via cd_scale_of):
 * changing mood within a scene never changes the root (key_off) or scale */
static void cd_tune(int scale, float key_off)
{
    int j;
    (void)key_off;
    cd.m_scale = scale;
    scale = cd_scale_of(scale >= 0 ? scale : proj.par[P_SCALE]);
    if (cd.scale_cur == scale)
        return;
    cd_scale_set(scale);
    for (j = 0; j < CD_NECHO; j++)            /* nothing of the old scale echoes into the new */
        cd.echo[j].at = 0;
    cd.drone_wait = 60;
}

/* a dawn in the scene: perhaps a new key or scale */
static void cd_dawn(void)
{
    int j;
    if (!cd.change_mode || !cd_drift() || (proj.key && proj.key <= 12u))
        return;                               /* (no drift, or the Key page holds the key) */
    if (cd_drift() == 1 && ++cd.dawns % 3 != 0)
        return;
    if (sc_frand() < 0.6f) {                  /* the key: a fourth or fifth, back home more often than away */
        static const float MOVE[4] = {700.0f, -500.0f, 500.0f, -700.0f};
        float to = cd.key_off;
        if (cd.key_off != 0.0f && sc_frand() < 0.6f)
            to = 0.0f;
        else
            for (j = 0; j < 8; j++) {
                float t = cd.key_off + MOVE[sc_rnd() & 3u];
                if (t >= -700.0f && t <= 700.0f && t != cd.key_off) {
                    to = t;
                    break;
                }
            }
        cd.key_off = to;
    } else
        return;                               /* (the scale is the light's now: cd_light) */
    cd.changes++;
    for (j = 0; j < CD_NECHO; j++)            /* nothing of the old key echoes into the new */
        cd.echo[j].at = 0;
    cd.drone_wait = 60;                       /* the engine takes the scale at its next block: then the glide */
}

static void cd_init(uint32_t seed)
{
    memset(&cd, 0, sizeof cd);
    cd_cqn = 0;                               /* (the counter notes waiting: by the clock that starts again here) */
    cd_activity(0.25f);
    cd.tokens = 2.0f;
    cd.lo = cd.lo5 = 3;
    cd.n = cd.n5 = 10;
    cd.last_deg = -1;
    cd.chord = proj.chord ? 0 : (int)(seed % 5u);
    cd.m_scale = -1;
    cd.echo_ms = 6000u + seed % 2500u;
    cd_motif_new();
    cd.drone_lvl = 60.0f;
    cd.drone_sent = -1;
    cd.depth_sent = -1;
    cd.arc_amt = 0.3f;
    cd.arc_ph = (float)(seed % 1000u) * 0.001f;
    cd.arc_per = 180.0f + 180.0f * (float)(seed % 997u) / 997.0f;
    cd.quiet_next = 240.0f + 240.0f * (float)(seed % 991u) / 991.0f;
    cd.chord_bars = 20 + (int)(seed % 20u);
    cd.scale_cur = proj.par[P_SCALE];
    cd.light_now = 1;                         /* (Natural: the light's scale from the start) */
}

/* activity 0..1: from one note every five seconds or so, unhurried, up to ~3 a second (on the
 * FM-1: the default should leave room; busier is a turn of the knob) */
static void cd_activity(float a)
{
    cd.act = fm_clampf(a, 0.0f, 1.0f);
    cd.rate = 0.15f + 2.85f * a;
    cd.gap = 140u + (uint32_t)((1.0f - a) * (1.0f - a) * 1500.0f);
}
static void cd_range(int lo, int n)               /* (in a five-note scale's white keys: cd_span) */
{
    cd.lo5 = lo < 0 ? 0 : lo > 12 ? 12 : lo;
    cd.n5 = n < 3 ? 3 : cd.lo5 + n > FM_NWHITE ? FM_NWHITE - cd.lo5 : n;
    cd_span();
    cd_motif_new();
}
static void cd_echo_amount(float a) { cd.echo_amt = fm_clampf(a, 0.0f, 1.0f); }

static void cd_drone_level(int pct) { cd.drone_lvl = (float)pct; }

static void cd_drone(int on)
{
    int k;
    if (on == cd.drone_on)
        return;
    cd.drone_on = on;
    fm_part_keep(2, on);
    fm_part_motion(4, on ? 3 : 0);            /* (the bass: its brightness drifting, ±6 dB, no tremolo) */
    if (on)
        cd_drone_set(0);
    else
        for (k = 0; k < 2 * CD_NDV; k++)
            fm_voice_off(CD_DRONE + k);
}

/* the loops: a few of the motif's notes on each, at random steps (three to five: the longer, the more) */
static void cd_loops_fill(void)
{
    int l, i, n;
    for (l = 0; l < CD_NLOOP; l++) {
        for (i = 0; i < CD_LOOPMAX; i++)
            cd.loop[l][i] = -1;
        n = 3 + l / 2 + (int)(sc_rnd() % 2u);
        for (i = 0; i < n; i++) {
            int s = (int)(sc_rnd() % CD_LOOP_LEN[l]);
            cd.loop[l][s] = (int8_t)(cd.nmotif > 0 ? cd.motif[sc_rnd() % (uint32_t)cd.nmotif] : cd.lo + (int)(sc_rnd() % (uint32_t)cd.n));
        }
        cd.loop_pos[l] = (uint8_t)(sc_rnd() % CD_LOOP_LEN[l]);
    }
}
/* a loop turned round, its notes kept: 0 backwards, 1 upside down (a motif note to its mirror in the motif's
 * order; one outside the motif stays), 2 rotated by 1 .. its length - 1 */
static void cd_loop_turn(int l, int how)
{
    int n = CD_LOOP_LEN[l], i, j;
    int8_t t[CD_LOOPMAX];
    for (i = 0; i < n; i++)
        t[i] = cd.loop[l][i];
    if (how == 2)
        how = 1 + (int)(sc_rnd() % (uint32_t)(n - 1));   /* (the steps to rotate by) */
    else
        how = how ? -1 : 0;
    for (i = 0; i < n; i++) {
        int8_t v = how > 0 ? t[(i + how) % n] : how == 0 ? t[n - 1 - i] : t[i];
        if (how < 0 && v >= 0)
            for (j = 0; j < cd.nmotif; j++)
                if (cd.motif[j] == v) {
                    v = (int8_t)cd.motif[cd.nmotif - 1 - j];
                    break;
                }
        cd.loop[l][i] = v;
    }
}
static void cd_loops_shift(void)                /* the chord moved: a note of each loop to a note of the motif now */
{
    int l, i;
    for (l = 0; l < CD_NLOOP; l++) {
        if (sc_frand() < 0.25f)
            cd_loop_turn(l, (int)(sc_rnd() % 3u));
        for (i = 0; i < CD_LOOP_LEN[l]; i++) {
            int s = (int)(sc_rnd() % CD_LOOP_LEN[l]);
            if (cd.loop[l][s] >= 0) {
                cd.loop[l][s] = (int8_t)(cd.nmotif > 0 ? cd.motif[sc_rnd() % (uint32_t)cd.nmotif] : cd.loop[l][s]);
                break;
            }
        }
    }
}
static void cd_melody(int loops)                /* Melody: Free (0) or Loops (1) */
{
    if (loops && !cd.loops_on)
        cd_loops_fill();
    cd.loops_on = loops != 0;
}
static int cd_loop_pick(float pos)              /* the note of the loop at this place: its step now, or its next */
{
    int l = (int)(fm_clampf(pos, 0.0f, 0.999f) * (float)CD_NLOOP), i, s;
    for (i = 0; i < CD_LOOPMAX; i++) {
        s = (cd.loop_pos[l] + i) % CD_LOOP_LEN[l];
        if (cd.loop[l][s] >= 0) {
            cd.loop_notes++;
            return cd.loop[l][s];
        }
    }
    return cd.lo + cd.n / 2;
}
static void cd_arc_amount(float a) { cd.arc_amt = fm_clampf(a, 0.0f, 1.0f); }
static int cd_arc_depth(void) { return (int)(30.0f * fm_maxf(0.0f, -cd.arc)); }   /* the sparse end: darker */
static int cd_quiet(void) { return cd.quiet_left > 0.0f; }
static void cd_depth_send(int base)             /* a scene's Depth (its own, its weather's), and the arc's: when it moves */
{
    int d = base + cd_arc_depth();
    d = d > 100 ? 100 : d < 0 ? 0 : d;
    if (d != cd.depth_sent) {
        fm_depth(d);
        cd.depth_sent = d;
    }
}   /* the notes resting (the scene's own: unheard) */

/* the degree for a position: the motif's note there (never the last one again); without a motif, the nearest
 * white key in the range, moved to a chord tone next to it most of the time */
static int cd_pick(float pos)
{
    int k = cd.lo + (int)(pos * (float)cd.n), d;
    if (cd.loops_on)
        return cd_loop_pick(pos);
    if (cd.nmotif > 1) {
        int i = (int)(fm_clampf(pos, 0.0f, 0.999f) * (float)cd.nmotif);
        if (cd.motif[i] == cd.last_deg)
            i += (i + 1 < cd.nmotif) ? 1 : -1;
        return cd.motif[i];
    }
    if (k >= cd.lo + cd.n)
        k = cd.lo + cd.n - 1;
    if (k < cd.lo)
        k = cd.lo;
    if (!cd_in_chord(k) && sc_frand() < 0.7f) {
        for (d = 1; d < 3; d++) {
            if (k + d < cd.lo + cd.n && cd_in_chord(k + d)) {
                k += d;
                break;
            }
            if (k - d >= cd.lo && cd_in_chord(k - d)) {
                k -= d;
                break;
            }
        }
    }
    if (k == cd.last_deg)
        k += (k + 1 < cd.lo + cd.n) ? 1 : -1;
    return k;
}

static int cd_allow(uint32_t gap_ms)
{
    if (cd_quiet() || cd_halt)
        return 0;
    if (cd.tokens < 1.0f || cd.now_ms - cd.last_ms < gap_ms)
        return 0;
    cd.tokens -= 1.0f;
    cd.last_ms = cd.now_ms;
    return 1;
}
static int cd_allow_on(uint32_t gap_ms, int part)   /* as cd_allow, through the track's Notes (cd_tn) */
{
    if (cd_tn[part] < 0 && sc_frand() < 0.5f)
        return 0;
    if (cd_tn[part] == 2) {                      /* (steady: as cd_allow, but for the rests) */
        if (cd_halt || cd.tokens < 1.0f || cd.now_ms - cd.last_ms < gap_ms)
            return 0;
        cd.tokens -= 1.0f;
        cd.last_ms = cd.now_ms;
        return 1;
    }
    if (cd_tn[part] <= 0)
        return cd_allow(gap_ms);
    if (cd_quiet() || cd_halt || cd.tokens < 0.5f || cd.now_ms - cd.last_ms < gap_ms)
        return 0;
    cd.tokens -= 0.5f;
    cd.last_ms = cd.now_ms;
    return 1;
}

static int cd_pan(float pos) { return (int)(10.0f + 107.0f * fm_clampf(pos, 0.0f, 1.0f)); }

static void cd_echo_add(float cents, int vel, int pan, int part)
{
    int j;
    float ea = fm_minf(1.0f, cd.echo_amt + 0.25f * fm_maxf(0.0f, -cd.arc));   /* (the arc's sparse end: more echo) */
    if (ea <= 0.0f)
        return;
    for (j = 0; j < CD_NECHO; j++)
        if (!cd.echo[j].at) {
            cd.echo[j].at = cd.now_ms + cd.echo_ms + (sc_rnd() % 300u);
            cd.echo[j].cents = cents;
            cd.echo[j].vel = (int)((float)vel * (0.4f + 0.3f * ea));
            cd.echo[j].pan = 127 - pan / 2 - 32;     /* from the other side, nearer the middle */
            cd.echo[j].left = ea > 0.6f ? 2 : 1;
            cd.echo[j].part = part;
            return;
        }
}

/* a scene's note: at once, or with a tempo at the grid's next step (a full queue: the note dropped) */
static void cd_play(int id, int part, float c, int vel, int pan, int dur_ms)
{
    if (!cd_bpm) {
        cd_voice(id, part, c, vel, pan, dur_ms);
    } else if (cd.qn < CD_NQ) {
        cd.q[cd.qn].id = (uint8_t)id;
        cd.q[cd.qn].part = (uint8_t)part;
        cd.q[cd.qn].vel = (uint8_t)vel;
        cd.q[cd.qn].pan = (uint8_t)pan;
        cd.q[cd.qn].dur = (int16_t)(dur_ms > 32767 ? 32767 : dur_ms);
        cd.q[cd.qn++].c = c;
    }
}
static void cd_q_flush(void)
{
    int i, n = 0;
    while (n < CD_QSTEP && n < cd.qn) {
        if (!cd_off(cd.q[n].part) && (!cd_halt || cd.q[n].part == FM_PLAY_PART))   /* (stopped: a key's echo still,
                                                                                    * as with no tempo; the scene's none) */
            cd_voice(cd.q[n].id, cd.q[n].part, cd.q[n].c, cd.q[n].vel, cd.q[n].pan, cd.q[n].dur);
        n++;
    }
    for (i = n; i < cd.qn; i++)
        cd.q[i - n] = cd.q[i];
    cd.qn = (uint8_t)(cd.qn - n);
}

/* a note at a position (0..1 across), strength 0..1, on part 1 (a pluck) or 4 (a swell): 1 if it was played */
static int cd_note(float pos, float strength, int dur_ms, int part)
{
    int k, vel;
    float c;
    if (cd_off(part) || !cd_allow_on(cd.gap, part))
        return 0;
    k = cd_pick(pos);
    vel = 38 + (int)(70.0f * fm_clampf(strength, 0.0f, 1.0f));
    cd_play(CD_PLUCK + (cd.pluck_n++ & 15), part, cd_cents(k), vel, cd_pan(pos), dur_ms);
    cd.last_deg = k;
    cd.notes++;
    c = cd_cents(k);
    if (sc_frand() < 0.3f * cd.echo_amt && k + cd_nd() < cd_nw())
        c = cd_cents(k + cd_nd());            /* the echo an octave up (an octave of white keys) */
    cd_echo_add(c, vel, cd_pan(pos), part);
    return 1;
}
static int cd_pluck(float pos, float strength, int dur_ms) { return cd_note(pos, strength, dur_ms, 1); }

/* the panel's keys (the Play track's Keys page, proj.kbd): Layout 0 Fold (each key a note of the scale, as the scenes
 * have it), 1 Piano (the key's own pitch, its id its semitone from F3; Snap: to the nearest note of the scale). Chord:
 * one finger, the scale's notes stacked on it (the degrees above the key: a seven-note scale's, a five-note scale's;
 * after Elektron Digitone II's Chord mode), Voicing: Root as stacked, Center the upper half an octave down (the key in
 * the middle), Spread every other one an octave up */
static int8_t cd_kpress = -1;                   /* the key pressed now (ui.c), for the Piano */
static const int8_t CD_KCHORD[2][5][4] = {
    {{0, 2, 3, -1}, {0, 1, 3, -1}, {0, 2, 3, 4}, {0, 1, 2, 3}, {0, 3, 5, -1}},   /* (five notes an octave) */
    {{0, 2, 4, -1}, {0, 3, 4, -1}, {0, 2, 4, 6}, {0, 2, 6, 8}, {0, 4, 7, -1}}};  /* (seven) */
static int cd_key_near(float c)                 /* the white key nearest pitch c */
{
    int k, best = 0;
    float bd = 1e9f;
    for (k = 0; k < cd_nw(); k++) {
        float d = fm_fabsf(cd_cents(k) - c);
        if (d < bd)
            bd = d, best = k;
    }
    return best;
}
static void cd_key_chord(int k, float shift, int vel, int pan, int dur_ms)   /* the chord's notes above the one played */
{
    int nd = cd_nd(), v = proj.kbd[3], n = 0, i;
    const int8_t *C = CD_KCHORD[nd == 7][(proj.kbd[2] - 1u) % 5u];
    while (n < 4 && C[n] >= 0)
        n++;
    for (i = 0; i < n; i++) {
        int d = C[i];
        if (v == 1 && i > n / 2)
            d -= nd;
        else if (v == 2 && (i & 1))
            d += nd;
        if (d)                                  /* (0: the key, played) */
            cd_voice(CD_PLUCK + (cd.pluck_n++ & 15), FM_PLAY_PART, cd_cents(k + d) + shift, vel * 85 / 100, pan, dur_ms);
    }
}

/* a note on a given white key, for a scene that sets its own pitch (the scenes' keys: the note pressed is the note
 * heard; ZEN-1's koi pond planted its food so). No tokens, only a gap (0: none, a key's: on the Play track, its echo
 * too); echoed like any note */
static int cd_note_key(int k, float pos, float strength, int dur_ms, int part, uint32_t gap_ms)
{
    int vel;
    float c, kshift = 0.0f;
    if (!gap_ms)
        part = FM_PLAY_PART;
    if (cd.now_ms - cd.last_ms < gap_ms && cd.last_ms)
        return 0;
    k = cd.lo + (k - cd.lo5);                 /* (the scene's keys count a five-note scale's: the scale's own here) */
    if (gap_ms && (cd_quiet() || cd_halt || cd_off(part)))
        return 0;                             /* (the scene's own, while the notes rest; a key's are always heard) */
    cd.last_ms = cd.now_ms;
    k = k < 0 ? 0 : k > 25 ? 25 : k;
    if (!gap_ms && proj.kbd[0] && cd_kpress >= 0) {
        float kc = (float)cd_kpress * 100.0f - 1600.0f + 1200.0f * (float)proj.par[P_OCTAVE];
        k = cd_key_near(kc);
        if (!proj.kbd[1])
            kshift = kc - cd_cents(k);
    }
    if (!gap_ms && proj.play[FM_TR_NOTES]) {  /* a key: remembered for the answer */
        int j;
        if (cd.ans_n == CD_NANS) {
            for (j = 1; j < CD_NANS; j++)
                cd.ans[j - 1] = cd.ans[j];
            cd.ans_n--;
        }
        cd.ans[cd.ans_n++] = (int8_t)k;
        cd.ans_ms = cd.now_ms;
    }
    vel = 38 + (int)(70.0f * fm_clampf(strength, 0.0f, 1.0f));
    if (!cd_in_chord(k)) {                    /* a note outside the chord: a passing note, softer and shorter */
        vel = vel * 2 / 3;
        dur_ms = dur_ms * 3 / 5;
    }
    c = cd_cents(k) + kshift;
    if (part == FM_PLAY_PART)                 /* (the player's: at once) */
        cd_voice(CD_PLUCK + (cd.pluck_n++ & 15), part, c, vel, cd_pan(pos), dur_ms);
    else
        cd_play(CD_PLUCK + (cd.pluck_n++ & 15), part, c, vel, cd_pan(pos), dur_ms);
    if (!gap_ms && proj.kbd[2])
        cd_key_chord(k, kshift, vel, cd_pan(pos), dur_ms);
    cd.last_deg = k;
    cd.notes++;
    if (sc_frand() < 0.3f * cd.echo_amt && k + cd_nd() <= 25)   /* (an octave of this scale's white keys) */
        c = cd_echo_up(k);
    cd_echo_add(c, vel, cd_pan(pos), part);
    return 1;
}

/* the scene's keys: white key b plays note b + shift (sixteen notes, each its own, rising) */

/* the chord's root in the bass's octave nearest the bass's last note (a fourth down rather than a fifth up), kept in
 * 62..163 Hz (the speaker carries it through the patch's upper partials). Cents from A4 */
static float cd_bass_fold(float c)
{
    float ref = cd.bass_c != 0.0f ? cd.bass_c : -2675.0f;
    while (c > ref + 600.0f)
        c -= 1200.0f;
    while (c < ref - 600.0f)
        c += 1200.0f;
    if (c > -1700.0f)
        c -= 1200.0f;
    if (c < -3400.0f)
        c += 1200.0f;
    return c;
}
static float cd_bass_cents(void) { return cd_bass_fold(cd_cents(cd_chord_now()[0])); }
/* the drone goes with its track: let go, or breathing in again */
static void cd_drone_gate(void)
{
    int i;
    if (cd_off(2))
        for (i = 0; i < 2 * CD_NDV; i++)
            fm_voice_off(CD_DRONE + i);
    else
        cd_drone_set(0);
}
static void cd_umute_set(int part, int on, int how)   /* (how: fm_part_mute's) */
{
    int was = cd_off(part);
    cd_umute = (uint8_t)(on ? cd_umute | 1u << part : cd_umute & ~(1u << part));
    fm_part_mute(part, on ? how : 0);
    if (part == 2 && cd_off(2) != was)
        cd_drone_gate();
}
/* Track Mute (bar 0): now, the notes cut. Pattern Mute (bar 1): the change waits for the next bar, again cancels it,
 * the notes ring out */
static void cd_mute_tap(int part, int bar)
{
    uint8_t m = (uint8_t)(1u << part);
    if (bar) {
        cd_upend ^= m;
        return;
    }
    cd_upend &= (uint8_t)~m;
    cd_umute_set(part, !(cd_umute & m), 2);
}
/* the bar: the scene has no meter, so four of the loops' steps (3 s); with a MIDI clock running, four quarters from Start */
#define CD_BAR_S 3.0f
#define CD_CLK_WIN 48u                          /* 2 quarter-note beats (47 intervals) for jitter-free BPM */
static float cd_bar_s, cd_step_s, cd_bar_len = CD_BAR_S;
static uint32_t cd_clk_last, cd_clk_ring[CD_CLK_WIN];
static uint8_t cd_clk_head, cd_clk_fill, cd_clk_step, cd_clk_fast, cd_clk_active;
static float cd_clk_period, cd_clk_bpm_f;       /* cd_clk_period != 0 indicates locked external clock */
static uint8_t cd_mclk_n, cd_mclk_src, cd_bar_due, cd_step_due, cd_bar_hit;
static int cd_bspeed = 1;                       /* the Tempo page's Bass: 0 Slow, 1 Medium, 2 Fast (cd_bass_mode) */
static void cd_bass_mode(int m) { cd_bspeed = m < 0 ? 0 : m > 2 ? 2 : m; }
static uint32_t cd_bar_n;
static void cd_clock_from(int cmd, int src)     /* cmd: 0 pulse (F8), 1 Start (FA), 2 Continue (FB), -1 Stop/port off;
                                                 * src: 1 USB, 2 TRS, 0 unspecified (host) */
{
    uint32_t now = cmd == 0 ? plat_midi_ts() : plat_ms();
    if ((cmd < 0 && (!src || src == cd_mclk_src)) ||
        (cd_clk_active && (int32_t)(now - cd_clk_last) >= 1000)) {
        cd_clk_active = cd_mclk_src = cd_mclk_n = 0;
        cd_clk_head = cd_clk_fill = cd_clk_step = cd_clk_fast = 0;
        cd_clk_period = cd_clk_bpm_f = 0.0f;
        cd_bpm = cd_internal_bpm;
        cd_step_due = cd_bar_due = 0;
        cd_step_s = cd_bar_s = 0.0f;
    }
    if (cmd < 0)
        return;
    if (cmd == 1 || !cd_clk_active) {
        int changed = src && cd_mclk_src && src != cd_mclk_src;
        cd_mclk_src = (uint8_t)src;
        cd_clk_active = 1;
        cd_clk_last = now;
        if (cmd == 1) {
            cd_mclk_n = cd_bar_due = 0;
            cd_bar_s = cd_step_s = 0.0f;
            cd_step_due = 1;
            if (changed || !cd_clk_period) {
                cd_clk_head = cd_clk_fill = cd_clk_step = cd_clk_fast = 0;
                cd_clk_period = cd_clk_bpm_f = 0.0f;
                cd_bpm = cd_internal_bpm;
            }
        }
    }
    if (cmd || (src && src != cd_mclk_src))
        return;
    if (cd_clk_fill) {
        int32_t dt = (int32_t)(now - cd_clk_last);
        if (dt < 0)
            now = cd_clk_last;
        else if (dt > 500)
            cd_clk_fill = cd_clk_step = cd_clk_fast = 0;
    }
    cd_clk_last = now;
    cd_clk_ring[cd_clk_head] = now;
    cd_clk_head = (uint8_t)((cd_clk_head + 1u) % CD_CLK_WIN);
    if (cd_clk_fill < CD_CLK_WIN)
        cd_clk_fill++;
    if (cd_clk_fill >= 13u && (!cd_clk_period || ++cd_clk_step >= 6u)) {
        uint8_t n = (uint8_t)(cd_clk_fill - 1u);
        uint32_t span = 0;
        float raw = 0.0f, alpha = 0.18f;
        cd_clk_step = 0;
        if (cd_clk_fill == CD_CLK_WIN) {
            uint8_t k;
            for (k = 0; k < 4u; k++) {
                uint8_t hi = (uint8_t)((cd_clk_head + CD_CLK_WIN - 1u - k) % CD_CLK_WIN);
                uint8_t lo = (uint8_t)((cd_clk_head + CD_CLK_WIN - CD_CLK_WIN + 3u - k) % CD_CLK_WIN);
                span += cd_clk_ring[hi] - cd_clk_ring[lo];
            }
            if (span >= 176u * 8u)
                raw = 440000.0f / (float)span;      /* 4 overlapping 44-interval spans = 176 intervals */
        } else {
            uint8_t old = (uint8_t)((cd_clk_head + CD_CLK_WIN - cd_clk_fill) % CD_CLK_WIN);
            span = now - cd_clk_ring[old];
            if (span >= (uint32_t)n * 8u)
                raw = (2500.0f * (float)n) / (float)span;
        }
        if (cd_clk_bpm_f > 0.0f) {
            uint8_t old12 = (uint8_t)((cd_clk_head + CD_CLK_WIN - 13u) % CD_CLK_WIN);
            uint32_t span12 = now - cd_clk_ring[old12];
            if (span12 >= 96u) {
                float raw12 = 30000.0f / (float)span12;
                if (fm_fabsf(raw12 - cd_clk_bpm_f) > 5.0f) {
                    if (++cd_clk_fast >= 2u) {
                        raw = raw12;
                        alpha = 0.4f;
                    }
                } else {
                    cd_clk_fast = 0;
                }
            }
        }
        if (raw >= 20.0f && raw <= 300.0f) {
            cd_clk_bpm_f = cd_clk_bpm_f > 0.0f ? cd_clk_bpm_f + (raw - cd_clk_bpm_f) * alpha : raw;
            cd_clk_period = 30000.0f / cd_clk_bpm_f;
            if (!cd_bpm || cd_clk_fill < 24u || fm_fabsf(cd_clk_bpm_f - (float)cd_bpm) >= 0.70f) {
                int b = (int)(cd_clk_bpm_f + 0.5f);
                cd_bpm = b < 20 ? 20 : b > 300 ? 300 : b;
            }
        }
    }
    if (++cd_mclk_n >= 96u) {
        cd_mclk_n = 0;
        cd_bar_due = 1;
    }
    if (cd_mclk_n % (24 / cd_div) == 0)
        cd_step_due = 1;
}
static void cd_clock(int start) { cd_clock_from(start, 0); }
static void cd_tempo(int bpm, int div)          /* (the Tempo page) */
{
    cd_internal_bpm = bpm;
    if (!cd_clk_period)
        cd_bpm = bpm;
    cd_div = div;
}
static void cd_bar_tick(float dt)
{
    int i;
    if (cd_clk_active && plat_ms() - cd_clk_last >= 1000u)
        cd_clock_from(-1, 0);
    float bar = cd_bpm ? 240.0f / (float)cd_bpm : CD_BAR_S, step = bar / (float)(4 * cd_div);
    cd_bar_s += dt;
    if (!cd_clk_active && (cd_step_s += dt) >= step) {
        cd_step_s -= step;
        cd_step_due = 1;
    }
    if (cd_step_due || !cd_bpm) {
        cd_step_due = 0;
        cd_q_flush();
    }
    if (cd_clk_active ? !cd_bar_due : cd_bar_s < bar)
        return;
    cd_bar_len = cd_clk_active && !cd_clk_period ? cd_bar_s : bar;
    cd_bar_due = 0;
    cd_bar_s = cd_clk_active ? 0.0f : cd_bar_s - bar;
    cd_step_s = cd_bar_s;                       /* (the steps start on the bar) */
    cd_bar_hit = 1;
    cd_bar_n++;
    for (i = 1; i < FM_NPART; i++)
        if (cd_upend >> i & 1u)
            cd_umute_set(i, !(cd_umute >> i & 1u), 1);
    cd_upend = 0;
}

/* the bass, by the bar (the Tempo page's BPM, 80 as made; Off: a bar of 3 s): phrases of Slow 8..16 bars, Medium 4..8,
 * Fast 1..4, now and then twice that; each one a held note (the root mostly, else the chord's top or middle note, the
 * octave nearest the last) or a rest (more the more the scene rests, the track's Notes Less; never on Steady). The
 * chord moving under a note that is not in it: the new root at that bar. Each note on the other of its two ids, held
 * 4 s past its phrase, the last one letting go under it (part 4's release, ~5 s: they cross, never a gap) */
#define CD_BASS_OVER 4000u
static const uint8_t CD_BASS_BARS[3][2] = {{8, 16}, {4, 8}, {1, 4}};
static const uint8_t CD_BASS_ROOT[3] = {80, 60, 45};   /* % the root, by speed */
static void cd_bass_off(void)
{
    if (cd.bass_on) {
        fm_voice_off(CD_BASS);
        fm_voice_off(CD_BASS + 2);
    }
    cd.bass_on = 0;
}
/* A phrase longer than the engine's longest note (32.767 s: its command's 16 bits) was let go there, bars before its
 * end. Such a note is held till its off instead (dur 0): every way out of a phrase gives one (the next note, a rest,
 * cd_bass_off, cd_stop), and cd_bass_tick gives them again each bar. Not with the track's Length turned down: the
 * engine's count then, shortened as it always was. The counter line gets the length as asked either way */
static const int8_t *cd_bass_rec;                  /* the bass track's settings (ui.c amb_trec_apply: FM_TR_LEN), or 0 */
static void cd_bass_note(int deg, int bars)
{
    float c = cd_bass_fold(cd_cents(deg));
    int vel, dur = (int)((float)bars * cd_bar_len * 1000.0f) + (int)CD_BASS_OVER;
    if (cd.bass_on)
        fm_voice_off(CD_BASS + 2 * cd.bass_bank);
    cd.bass_bank ^= 1u;
    vel = 70 + (int)(sc_rnd() % 10u);
    fm_voice(CD_BASS + 2 * cd.bass_bank, 4, c, vel, 64,
             dur > 32767 && !(cd_bass_rec && cd_bass_rec[FM_TR_LEN] < 0) ? 0 : dur);
    cd_counter(4, c, vel, dur);
    cd.bass_on = 1;
    cd.bass_c = c;
    cd.bass_deg = deg;
    cd.bass_chord = cd.chord;
}
static void cd_bass_tick(int hit)
{
    const uint8_t *ch = cd_chord_now();
    int len, r, fresh;
    float rest;
    if (!cd.drone_on || cd_halt || cd_off(4)) {
        cd_bass_off();
        cd.bass_left = 0;
    }
    if (hit) {                                     /* each bar: the note before let go again, and this one's when none
                                                    * should sound (an off lost to a full queue: no note held for good;
                                                    * one already let go takes no notice) */
        fm_voice_off(CD_BASS + 2 * (int)(cd.bass_bank ^ 1u));
        if (!cd.bass_on)
            fm_voice_off(CD_BASS + 2 * (int)cd.bass_bank);
    }
    if (!hit || !cd.drone_on || cd_halt || cd_off(4))
        return;
    fresh = cd.bass_left == 0;                     /* (from silence: a scene, the track back, PLAY: no rest first) */
    if (--cd.bass_left > 0) {
        if (cd.bass_on && cd.bass_chord != cd.chord && !cd_in_chord(cd.bass_deg))
            cd_bass_note(ch[0], cd.bass_left);
        cd.bass_chord = cd.chord;
        return;
    }
    len = CD_BASS_BARS[cd_bspeed][0] + (int)(sc_rnd() % (uint32_t)(CD_BASS_BARS[cd_bspeed][1] -
                                                                 CD_BASS_BARS[cd_bspeed][0] + 1));
    if (sc_rnd() % 5u == 0)
        len *= 2;                                  /* (now and then a longer one) */
    rest = 0.15f + 0.35f * cd.rest_amt + (cd_tn[4] < 0 ? 0.2f : cd_tn[4] > 0 ? -0.1f : 0.0f);
    if (!fresh && cd_tn[4] != 2 && (cd_quiet() || sc_frand() < rest)) {
        cd_bass_off();
        cd.bass_left = (len + 1) / 2;              /* (a rest, half a phrase) */
        return;
    }
    r = (int)(sc_rnd() % 100u);
    cd_bass_note(r < CD_BASS_ROOT[cd_bspeed] ? ch[0] : r < CD_BASS_ROOT[cd_bspeed] + 25 ? ch[2] : ch[1], len);
    cd.bass_left = len;
}

/* a swell: the bass blooms (the scene's distant things, the night) */
static int cd_swell(float pos, float strength, int dur_ms)
{
    int vel = 38 + (int)(70.0f * fm_clampf(strength, 0.0f, 1.0f));
    if (cd_off(4) || !cd_allow_on(cd.gap, 4))
        return 0;
    cd_play(CD_HEAVY + (cd.heavy_n++ & 3), 4, cd_bass_cents(), vel, cd_pan(pos), dur_ms);
    cd.notes++;
    cd_echo_add(cd_bass_cents(), vel, cd_pan(pos), 4);
    return 1;
}

/* a heavy fall: the bass, harder; its own spacing, not the tokens */
static int cd_heavy(float pos, float strength)
{
    int vel, lo = !cd_off(4), hi = !cd_off(3);     /* (its low note, its bowl: each on its own track) */
    float c = cd_bass_cents();
    if (cd_halt || !(lo || hi) || (cd.now_ms - cd.heavy_ms < 4000u && cd.heavy_ms))
        return 0;
    cd.heavy_ms = cd.now_ms;
    vel = 50 + (int)(50.0f * fm_clampf(strength, 0.0f, 1.0f));
    if (lo)
        cd_play(CD_HEAVY + (cd.heavy_n++ & 3), 4, c, vel, cd_pan(pos), 2500);
    if (hi)                                   /* and a soft, deep bowl two octaves up, on the accent track */
        cd_play(FM_VOICE_ID + 45, 3, c + 2400.0f, vel * 3 / 4, cd_pan(pos), 2600);
    cd.notes++;
    if (lo)
        cd_echo_add(c, vel, cd_pan(pos), 4);
    return 1;
}

/* a run of n notes, up (dir 1) or down (-1), from a position, step_ms apart, on part 3 (a gust's harp) */
static void cd_run(float pos, int dir, int n, uint32_t step_ms, float strength)
{
    int i, j, k = cd_pick(pos);
    if (cd_halt || cd_off(3) || (cd_tn[3] < 0 && sc_frand() < 0.5f))
        return;
    for (i = 0, j = 0; i < n && j < CD_NRUN; j++) {
        if (cd.run[j].at)
            continue;
        cd.run[j].at = cd.now_ms + 1u + (uint32_t)i * step_ms;
        cd.run[j].key = k;
        cd.run[j].vel = 34 + (int)(36.0f * strength) - i * 3;
        cd.run[j].pan = cd_pan(pos + (float)(dir * i) * 0.06f);
        cd.run[j].dur = 700;
        cd.run[j].part = 0;
        do {
            k += dir;
        } while (k >= 0 && k < cd_nw() && !cd_in_chord(k) && sc_frand() < 0.5f);
        if (k < 0 || k >= cd_nw())
            break;
        i++;
    }
}

/* the answer (the SEQ button, proj.play[FM_TR_NOTES]): 2.5 s after a phrase on the keys the scene plays it back on
 * the accent track, softer and softer, as it was, backwards or upside down, ending on a chord tone (the run slots) */
static void cd_answer(void)
{
    int i, j, n = cd.ans_n, way = (int)(sc_rnd() % 3u);
    uint32_t step = 420u + sc_rnd() % 240u;
    for (i = 0, j = 0; i < n && j < CD_NRUN; j++) {
        int k;
        if (cd.run[j].at)
            continue;
        k = cd.ans[way == 1 ? n - 1 - i : i];
        if (way == 2)
            k = 2 * cd.ans[0] - k;
        k = k < cd.lo ? cd.lo : k >= cd.lo + cd.n ? cd.lo + cd.n - 1 : k;
        while (i == n - 1 && k > 0 && !cd_in_chord(k))
            k--;
        cd.run[j].at = cd.now_ms + 1u + (uint32_t)i * step;
        cd.run[j].key = k;
        cd.run[j].vel = 62 - 32 * i / n;
        cd.run[j].pan = cd_pan((float)(k - cd.lo) / (float)cd.n);
        cd.run[j].dur = 1400;
        cd.run[j].part = 0;
        i++;
    }
}

/* a sea bird: two to four quick calls high in the range, soft, each a step off the last, on the High track (the run
 * slots) */
static void cd_bird(float pos, float strength)
{
    int i, j, n = 2 + (int)(sc_rnd() % 3u), k = cd.lo + cd.n - 1 - (int)(sc_rnd() % 3u);
    uint32_t at = cd.now_ms + 1u;
    if (cd_halt || cd_off(1))
        return;
    for (i = 0, j = 0; i < n && j < CD_NRUN; j++) {
        if (cd.run[j].at)
            continue;
        cd.run[j].at = at;
        cd.run[j].key = k < 0 ? 0 : k;
        cd.run[j].part = 1;
        cd.run[j].vel = 26 + (int)(26.0f * fm_clampf(strength, 0.0f, 1.0f)) - i * 3;
        cd.run[j].pan = cd_pan(pos);
        cd.run[j].dur = 220;
        at += 110u + sc_rnd() % 130u;
        k += sc_rnd() & 1u ? 1 : -1;
        i++;
    }
}

/* a wind chime (a gust; ZEN-1's Sakura had it, the Snowfield's next draft): n strikes at uneven gaps, each a chord tone from the upper half of the
 * range, soft, on part 3 (the run slots). A chime is struck by the wind, not played up a scale; one or two a gust
 * (a run of 3..5 was busy) */
static void cd_chime(float pos, int n, float strength)
{
    int i, j, t, k;
    uint32_t at = cd.now_ms + 1u;
    if (cd.n < 2 || cd_halt || cd_off(3))
        return;
    for (i = 0, j = 0; i < n && j < CD_NRUN; j++) {
        if (cd.run[j].at)
            continue;
        k = cd.lo + cd.n / 2;
        for (t = 0; t < 8; t++) {                    /* a chord tone, not the last note (bounded) */
            k = cd.lo + cd.n / 2 + (int)(sc_rnd() % (uint32_t)(cd.n - cd.n / 2));
            if (cd_in_chord(k) && k != cd.last_deg)
                break;
        }
        cd.run[j].at = at;
        cd.run[j].key = k;
        cd.run[j].vel = 30 + (int)(30.0f * fm_clampf(strength, 0.0f, 1.0f)) - i * 6;
        cd.run[j].pan = cd_pan(pos + (sc_frand() - 0.5f) * 0.2f);
        cd.run[j].dur = 900;
        cd.run[j].part = 0;
        at += 180u + sc_rnd() % 520u;
        i++;
    }
}

/* the conductor's time moves on: tokens refill, runs play, the harmony drifts */
static void cd_step(uint32_t dt_ms)
{
    int j, hit;
    cd.now_ms += dt_ms;
    cd_counter_tick();
    {   /* the arc, the rests, the loops' clock */
        float dt = (float)dt_ms * 0.001f;
        cd.arc_ph += dt / cd.arc_per;
        if (cd.arc_ph >= 1.0f) {
            cd.arc_ph -= 1.0f;
            cd.arc_per = 180.0f + 180.0f * sc_frand();
        }
        cd.arc = cd.arc_amt * fm_sin_turns(cd.arc_ph);
        cd.rest_amt = fm_clampf(0.12f + 0.6f * cd.arc_amt * (0.5f - 0.5f * fm_sin_turns(cd.arc_ph)) - 0.15f * cd.act,
                                0.0f, 1.0f);
        if (cd.quiet_left > 0.0f)
            cd.quiet_left -= dt;
        else if ((cd.quiet_next -= dt) <= 0.0f) {
            cd.quiet_left = 8.0f + 10.0f * sc_frand();
            cd.quiet_next = 240.0f + 240.0f * (1.0f - cd.rest_amt) * sc_frand() + 30.0f;
            cd.quiets++;
        }
        cd.loop_acc += dt;
        while (cd.loop_acc >= (cd_bpm ? 60.0f / (float)cd_bpm : 0.75f)) {
            int l;
            cd.loop_acc -= cd_bpm ? 60.0f / (float)cd_bpm : 0.75f;
            for (l = 0; l < CD_NLOOP; l++)
                cd.loop_pos[l] = (uint8_t)((cd.loop_pos[l] + 1) % CD_LOOP_LEN[l]);
        }
    }
    cd.tokens += cd.rate * (1.0f + 0.6f * cd.arc) * (float)dt_ms * 0.001f;
    if (cd.tokens > 3.0f)
        cd.tokens = 3.0f;
    if (cd.ans_n && cd.now_ms - cd.ans_ms >= 2500u) {
        if (cd.ans_n > 1 && !cd_halt && !cd_off(3))
            cd_answer();
        cd.ans_n = 0;
    }
    for (j = 0; j < CD_NRUN; j++)
        if (cd.run[j].at && (int32_t)(cd.now_ms - cd.run[j].at) >= 0) {
            int p = cd.run[j].part ? cd.run[j].part : 3;   /* (the Accent's, but a bird's) */
            if (!cd_off(p))                      /* (left to MIDI on its way: the rest of the run goes unplayed) */
                cd_play(CD_RUN + (cd.run_n++ & 7), p, cd_cents(cd.run[j].key), cd.run[j].vel < 12 ? 12 : cd.run[j].vel,
                         cd.run[j].pan, cd.run[j].dur);
            cd.run[j].at = 0;
            cd.notes++;
        }
    if (cd.drone_on && !cd_halt && !cd_off(2)) {   /* the breaths: each voice in, held, out, a rest, on its own clock */
        float dt = (float)dt_ms * 0.001f, cents[3];
        int send = (int)(cd.drone_lvl + 0.5f), need = 0, sounding = 0;
        for (j = 0; j < CD_NDV; j++)
            sounding += cd.dv[j].on;
        for (j = 0; j < CD_NDV; j++) {
            cd.dv[j].t += dt;
            if (cd.dv[j].on && cd.dv[j].t >= cd.dv[j].hold) {
                if (sounding > 1 || cd.dv[j].t >= cd.dv[j].len) {
                    cd_dv_off(j);                     /* breathing out (the last one holds until another is in) */
                    sounding--;
                }
            }
            if (cd.dv[j].t >= cd.dv[j].len)
                need |= 1 << j;
        }
        if (need) {
            cd_drone_cents(cents);
            for (j = 0; j < CD_NDV; j++)
                if (need >> j & 1)
                    cd_dv_breath(j, cents);
        }
        if (send != cd.drone_sent && fm_part_level(2, send))
            cd.drone_sent = send;                  /* (dropped: sent again the next step) */
    }
    cd_bar_tick((float)dt_ms * 0.001f);
    hit = cd_bar_hit;
    cd_bar_hit = 0;
    cd_bass_tick(hit);
    for (j = 0; j < CD_NECHO; j++)
        if (cd.echo[j].at && (int32_t)(cd.now_ms - cd.echo[j].at) >= 0) {
            if (fm_nvoices < FM_NVOICE - 1 && cd.echo[j].vel >= 10 && !cd_off(cd.echo[j].part)) {   /* never steals:
                                                                                 * dropped when full (or left to MIDI) */
                cd_play(CD_PLUCK + (cd.pluck_n++ & 15), cd.echo[j].part, cd.echo[j].cents, cd.echo[j].vel, cd.echo[j].pan,
                         1200);
                cd.echoes++;
            }
            if (--cd.echo[j].left > 0) {
                cd.echo[j].at += cd.echo_ms;
                cd.echo[j].vel = cd.echo[j].vel * 55 / 100;
            } else {
                cd.echo[j].at = 0;
            }
        }
    if (cd.drone_wait > 0) {
        cd.drone_wait -= (int)dt_ms;
        if (cd.drone_wait <= 0)
            cd_drone_set(1);                  /* to the new key or scale: a crossfade */
    }
    if (hit && --cd.chord_bars <= 0 && cd_bar_n % 4u == 0) {   /* (16..48 bars, on a fourth bar) */
        cd.chord = proj.chord ? 0 : CD_CHORD_NEXT[cd.chord][sc_rnd() % 3u];   /* (Held: the home chord) */
        cd.chord_bars = 16 + 8 * (int)(sc_rnd() % 5u);
        cd_drone_set(1);
        cd_motif_shift();
        if (cd.loops_on)
            cd_loops_shift();
        cd.echo_ms = 6000u + sc_rnd() % 2500u;
    }
}

/* the Key page turned: the mood's key and scale again through it, the drone gliding there, nothing old echoing */
static void cd_retune(void)
{
    int j;
    if (proj.chord)
        cd.chord = 0;
    cd_tune(cd.m_scale, cd.m_key);
    cd.qn = 0;
    for (j = 0; j < CD_NECHO; j++)
        cd.echo[j].at = 0;
    cd.drone_wait = 60;
}

static void cd_stop(void)
{
    int i;
    cd.key_off = 0.0f;
    fm_set(P_SCALE, proj.par[P_SCALE]);       /* the instrument's scale, whatever the drift did */
    cd.drone_on = 0;
    fm_part_keep(2, 0);
    fm_part_motion(4, 0);
    fm_voice_all_off();                       /* every scene note, whoever started it: one command (96 would flood
                                               * the engine's queue when a scene leaves and the next one enters) */
    for (i = 0; i < CD_NRUN; i++)
        cd.run[i].at = 0;
    for (i = 0; i < CD_NECHO; i++)
        cd.echo[i].at = 0;
}

static void cd_track(int part, int scene)         /* (cd_mute's comment): scene 1 plays it again, 0 leaves it to MIDI */
{
    uint8_t was = cd_mute;
    if (part < 1 || part > 4)
        return;
    cd_mute = (uint8_t)(scene ? cd_mute & ~(1u << part) : cd_mute | 1u << part);
    if (cd_mute != was && part == 2)
        cd_drone_gate();
}
static void cd_notes(int part, int n)             /* a track's Notes (cd_tn): the drone let go when off, or back */
{
    int was;
    if (part < 1 || part >= FM_NPART)
        return;
    was = cd_off(part);
    cd_tn[part] = (int8_t)(n < -2 ? -2 : n > 2 ? 2 : n);
    if (part == 2 && cd_off(2) != was)
        cd_drone_gate();
}

static void cd_hold(int stop)                     /* (cd_halt's comment) */
{
    int i;
    cd_halt = (uint8_t)(stop != 0);
    cd.qn = 0;
    fm_beds_hush(cd_halt);
    for (i = 0; i < CD_NRUN; i++)
        cd.run[i].at = 0;
    for (i = 0; i < CD_NECHO; i++)
        cd.echo[i].at = 0;
    if (cd_halt)
        for (i = 0; i < 2 * CD_NDV; i++)
            fm_voice_off(CD_DRONE + i);
    else
        cd_drone_set(0);                          /* (back: the drone breathes in again) */
}
