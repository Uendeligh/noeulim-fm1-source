/* SPDX-License-Identifier: GPL-3.0-only */
/* Portions Copyright (C) 2026 Uendeligh */
/* FuMi-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the defaults;
 * every value is range-checked (a firmware must never crash on its own saved data). Part of the unity
 * build, after app.h.
 *
 * ZEN-1 adds a save journal (plat.h PLAT_JR_*): saving to OBJ_PROJ erases a flash sector, which stops the
 * interrupts (the audio and the key lights) for up to ~0.4 s, and a scene is never silent. So a save appends a
 * record to journal sectors erased at power-on instead (a few page programs, interrupts on in between), and
 * OBJ_PROJ is only the fallback when the journal has no erased slot left.
 *
 *   slot     2048 bytes, 16 of them in the 8 sectors: the project from offset 0, then the commit record (magic,
 *            sequence, length, CRC) in the slot's last 16 bytes, written last. (NOEULIM: 512 bytes "KbJ1" until
 *            2026-10-31, 1024 "KbJ2" until 2026-11-08, each outgrown (the effects; six scenes). Those records are
 *            still read at boot, the newest wins whichever size; new ones are "KbJ3", so none is taken for another;
 *            the older ones hold a format 5 project, moved into this layout as it is read: project_upgrade.) A
 *            record is valid only with its magic, a sane length and its CRC, and only if the project then passes
 *            project_valid().
 *   writing  only into a slot read back as all 0xFF first (NOR programming only clears bits; the data area may
 *            hold leftovers), page by page, then read back and checked. A failure skips the slot.
 *   boot     the newest valid record (by the project's save_seq) against OBJ_PROJ: the higher save_seq wins.
 *            Then the write position: just after the newest record if the rest of its sector is erased, else the
 *            next sector; up to JR_ERASE_AHEAD sectors from there are erased if they are not (never the one
 *            holding the newest record), before the audio starts, the watchdog fed around each.
 *   a cut    a power cut mid-record leaves no commit (or a bad CRC): the record before it stays the newest.
 *   full     the caller may reclaim a sector (project_reclaim) in a quiet moment: the whole sector after the newest
 *            record's (it holds only older records), so the journal goes on instead of every later save erasing
 *            OBJ_PROJ (on the FM-1 those erases were 22 dropouts in a session). */
#include <stddef.h>                              /* (offsetof: the format 5 layout) */
project_t proj;

#define JR_SLOT 2048u
#define JR_NSLOT ((int)(PLAT_JR_SECTOR * PLAT_JR_NSECTOR / JR_SLOT))   /* 16 */
#define JR_PER_SECTOR ((int)(PLAT_JR_SECTOR / JR_SLOT))                /* 2 */
#define JR_HDR_OFF (JR_SLOT - 16u)
#define JR_MAGIC 0x334A624Bu                                             /* "KbJ3" */
#define JR_V2_SLOT 1024u                                                 /* the records before, "KbJ2" */
#define JR_V2_MAGIC 0x324A624Bu
#define JR_OLD_SLOT 512u                                                 /* and before them, "KbJ1" */
#define JR_OLD_MAGIC 0x314A624Bu
#define JR_CHUNK 64u                     /* bytes a program: each holds the interrupts (on the FM-1: W 5.1 ms,
                                          * that with the render it held back; smaller pieces, shorter holds) */
#define JR_ERASE_AHEAD 7                                                 /* >= 14 quick saves a power-on (then
                                                                          * the reclaim) */
typedef struct {
    uint32_t magic, seq, len, crc;
} jr_hdr_t;
typedef char jr_project_fits[(sizeof(project_t) <= JR_HDR_OFF && sizeof(jr_hdr_t) == 16u) ? 1 : -1];

/* the project as format 5 kept it (four scenes), frozen: never change it. Only its offsets are used (no copy in RAM) */
typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];
    uint8_t leds, rsv_mode, scene, rsv_style, sound[4], frogs, key, scale, chord, drift, bare, rsv[2], mood[4], tweak[4],
        mk[4][5][16];
    uint32_t save_seq;
    uint8_t tsound[4][4];
    uint16_t tedit[4][4];
    uint8_t fxok[4], fx[4][PROJ_NFX], fx2[4][4];
    int8_t trk[4][4][FM_TRN], play[FM_TRN];
    uint8_t psound, pnosend;
    uint16_t pedit;
    uint8_t theme, barhide, midiflags, mplay, mtrack, msend, kbd[4], tempo[4][2], bass[4], bassl[4];
} project_v5_t;
typedef char proj_v5_size[sizeof(project_v5_t) == 968u ? 1 : -1];
/* its fields from the first that moves (each scene's arrays: four places then, PROJ_NSLOT now; the scenes' first) */
#define PJ_V5(f) {(uint16_t)offsetof(project_v5_t, f), (uint16_t)offsetof(project_t, f), \
                  (uint16_t)sizeof(((project_v5_t *)0)->f), (uint16_t)sizeof(((project_t *)0)->f)}
static const uint16_t PJ_V5_MOVE[][4] = {
    PJ_V5(sound), PJ_V5(frogs), PJ_V5(key), PJ_V5(scale), PJ_V5(chord), PJ_V5(drift), PJ_V5(bare), PJ_V5(rsv),
    PJ_V5(mood), PJ_V5(tweak), PJ_V5(mk), PJ_V5(save_seq), PJ_V5(tsound), PJ_V5(tedit), PJ_V5(fxok), PJ_V5(fx),
    PJ_V5(fx2), PJ_V5(trk), PJ_V5(play), PJ_V5(psound), PJ_V5(pnosend), PJ_V5(pedit), PJ_V5(theme), PJ_V5(barhide),
    PJ_V5(midiflags), PJ_V5(mplay), PJ_V5(mtrack), PJ_V5(msend), PJ_V5(kbd), PJ_V5(tempo), PJ_V5(bass), PJ_V5(bassl)};
#define PJ_V5_N ((int)(sizeof PJ_V5_MOVE / sizeof PJ_V5_MOVE[0]))
/* a format 5 project in p (as loaded: the bytes in place) moved into this layout, in place: the last field first
 * (each moves up), the scenes past the fourth zeros. Anything else left as it is */
static void project_upgrade(project_t *p)
{
    uint8_t *b = (uint8_t *)p;
    int i;
    if (p->magic != PROJ_MAGIC || p->format != 5u)
        return;
    for (i = PJ_V5_N - 1; i >= 0; i--) {
        const uint16_t *f = PJ_V5_MOVE[i];
        int k;
        for (k = f[2] - 1; k >= 0; k--)               /* (up, the last byte first: no memmove on the FM-1) */
            b[f[1] + k] = b[f[0] + k];
        memset(b + f[1] + f[2], 0, (size_t)(f[3] - f[2]));
    }
    memset(b + offsetof(project_t, bassl) + sizeof p->bassl, 0, sizeof *p - offsetof(project_t, bassl) - sizeof p->bassl);
    p->format = PROJ_FORMAT;
}

static uint8_t jr_buf[JR_SLOT];                      /* RAM: the flash driver wants RAM sources */
static project_t jr_tmp;
static struct {
    int next, free;                                  /* the next slot to write, erased slots from it in a row */
    int scan_failed;                                 /* preserve both stores until a complete boot scan */
    int last;                                        /* the slot of the newest good record, -1 none: never reclaimed
                                                      * (failed writes move next on past it, 2026-11-17 review4) */
    uint32_t seq;                                    /* the journal's own record count */
    uint32_t boot_erases, writes, fails, reclaims;
} jr;

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = fm_param_info(i)->def;
    proj.leds = 1;
    proj.mout[0] = 2;                                /* (MIDI Out: the melody on channel 1, 2 s at most) */
    proj.mout[2] = 2;
}

static int project_valid(const project_t *p)
{
    int i;
    if (p->magic != PROJ_MAGIC || p->format != PROJ_FORMAT)
        return 0;
    for (i = 0; i < P_NPARAMS; i++) {
        const fm_param_t *pi = fm_param_info(i);
        if (p->par[i] < pi->lo || p->par[i] > pi->hi)
            return 0;
    }
    if (p->leds > 8u || p->bare > 1u || p->theme > 1u || p->barhide >= 64u ||
        p->midiflags >= 64u || p->mplay > 16u || p->mtrack > 12u || p->msend > 2u ||
        p->kbd[0] > 1u || p->kbd[1] > 1u || p->kbd[2] > 5u || p->kbd[3] > 2u)
        return 0;                        /* (proj.scene is clamped where it is used: scenes come and go) */
    for (i = 0; i < PROJ_NSLOT; i++)
        if ((p->tempo[i][0] > 1u && (p->tempo[i][0] < 40u || p->tempo[i][0] > 200u)) || p->tempo[i][1] > 2u ||
            p->bass[i] > 2u || p->bassl[i] > 101u)
            return 0;
    for (i = 0; i < PROJ_NSLOT * 4; i++)
        if (p->tlevel[i / 4][i % 4] > 101u || p->dnosend[i / 4][i % 4] > 100u)
            return 0;
    if (p->plevel > 101u || p->pdnosend > 100u || p->natl > 101u)
        return 0;
    for (i = 0; i < 5; i++)
        if ((p->tmidi[i] & 3u) > 2u || p->tmidi[i] >> 3 > 5u)
            return 0;
    if (p->mout[0] > 9u || p->mout[1] > 1u || p->mout[2] > 5u || p->mout[3] > 15u)
        return 0;
    return 1;
}

/* ------------------------------------------------------------ journal --- */
static uint32_t jr_crc(const uint8_t *p, uint32_t n)   /* CRC-32 (zlib's), a bit at a time: a slot at most */
{
    uint32_t c = 0xFFFFFFFFu, i, k;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8u; k++)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static int jr_read_slot(int s)                        /* into jr_buf: 0 = read */
{
    return plat_jr_read((uint32_t)s * JR_SLOT, jr_buf, JR_SLOT);
}

static int jr_buf_erased(void)
{
    uint32_t i;
    for (i = 0; i < JR_SLOT; i++)
        if (jr_buf[i] != 0xFFu)
            return 0;
    return 1;
}

static int jr_slot_erased(int s)
{
    return jr_read_slot(s) == 0 && jr_buf_erased();
}

/* the record in jr_buf (its header hdr bytes in, magic m) is valid: its project into jr_tmp, its header into *h */
static int jr_rec_valid(uint32_t hdr, uint32_t m, jr_hdr_t *h)
{
    memcpy(h, jr_buf + hdr, sizeof *h);
    if (h->magic != m || h->len < 8u || h->len > sizeof(project_t) || h->len > hdr)
        return 0;
    if (jr_crc(jr_buf, h->len) != h->crc)
        return 0;
    memset(&jr_tmp, 0, sizeof jr_tmp);
    memcpy(&jr_tmp, jr_buf, h->len);                  /* (an older, shorter project: zeros after) */
    project_upgrade(&jr_tmp);
    return project_valid(&jr_tmp);
}
static int jr_slot_valid(int s, jr_hdr_t *h)          /* slot s holds a valid record */
{
    return jr_read_slot(s) == 0 && jr_rec_valid(JR_HDR_OFF, JR_MAGIC, h);
}

/* boot: prefer a journal project newer than OBJ_PROJ; prepare writes only after a complete scan */
static uint32_t jr_len;
static int jr_boot(project_t *out, int have_obj)
{
    int s, newest = -1, cursor, k, run, use_journal = 0;
    uint8_t erased[JR_NSLOT];
    uint32_t size, off, best = 0, best_h = 0, obj_seq = out->save_seq;
    jr_hdr_t h;
    memset(&jr, 0, sizeof jr);
    jr.next = -1;
#ifdef OM_WEB
    return 0;                                         /* the browser has only OBJ_PROJ (localStorage) */
#endif
    for (size = JR_SLOT; size >= JR_OLD_SLOT; size /= 2u) {
        uint32_t magic = size == JR_SLOT ? JR_MAGIC : size == JR_V2_SLOT ? JR_V2_MAGIC : JR_OLD_MAGIC;
        for (off = 0; off < PLAT_JR_SECTOR * PLAT_JR_NSECTOR; off += size) {
            if (plat_jr_read(off, jr_buf, size) != 0) {
                jr.scan_failed = 1;
                continue;                                 /* still load the best readable project */
            }
            if (size == JR_SLOT)
                erased[off / JR_SLOT] = (uint8_t)jr_buf_erased();
            if (jr_rec_valid(size - 16u, magic, &h)) {
                if (h.seq > jr.seq)
                    jr.seq = h.seq;
                if (newest < 0 || jr_tmp.save_seq > best || (jr_tmp.save_seq == best && h.seq > best_h)) {
                    newest = (int)(off / JR_SLOT);
                    best = jr_tmp.save_seq;
                    best_h = h.seq;
                    use_journal = !have_obj || best > obj_seq;
                    if (use_journal) {
                        jr_len = h.len;
                        *out = jr_tmp;
                    }
                }
            }
        }
    }
    if (jr.scan_failed)
        return use_journal;
    cursor = newest < 0 ? 0 : (newest + 1) % JR_NSLOT;
    if (cursor % JR_PER_SECTOR) {                     /* the rest of the newest record's sector: all erased? */
        for (k = cursor; k % JR_PER_SECTOR; k++)
            if (!erased[k])
                break;
        if (k % JR_PER_SECTOR)
            cursor = (cursor / JR_PER_SECTOR + 1) * JR_PER_SECTOR % JR_NSLOT;
    }
    for (k = 0; k < JR_ERASE_AHEAD; k++) {            /* whole sectors from the cursor's (or the next), erased */
        int sec = (cursor / JR_PER_SECTOR + k + (cursor % JR_PER_SECTOR ? 1 : 0)) % (int)PLAT_JR_NSECTOR;
        if (newest >= 0 && sec == newest / JR_PER_SECTOR)
            break;                                     /* never the newest record */
        for (s = sec * JR_PER_SECTOR; s < (sec + 1) * JR_PER_SECTOR && erased[s]; s++)
            ;
        if (s < (sec + 1) * JR_PER_SECTOR) {
            if (plat_jr_erase((uint32_t)sec) != 0)
                break;
            memset(erased + sec * JR_PER_SECTOR, 1, JR_PER_SECTOR);
            jr.boot_erases++;
        }
    }
    for (run = 0, s = cursor; run < JR_NSLOT; run++, s = (s + 1) % JR_NSLOT) {   /* erased slots from the cursor */
        if (newest >= 0 && s == newest)
            break;
        if (!erased[s])
            break;
    }
    jr.next = run ? cursor : -1;
    jr.free = run;
    jr.last = newest;
    return use_journal;
}

/* the project into the next erased slot: 0 = written and read back */
/* the project as last saved (or loaded): a save of the same is no save (a knob held at its end, a value turned and
 * back: no journal slot spent, no breath) */
static uint32_t jr_saved_crc;
static uint8_t jr_saved_ok;
static void jr_saved(uint32_t crc)
{
    jr_saved_crc = crc;
    jr_saved_ok = 1;
}
int project_unchanged(void)
{
    return jr_saved_ok && jr_crc((const uint8_t *)&proj, sizeof proj) == jr_saved_crc;
}
int project_can_save(void) { return !jr.scan_failed; }

static int jr_write(void)
{
    jr_hdr_t h;
    uint32_t off, len = sizeof(project_t), base;
    int tries;
    for (tries = 0; tries < 3 && jr.free > 0; tries++) {
        int s = jr.next, ok = 1;
        jr.next = (jr.next + 1) % JR_NSLOT;
        jr.free--;
        if (!jr_slot_erased(s)) {                     /* someone else's bits: never program over them */
            jr.fails++;
            continue;
        }
        base = (uint32_t)s * JR_SLOT;
        memset(jr_buf, 0xFF, JR_SLOT);
        memcpy(jr_buf, &proj, len);
        h.magic = JR_MAGIC;
        h.seq = ++jr.seq;
        h.len = len;
        h.crc = jr_crc(jr_buf, len);
        memcpy(jr_buf + JR_HDR_OFF, &h, sizeof h);
        for (off = 0; off < len && ok; off += JR_CHUNK) {   /* the project, a piece at a time */
            uint32_t n = len - off > JR_CHUNK ? JR_CHUNK : len - off;
            ok = plat_jr_prog(base + off, jr_buf + off, n) == 0;
        }
        if (ok)                                        /* the commit record, last */
            ok = plat_jr_prog(base + JR_HDR_OFF, jr_buf + JR_HDR_OFF, sizeof h) == 0;
        if (ok && jr_slot_valid(s, &h) && memcmp(&jr_tmp, &proj, len) == 0) {
            jr.writes++;
            jr.last = s;
            jr_saved(h.crc);
            return 0;
        }
        jr.fails++;
    }
    return -1;
}

/* a journal save a piece at a time (the key lights went out a moment a few seconds after a change:
 * each program holds the interrupts, and the pieces back to back left the lights' scan no time between). The project
 * as it is now goes into jw's slot; then one piece each call (the scenes: one a frame), the commit record last, read
 * back. A power-off midway leaves the slot without its record: the save before it stands */
static struct {
    int s, active, tries;
    uint32_t off, len;
    jr_hdr_t h;
} jw;
static int jw_slot(void)                           /* the next erased slot, the project into jr_buf: 0, or -1 none */
{
    while (jw.tries < 3 && jr.free > 0) {
        int s = jr.next;
        jw.tries++;
        jr.next = (jr.next + 1) % JR_NSLOT;
        jr.free--;
        if (!jr_slot_erased(s)) {
            jr.fails++;
            continue;
        }
        jw.s = s;
        jw.off = 0;
        jw.len = sizeof(project_t);
        memset(jr_buf, 0xFF, JR_SLOT);
        memcpy(jr_buf, &proj, jw.len);
        jw.h.magic = JR_MAGIC;
        jw.h.seq = ++jr.seq;
        jw.h.len = jw.len;
        jw.h.crc = jr_crc(jr_buf, jw.len);
        memcpy(jr_buf + JR_HDR_OFF, &jw.h, sizeof jw.h);
        return 0;
    }
    return -1;
}
int project_save_begin(void)
{
    if (jr.free <= 0)
        return -1;
    proj.save_seq++;
    jw.tries = 0;
    if (jw_slot() != 0)
        return -1;
    jw.active = 1;
    return 0;
}
int project_save_step(void)
{
    uint32_t base = (uint32_t)jw.s * JR_SLOT;
    int ok;
    if (!jw.active)
        return -1;
    if (jw.off < jw.len) {                            /* a piece of the project */
        uint32_t n = jw.len - jw.off > JR_CHUNK ? JR_CHUNK : jw.len - jw.off;
        ok = plat_jr_prog(base + jw.off, jr_buf + jw.off, n) == 0;
        jw.off += JR_CHUNK;
        if (ok)
            return 1;
    } else {                                          /* the commit record, then read back: the header read (its CRC
                                                       * covers the project) must be the one written */
        jr_hdr_t back;
        ok = plat_jr_prog(base + JR_HDR_OFF, jr_buf + JR_HDR_OFF, sizeof jw.h) == 0 && jr_slot_valid(jw.s, &back) &&
             memcmp(&back, &jw.h, sizeof back) == 0;
        if (ok) {
            jr.writes++;
            jr.last = jw.s;
            jw.active = 0;
            jr_saved(jw.h.crc);
            return 0;
        }
    }
    jr.fails++;                                       /* (a slot gone bad: the next one, from the start) */
    if (jw_slot() == 0)
        return 1;
    jw.active = 0;
    return -1;
}

/* ------------------------------------------------------------- project --- */
/* ZEN-1 starts in ambient mode, every time: HOME held goes to the instrument. The mode
 * is still saved (the instrument's autosave keeps the rest of the project as it was), but not obeyed at boot */
uint8_t project_fresh;
uint16_t project_len;

int project_load(void)
{
    int n, have_obj, have_jr;
    jw.active = 0;
    jr_saved_ok = 0;
    memset(&proj, 0, sizeof proj);
    n = plat_store_load(OBJ_PROJ, &proj, sizeof proj);
    project_upgrade(&proj);
    have_obj = n >= 8 && project_valid(&proj);
    have_jr = jr_boot(&proj, have_obj);
    project_len = (uint16_t)(have_jr ? jr_len : n > 0 ? (uint32_t)n : 0u);
    if (have_jr || have_obj) {
        jr_saved(jr_crc((const uint8_t *)&proj, sizeof proj));
        return 0;
    }
    project_defaults();
    project_fresh = 1;
    return -1;
}

int project_save_quick(void) { return jr.free > 0; }

/* the journal is full: erase the next sector that holds none of this session's newest record, and write on from
 * its start. It stops the interrupts for a moment (as any erase): call it in a quiet moment. 0 = room again */
int project_reclaim(void)
{
    int sec, i;
    if (jr.free > 0)
        return 0;
    if (jr.next < 0)
        return -1;                                     /* (no erased slot even at boot: the erase fails) */
    sec = jr.next / JR_PER_SECTOR;
    if (jr.next % JR_PER_SECTOR)                       /* the newest record is in this sector, before jr.next */
        sec = (sec + 1) % (int)PLAT_JR_NSECTOR;
    if (jr.last >= 0 && sec == jr.last / JR_PER_SECTOR)   /* (failed writes moved next round to it: not that one) */
        sec = (sec + 1) % (int)PLAT_JR_NSECTOR;
    if (plat_jr_erase((uint32_t)sec) != 0)
        return -1;
    jr.reclaims++;
    jr.next = sec * JR_PER_SECTOR;
    jr.free = 0;
    for (i = 0; i < JR_PER_SECTOR && jr_slot_erased(jr.next + i); i++)
        jr.free++;
    return jr.free > 0 ? 0 : -1;
}

int project_save(void)
{
    if (jr.scan_failed)
        return -1;
    proj.save_seq++;
    if (jr_write() == 0)
        return 0;
    if (plat_store_save(OBJ_PROJ, &proj, sizeof proj) != 0)   /* the journal is full: the sector erase */
        return -1;
    jr_saved(jr_crc((const uint8_t *)&proj, sizeof proj));
    return 0;
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        fm_set(i, proj.par[i]);
}
