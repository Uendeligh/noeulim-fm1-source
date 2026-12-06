/* SPDX-License-Identifier: GPL-3.0-only */
/* FuMi-1 on the host: the whole app (UI, project, engine) against a simulated FM-1 driven by a script.
 * Audio goes to a WAV, the screen to PNGs, the lights to text, MIDI out to a log. The device-only
 * parts (HAL, USB, OTA, flash driver) are replaced by plat.h implemented here. (FoMni's, from X0X's.)
 *
 *   zen_host SCRIPT [OUTDIR]
 *
 * Script, one command per line (# comments):
 *   wait MS                      run the device for MS milliseconds
 *   press BTN | release BTN | tap BTN | hold BTN (0.7 s)     (BTN: FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+)
 *   key K down|up | tapkey K     (K: 0..26 = F3..G5, or w0..w15 white keys, b0..b10 black keys)
 *   strum A B [MS]               white keys A..B pressed in turn (down then up), MS apart (default 25)
 *   turn ENC N [MS]              (ENC: SELECT ALGO PRESET K1 K2 K3 K4; N detents, MS apart, default 80)
 *   spin ENC N                   N detents at once, exactly N (no acceleration)
 *   master N                     MASTER pot 0..4096
 *   midi B0 B1 B2                incoming USB MIDI message (hex bytes); miditrs B0 B1 B2 the same from the TRS jack
 *   wav FILE | wavstop           start / stop recording the output
 *   peakreset                    restart the output peak (expect peak_db_min / peak_db_max)
 *   shot FILE.png                save the screen
 *   leds                         print the lit buttons and keys
 *   expect WHAT VALUE            check state: exit 1 on mismatch; VALUE "<N" / ">N" is a bound
 *     WHAT: view parN (fumi.h P_*) dirty store_writes midi_out nvoices bend10 (cents x 10) playbend10 (the Play track's) (x 100)
 *           custom peak_db_max peak_db_min jr_progs jr_erases save_seq scnotes echoes voiceN
 *           kept regrows seed16 fade knobN dronetop dronelow (Hz, over every chord) scene soundN
 *           tonic (the scale's first note now: 0 C .. 11 B) chord (0..4) scalenow (SC_*)
 *           midionN (note-ons sent on channel N) midiopen (sent on, not yet off) stopped (MIDI's Stop)
 *           cdmute (the tracks left to MIDI: CC 80 or 122) cdrange (lowest white key x 100 + keys)
 *           barink cardink (the status bar's, the card's pixels on the screen not their paper) barmsg (a message on
 *           the bar now)
 *   reboot                       re-run boot from the simulated flash (persistence test)
 *   oldsound N                   scene slot N's saved knobs as from before its sounds changed (proj.sound[N] = 0)
 *   age S                        the scene's clocks S seconds on at once (as if it had played that long)
 *   framems N                    a UI frame every N ms from here (16 as made; as a heavy screen on the FM-1)
 *   demoms N                     the demo's time in each mood, ms (5 minutes as made)
 *   autoplay 0|1                 the next reboot as the FM-1 boots (0: stopped, waiting) or playing (1, as made)
 *   midireset                    the note-ons sent count from 0 again (midionN)
 *   jrtear N                     a power cut on the Nth save-journal page program from now (half of it written,
 *                                nothing after, until a reboot)
 *   jrlen N, poke OFF V, poke5   the journal erased, the format 5 project's first N bytes put in it (a build with a
 *                                shorter project, 1024-byte records); a byte of the project set; of that format 5 one
 *   jrold N                      the journal erased, the format 5 project put in it as the firmware before kept it
 *                                (512-byte records) at that size's slot N: the next boot reads it
 */
#define OM_HOST 1
#define FM_HOST 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define __attribute__(x)

/* ------------------------------------------------------------ screen --- */
static uint16_t fb[240 * 240];          /* RGB565, byte-swapped as the panel takes it (gfx.c) */
/* the transfer as the FM-1 makes it: a blit's pixels are read from its buffer later, while the next work goes
 * on, and arrive when the next screen access waits for it (lcd_sync, or another blit). A buffer written meanwhile is
 * what the screen gets (as on the device), and is counted: expect race 0 */
static struct {
    uint32_t x, y, w, h, on;
    const uint16_t *px;
    uint16_t snap[240 * 60];            /* what it held when the blit began */
} lcd_pend;
static uint32_t lcd_races;
static void lcd_flush_host(void)
{
    uint32_t i, j, n;
    if (!lcd_pend.on)
        return;
    n = lcd_pend.w * lcd_pend.h;
    if (n <= 240u * 60u && memcmp(lcd_pend.snap, lcd_pend.px, n * 2u))
        lcd_races++;
    for (j = 0; j < lcd_pend.h; j++)
        for (i = 0; i < lcd_pend.w; i++)
            if (lcd_pend.x + i < 240u && lcd_pend.y + j < 240u)
                fb[(lcd_pend.y + j) * 240u + lcd_pend.x + i] = lcd_pend.px[j * lcd_pend.w + i];
    lcd_pend.on = 0;
}
static void lcd_sync(void) { lcd_flush_host(); }
static uint16_t lcd_view_host(uint32_t i)   /* the screen at pixel i, the transfer running taken as arrived */
{
    uint32_t x = i % 240u, y = i / 240u;
    if (lcd_pend.on && x >= lcd_pend.x && x < lcd_pend.x + lcd_pend.w && y >= lcd_pend.y && y < lcd_pend.y + lcd_pend.h)
        return lcd_pend.snap[(y - lcd_pend.y) * lcd_pend.w + x - lcd_pend.x];
    return fb[i];
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    lcd_flush_host();
    uint16_t sc = (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8));
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = sc;
}
static uint32_t blits;
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    blits++;
    lcd_flush_host();                   /* (the one before: done first, as lcd_data's sync) */
    if (w * h <= 240u * 60u) {          /* (left running: arrives at the next screen access) */
        lcd_pend.x = x;
        lcd_pend.y = y;
        lcd_pend.w = w;
        lcd_pend.h = h;
        lcd_pend.px = px;
        memcpy(lcd_pend.snap, px, w * h * 2u);
        lcd_pend.on = 1;
        return;
    }
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u)
                fb[(y + j) * 240u + x + i] = px[j * w + i];
}
#include "../firmware/src/gfx.c"


/* ---------------------------------------------------------- platform --- */
#include "../firmware/src/app/plat.h"

static uint32_t now_ms, held_btn, held_keys, master = 2048;
static int32_t enc_acc[NE];
static uint32_t lit_btn, lit_keys;

uint32_t plat_ms(void) { return now_ms; }
uint32_t plat_buttons(void) { return held_btn; }
uint32_t plat_keys(void) { return held_keys; }
int32_t plat_enc(int role)
{
    int32_t v = enc_acc[role];
    enc_acc[role] = 0;
    return v;
}
uint32_t plat_master(void) { return master; }
static int32_t host_batt = 600;                    /* (batt N: the battery's reading, for the tests) */
int32_t plat_battery_raw(void) { return host_batt; }
void plat_leds(uint32_t b, uint32_t k)
{
    lit_btn = b;
    lit_keys = k;
}
static int glow_on = 1;                 /* the device's button glow (plat_glow); the lights printed are the bright ones */
static uint32_t dim_btn, dim_keys;
static int dim_set;
void plat_glow(int on)
{
    glow_on = on;
    dim_set = 0;
}
void plat_leds_dim(uint32_t b, uint32_t k)   /* (a scene's panel: these dim) */
{
    dim_btn = b;
    dim_keys = k;
    dim_set = 1;
}
void plat_play_red(int red) { (void)red; }      /* the device's PLAY color: green, red while recording */

#define MQ 256
static uint32_t min_q[MQ], min_ts[MQ], min_last_ts, mi_w, mi_r;
static uint8_t min_trs[MQ];                      /* each slot's source: 1 the TRS jack (miditrs), 0 USB (midi) */
static FILE *midi_log;
static uint32_t midi_out_count, clock_out_count;
static uint32_t midi_on_ch[16];                  /* note-ons sent, each channel (expect midionN, N 1..16) */
static uint8_t midi_open[16][128];               /* notes sent on and not yet off (expect midiopen) */
static uint32_t midi_dup, midi_on_at[16][128], midi_maxlen[16];   /* (mididup: an on over one still on; midimaxlenN ms) */
static int16_t cc16[128] = {[0 ... 127] = -1};   /* channel 16's CCs sent, the last value of each (expect cc16_N: the
                                                  * testing builds' readout, ui.c hud_report; -1 none) */
int plat_midi_in(uint32_t *pkt)
{
    if (mi_r == mi_w)
        return 0;
    *pkt = min_q[mi_r % MQ];
    min_last_ts = min_ts[mi_r % MQ];
    return 1 + min_trs[mi_r++ % MQ];
}
uint32_t plat_midi_ts(void) { return min_last_ts; }
void plat_midi_out(uint32_t pkt)
{
    midi_out_count++;
    if (((pkt >> 8) & 0xFF) == 0xF8) {
        clock_out_count++;
        return;
    }
    if (midi_log)
        fprintf(midi_log, "%u ms: %02X %02X %02X\n", now_ms, (pkt >> 8) & 0xFF, (pkt >> 16) & 0xFF, (pkt >> 24) & 0xFF);
    {
        uint32_t st = (pkt >> 8) & 0xF0, ch = (pkt >> 8) & 0x0F, n = (pkt >> 16) & 0x7F, v = (pkt >> 24) & 0x7F;
        if (st == 0x90 && v) {
            midi_on_ch[ch]++;
            if (midi_open[ch][n])
                midi_dup++;
            midi_on_at[ch][n] = now_ms;
            if (midi_open[ch][n] < 255)
                midi_open[ch][n]++;
        } else if ((st == 0x80 || st == 0x90) && midi_open[ch][n]) {
            midi_open[ch][n]--;
            if (now_ms - midi_on_at[ch][n] > midi_maxlen[ch])
                midi_maxlen[ch] = now_ms - midi_on_at[ch][n];
        }
        else if (st == 0xB0 && ch == 15)
            cc16[n] = (int16_t)v;
        else if (st == 0xB0 && n == 123)
            memset(midi_open[ch], 0, sizeof midi_open[ch]);
    }
}
void plat_midi_thru(uint32_t pkt) { plat_midi_out(pkt); }   /* (no interrupts to hold off here) */
/* the engine's MIDI out, as the device's glue sends it (USB-MIDI packet, cable 0) */
void fm_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24); }

/* flash: one buffer per object, kept across a simulated reboot */
static uint8_t store[OBJ_NOBJ][PLAT_STORE_MAX];
static int store_len[OBJ_NOBJ] = {-1, -1};
static uint32_t store_writes;
/* the save journal's flash, emulated as NOR: an erase sets 0xFF, a program can only clear bits. It starts full of
 * leftovers (as the data area may be, from the stock firmware), and outlives a reboot. "jrtear N": the Nth program
 * from now writes half its bytes and every later one nothing, until a reboot (a power cut mid-save). */
static uint8_t jr_flash[PLAT_JR_SECTOR * PLAT_JR_NSECTOR];
static uint32_t jr_progs, jr_erases;
static int jr_tear = -1, jr_dead;
static int jr_fail_byte = -1;
static int flash_fail;                             /* flashfail N: 1 every program, erase and save fails, 2 programs and
                                                  * saves only (erases work): a flash that stopped taking writes */
static void jr_flash_init(void)
{
    uint32_t i, x = 0x2545F491u;
    for (i = 0; i < sizeof jr_flash; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        jr_flash[i] = (i / 4096u) % 3u == 1u ? 0xFFu : (uint8_t)x;   /* some sectors erased, most not */
    }
}
int plat_jr_read(uint32_t off, void *dst, uint32_t n)
{
#ifdef OM_WEB
    (void)off;
    (void)dst;
    (void)n;
    return -9;                                     /* the browser: no journal; saves take OBJ_PROJ, which the page keeps
                                                    * (localStorage) across a reload */
#endif
    if (off > sizeof jr_flash || n > sizeof jr_flash - off)
        return -9;
    if (jr_fail_byte >= 0 && (uint32_t)jr_fail_byte >= off && (uint32_t)jr_fail_byte - off < n)
        return -9;
    memcpy(dst, jr_flash + off, n);
    return 0;
}
static int jr_progs_frame, jr_progs_max;
static double sent_tot;                            /* the screen sent, summed over frames (as the HUD's U) */
static long sent_frames;
static double send_us;                             /* the sends' time on the FM-1, estimated: 44 MHz SPI, 2 bytes a
                                                  * pixel (0.364 us), and ~12 us to set up each */
static uint32_t blits_was;
static uint32_t gap_notes, gap_t, gap_max, gap_at;  /* the scene's notes: the longest stretch without one */                           /* the moon's biggest step a frame (x10 px), while it is up */
int plat_jr_prog(uint32_t off, const void *src, uint32_t n)
{
    uint32_t i;
    if (++jr_progs_frame > jr_progs_max)
        jr_progs_max = jr_progs_frame;
#ifdef OM_WEB
    return -9;
#endif
    if (off > sizeof jr_flash || n > sizeof jr_flash - off || n == 0 || n > 256u || (off & 0xFFu) + n > 256u)
        return -9;
    if (jr_dead)
        return 0;                                  /* (the power is gone: the app does not know yet) */
    if (flash_fail)
        return -9;
    if (jr_tear == 0) {
        n /= 2;
        jr_dead = 1;
    }
    if (jr_tear >= 0)
        jr_tear--;
    for (i = 0; i < n; i++)
        jr_flash[off + i] &= ((const uint8_t *)src)[i];
    jr_progs++;
    return 0;
}
int plat_jr_erase(uint32_t sector)
{
#ifdef OM_WEB
    return -9;
#endif
    if (sector >= PLAT_JR_NSECTOR || flash_fail == 1)
        return -9;
    memset(jr_flash + sector * PLAT_JR_SECTOR, 0xFF, PLAT_JR_SECTOR);
    jr_erases++;
    return 0;
}
uint32_t plat_jr_prog_us_max(void) { return 0; }

int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    int n;
    if (obj >= OBJ_NOBJ || (n = store_len[obj]) < 0)
        return -1;
    if ((uint32_t)n > max)
        n = (int)max;
    memcpy(dst, store[obj], (size_t)n);
    return n;
}
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    if (obj >= OBJ_NOBJ || len > PLAT_STORE_MAX)
        return -1;
    if (jr_dead)
        return 0;                                  /* a power cut (jrtear) stops every write, not only the journal's */
    if (flash_fail)
        return -1;
    memcpy(store[obj], src, len);
    store_len[obj] = (int)len;
    store_writes++;
    return 0;
}

static uint32_t cpu_pct, cpu_max;
uint32_t plat_cpu_pct(void) { return cpu_pct; }
uint32_t plat_cpu_max(void) { return cpu_max; }
void plat_cpu_max_reset(void) { cpu_max = 0; }
uint32_t plat_prof(int i) { (void)i; return 0; }   /* (no clock here: fm_ticks unset, fm_prof stays 0) */
uint32_t plat_xruns(void) { return 0; }

/* -------------------------------------------------------------- app --- */
#include "../firmware/src/app/app.h"
#include "../firmware/src/app/project.c"
#include "../firmware/src/app/ui.c"
extern int fm_gr_begun, fm_gr_bad;
int fm_dly_on(void);
static double lum565(uint16_t c)             /* an RGB565 color's relative luminance (WCAG) */
{
    double v[3] = {(c >> 11) / 31.0, ((c >> 5) & 63) / 63.0, (c & 31) / 31.0};
    int i;
    for (i = 0; i < 3; i++)
        v[i] = v[i] <= 0.04045 ? v[i] / 12.92 : pow((v[i] + 0.055) / 1.055, 2.4);
    return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}

/* ---------------------------------------------------------- outputs --- */
static void png_write(const char *path)
{
    /* RGB PNG with stored (uncompressed) deflate blocks: no zlib needed */
    static uint8_t raw[240 * (1 + 240 * 3)];
    FILE *f = fopen(path, "wb");
    uint32_t crc_t[256], i, j, k, n = 0, a = 1, b = 0, pos, len = sizeof raw;
    uint8_t hdr[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (!f) {
        fprintf(stderr, "cannot write %s\n", path);
        return;
    }
    for (i = 0; i < 256; i++) {
        uint32_t c = i;
        for (k = 0; k < 8; k++)
            c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_t[i] = c;
    }
    for (j = 0; j < 240; j++) {
        raw[n++] = 0;
        for (i = 0; i < 240; i++) {
            uint16_t p = fb[j * 240 + i];
            p = (uint16_t)((p >> 8) | (p << 8));
            raw[n++] = (uint8_t)(((p >> 11) & 31) * 255 / 31);
            raw[n++] = (uint8_t)(((p >> 5) & 63) * 255 / 63);
            raw[n++] = (uint8_t)((p & 31) * 255 / 31);
        }
    }
    for (i = 0; i < len; i++) {
        a = (a + raw[i]) % 65521;
        b = (b + a) % 65521;
    }
#define PUT32(v) do { uint8_t q_[4] = {(uint8_t)((v) >> 24), (uint8_t)((v) >> 16), (uint8_t)((v) >> 8), (uint8_t)(v)}; fwrite(q_, 1, 4, f); } while (0)
    fwrite(hdr, 1, 8, f);
    {
        uint8_t ih[17] = {'I', 'H', 'D', 'R', 0, 0, 0, 240, 0, 0, 0, 240, 8, 2, 0, 0, 0};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(13u);
        fwrite(ih, 1, 17, f);
        for (i = 0; i < 17; i++)
            c = crc_t[(c ^ ih[i]) & 255] ^ (c >> 8);
        PUT32(~c);
    }
    {
        uint32_t nblk = (len + 65534) / 65535, zlen = 2 + len + nblk * 5 + 4, c = 0xFFFFFFFFu;
        uint8_t *z = malloc(zlen + 4), *q = z;
        memcpy(q, "IDAT", 4);
        q += 4;
        *q++ = 0x78;
        *q++ = 0x01;
        for (pos = 0; pos < len;) {
            uint32_t m = len - pos > 65535 ? 65535 : len - pos;
            *q++ = pos + m >= len ? 1 : 0;
            *q++ = (uint8_t)m;
            *q++ = (uint8_t)(m >> 8);
            *q++ = (uint8_t)~m;
            *q++ = (uint8_t)(~m >> 8);
            memcpy(q, raw + pos, m);
            q += m;
            pos += m;
        }
        *q++ = (uint8_t)(b >> 8);
        *q++ = (uint8_t)b;
        *q++ = (uint8_t)(a >> 8);
        *q++ = (uint8_t)a;
        PUT32(zlen);
        fwrite(z, 1, zlen + 4, f);
        for (i = 0; i < zlen + 4; i++)
            c = crc_t[(c ^ z[i]) & 255] ^ (c >> 8);
        PUT32(~c);
        free(z);
    }
    {
        uint8_t ie[4] = {'I', 'E', 'N', 'D'};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(0u);
        fwrite(ie, 1, 4, f);
        for (i = 0; i < 4; i++)
            c = crc_t[(c ^ ie[i]) & 255] ^ (c >> 8);
        PUT32(~c);
    }
    fclose(f);
}

static FILE *wav;
static uint32_t wav_frames;
static float peak_out;
static void wav_open(const char *path)
{
    static const uint8_t h[44] = {0};
    wav = fopen(path, "wb");
    if (wav)
        fwrite(h, 1, 44, wav);
    wav_frames = 0;
}
#if __has_include("zen_host_extra.h")   /* local extras, if present: more commands (host_extra_cmd) and a step each
                                         * simulated ms (host_extra_ms) */
#include "zen_host_extra.h"
#else
static void host_extra_ms(void) {}
static int host_extra_cmd(const char *cmd, const char *a, const char *b, const char *dir) { return 0; }
#endif
static void wav_close(void)
{
    uint32_t bytes = wav_frames * 4, v;
    if (!wav)
        return;
    fseek(wav, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, wav);
    v = 36 + bytes;
    fwrite(&v, 4, 1, wav);
    fwrite("WAVEfmt ", 1, 8, wav);
    v = 16;
    fwrite(&v, 4, 1, wav);
    {
        uint16_t fmt[2] = {1, 2};
        uint32_t r[2] = {44100, 44100 * 4};
        uint16_t al[2] = {4, 16};
        fwrite(fmt, 2, 2, wav);
        fwrite(r, 4, 2, wav);
        fwrite(al, 2, 2, wav);
    }
    fwrite("data", 1, 4, wav);
    fwrite(&bytes, 4, 1, wav);
    fclose(wav);
    wav = 0;
}

/* --------------------------------------------------------- the device --- */
static double audio_due_ms, render_ns_total, render_budget_ns_total;
static uint32_t ui_due;
static double now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}
uint32_t plat_us(void) { return (uint32_t)(uint64_t)(now_ns() / 1000.0); }   /* real time: the host's own speed */

static int host_autoplay = 1;                    /* autoplay 0: boot as the FM-1 does, stopped (else as if a sequencer
                                                  * pressed play at once: the scenarios hear the scene) */
static void boot(void)
{
    static int once;
    if (!once) {                                  /* the journal's flash: leftovers, once (it outlives reboots) */
        jr_flash_init();
        once = 1;
    }
    jr_dead = 0;                                  /* the power is back */
    jr_tear = -1;
    fm_init();
    project_load();
    project_apply();
    lcd_fill(0, 0, 240, 240, 0);
    ui_init();
    if (host_autoplay) {
        amb.stopped = 0;
        cd_hold(0);
        ui.msg_until = 0;
    }
}

/* the aurora's curtains, frame to frame: the most their edge moved in one frame (the mean over the columns, in
 * quarter px) since the last look (expect aujump) */
static int16_t au_was[2][AU_W];
static int au_jump, au_was_ok;
static void au_jump_frame(void)
{
    int32_t c, x, d = 0;
    if (amb.sc != &SCENE_AURORA) {
        au_was_ok = 0;
        return;
    }
    for (c = 0; c < 2; c++)
        for (x = 0; x < AU_W; x++)
            d += abs(au_base[c][x] - au_was[c][x]);
    if (au_was_ok && d / (2 * AU_W) > au_jump)
        au_jump = d / (2 * AU_W);
    memcpy(au_was, au_base, sizeof au_was);
    au_was_ok = 1;
}

/* the project as format 5 kept it (four scenes), for the scripts that make an older build's save: each field by
 * its name from proj (the scenes' arrays their first four places), not through project.c's PJ_V5_MOVE, so a field
 * that table misses or misplaces is caught by the scripts (tests/scenarios/journal5.zen) */
static void host_v5(uint8_t *b)
{
    project_v5_t v;
    memset(&v, 0, sizeof v);
#define V5(f) memcpy(&v.f, &proj.f, sizeof v.f)
    V5(magic); V5(par); V5(leds); V5(rsv_mode); V5(scene); V5(rsv_style); V5(sound); V5(frogs); V5(key);
    V5(scale); V5(chord); V5(drift); V5(bare); V5(rsv); V5(mood); V5(tweak); V5(mk); V5(save_seq); V5(tsound);
    V5(tedit); V5(fxok); V5(fx); V5(fx2); V5(trk); V5(play); V5(psound); V5(pnosend); V5(pedit); V5(theme);
    V5(barhide); V5(midiflags); V5(mplay); V5(mtrack); V5(msend); V5(kbd); V5(tempo); V5(bass); V5(bassl);
#undef V5
    v.format = 5u;
    memset(b, 0, sizeof(project_t));
    memcpy(b, &v, sizeof v);
}
static uint8_t host_v5_img[sizeof(project_t)];
static int host_v5_ok;                            /* (poke5 began an image: jrlen takes it, else the project now) */

static uint32_t host_frame_ms = 16;              /* framems N: a frame every N ms (a heavy screen on the FM-1) */
static int host_blots(void)                        /* blots of ink spreading now, whichever scene */
{
    int k, got = 0;
    for (k = 0; k < SEA_NBL && k < SN_NBL; k++)
        got += amb.sc == &SCENE_SNOW ? sn.bl[k].t >= 0.0f : amb.sc == &SCENE_SEA ? sea.bl[k].t >= 0.0f :
               amb.sc == &SCENE_RAIN && k < RN_NBL ? rn.bl[k].t >= 0.0f :
               amb.sc == &SCENE_WILLOW && k < WO_NBL ? wo.bl[k].t >= 0.0f :
               amb.sc == &SCENE_BAMBOO && k < BB_NBL ? bb.bl[k].t >= 0.0f : 0;
    return got;
}
/* the grove's snow: flakes that were on the picture a frame ago, well above the ground, and are gone now (not landed,
 * not blown out): put out in mid-air (expect snowcut, since snowcutreset) */
static int snow_cut;
static void host_snow_watch(void)
{
    static uint8_t was[BB_NSN];
    static float wy[BB_NSN], wx[BB_NSN];
    int i, n = (int)((float)BB_NSN * bb.snow);
    for (i = 0; i < BB_NSN; i++) {
        int gh = amb.sc == &SCENE_BAMBOO && (bb.gh[i >> 3] >> (i & 7) & 1),
            on = gh || (amb.sc == &SCENE_BAMBOO && i < n && (bb.sn_in[i >> 3] >> (i & 7) & 1));
        if (was[i] && !on && amb.sc == &SCENE_BAMBOO && wx[i] < 235.0f && wy[i] < bb_ground_at(wx[i]) - 6.0f)
            snow_cut++;
        was[i] = (uint8_t)on;
        wy[i] = gh ? bb.gy[i] : bb.sn[i].y;
        wx[i] = gh ? bb.gx[i] : bb.sn[i].x;
    }
}
static int save_fades, save_phase_was;             /* the save breaths begun (looked at every frame) */
static int blots_max;                              /* the most at once since blotsreset (looked at every frame) */
static void run_ms(uint32_t ms)
{
    static int32_t blk[512];
    uint32_t i, k;
    for (i = 0; i < ms; i++) {
        now_ms++;
        while (audio_due_ms <= (double)now_ms) {      /* 256-frame blocks, as the device renders them */
            double t0 = now_ns(), dt;
            fm_render(blk, 256, master);
#ifdef OM_WEB
            web_audio(blk, 256);
#endif
            dt = now_ns() - t0;
            render_ns_total += dt;
            render_budget_ns_total += 256.0 * 1e9 / 44100.0;
            cpu_pct = (uint32_t)(100.0 * dt / (256.0 * 1e9 / 44100.0));
            if (cpu_pct > cpu_max)
                cpu_max = cpu_pct;
            for (k = 0; k < 256; k++) {
                float l = (float)blk[2 * k] / 8388608.0f, r = (float)blk[2 * k + 1] / 8388608.0f;
                int16_t s[2];
                if (fabsf(l) > peak_out)
                    peak_out = fabsf(l);
                if (fabsf(r) > peak_out)
                    peak_out = fabsf(r);
                s[0] = (int16_t)(l * 32767.0f);
                s[1] = (int16_t)(r * 32767.0f);
                if (wav) {
                    fwrite(s, 2, 2, wav);
                    wav_frames++;
                }
            }
            audio_due_ms += 256.0 * 1000.0 / 44100.0;
        }
        host_extra_ms();
        if (now_ms >= ui_due) {
            ui_due = now_ms + host_frame_ms;
            jr_progs_frame = 0;
            ui_frame();
            if (amb.sc && host_blots() > blots_max)
                blots_max = host_blots();
            if (amb.save_phase == 1 && save_phase_was != 1)
                save_fades++;
            save_phase_was = amb.save_phase;
            host_snow_watch();
            au_jump_frame();
            sent_tot += (double)r8_sent;
            send_us += 0.364 * (double)r8_sent + 12.0 * (double)(blits - blits_was);
            sent_frames++;
            blits_was = blits;
            if (cd.notes != gap_notes) {
                gap_notes = cd.notes;
                gap_t = now_ms;
            } else if (now_ms - gap_t > gap_max) {
                gap_max = now_ms - gap_t;
                gap_at = now_ms;
            }
        } else {
            ui_input_only();
        }
    }
}

/* ---------------------------------------------------------- script --- */
static const char *const BTN_N[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                      "PLAY", "REC", "OCT-", "OCT+"};
static const char *const ENC_N[NE] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};

static int find_name(const char *const *t, int n, const char *s)
{
    int i;
    for (i = 0; i < n; i++)
        if (!strcmp(t[i], s))
            return i;
    return -1;
}

static int key_of(const char *s)
{
    if (s[0] == 'w')
        return WHITE_K[atoi(s + 1) & 15];
    if (s[0] == 'b')
        return BLACK_K[atoi(s + 1) % 11];
    return atoi(s);
}

/* the conductor's loop turns (cd_loop_turn) keep a loop's notes: backwards and upside down twice are the loop
 * again, a rotation the same notes. 1: all right. The conductor as it was afterwards (the draws apart) */
static int cd_turn_check(void)
{
    static const int M[5] = {2, 4, 5, 7, 9};
    int8_t a[CD_LOOPMAX];
    int l = 1, n = CD_LOOP_LEN[1], i, h, ok = 1, cnt[16];
    __typeof__(cd) keep = cd;
    cd.nmotif = 5;
    for (i = 0; i < 5; i++)
        cd.motif[i] = M[i];
    for (i = 0; i < n; i++)
        cd.loop[l][i] = (int8_t)(i % 3 ? -1 : M[(i * 7) % 5]);
    memcpy(a, cd.loop[l], sizeof a);
    for (h = 0; h < 3; h++) {
        cd_loop_turn(l, h);
        memset(cnt, 0, sizeof cnt);
        for (i = 0; i < n; i++)
            cnt[cd.loop[l][i] + 1]++;
        for (i = 0; i < n; i++)
            cnt[a[i] + 1] -= h == 1 ? 0 : 1;      /* (upside down: other notes, as many sounding) */
        for (i = 0; i < 16 && h != 1; i++)
            ok &= cnt[i] == 0;
        if (h < 2) {
            cd_loop_turn(l, h);
            ok &= !memcmp(a, cd.loop[l], (size_t)n);
        }
    }
    cd = keep;
    return ok;
}
/* the motif's notes away from its home after N chord moves (cd_motif_shift), the most seen; the conductor as it was */
static int cd_away_check(int moves)              /* the mean over 16 motifs (one alone was 2..4 by chance) */
{
    __typeof__(cd) keep = cd;
    int m, i, k, sum = 0;
    for (k = 0; k < 16; k++) {
        int most = 0;
        cd = keep;
        cd_motif_new();
        for (m = 0; m < moves; m++) {
            int away = 0;
            cd_motif_shift();
            for (i = 0; i < cd.nmotif; i++)
                away += !cd_home_has(cd.motif[i]);
            if (m >= moves / 2 && away > most)      /* (the second half: once it has drifted) */
                most = away;
        }
        sum += most;
    }
    cd = keep;
    return sum / 16;
}

static int cd_steady_check(void)                /* in a rest a track plays on only if it is Steady: 1 */
{
    int ok;
    int8_t tn = cd_tn[1];
    __typeof__(cd) keep = cd;
    cd.quiet_left = 5.0f, cd.tokens = 3.0f, cd.now_ms = 100000u, cd.last_ms = 0u;
    cd_tn[1] = 0;
    ok = !cd_allow_on(0u, 1);
    cd_tn[1] = 2;
    ok &= cd_allow_on(0u, 1);
    cd_tn[1] = tn;
    cd = keep;
    return ok;
}

static int cd_answer_check(void)                /* a phrase answered: its notes in the scene's range, softer, the last a
                                                 * chord tone, over each way it may turn: 1 */
{
    static const int8_t K[3] = {4, 7, 9};
    int ok = 1, h;
    for (h = 0; h < 30; h++) {
        __typeof__(cd) keep = cd;
        int i, n = 0, last = -1, lv = 999, lk = 0;
        memset(cd.run, 0, sizeof cd.run);
        memcpy(cd.ans, K, 3);
        cd.ans_n = 3;
        cd_answer();
        for (i = 0; i < CD_NRUN; i++)
            if (cd.run[i].at) {
                ok &= cd.run[i].vel < lv && cd.run[i].key >= 0 && cd.run[i].key < 26;
                lv = cd.run[i].vel, lk = cd.run[i].key;
                n++, last = i;
            }
        ok &= n == 3 && last >= 0 && cd_in_chord(lk);
        cd = keep;
    }
    return ok;
}

static int cd_bird_check(void)
{
    int ok = 1, h, i;
    for (h = 0; h < 30; h++) {
        __typeof__(cd) keep = cd;
        int n = 0;
        memset(cd.run, 0, sizeof cd.run);
        cd_bird(0.5f, 0.5f);
        for (i = 0; i < CD_NRUN; i++)
            if (cd.run[i].at) {
                ok &= cd.run[i].part == 1 && cd.run[i].key >= cd.lo && cd.run[i].vel < 60;
                n++;
            }
        ok &= n >= 2 && n <= 4;
        cd = keep;
    }
    return ok;
}

static int cd_keys_check(void)                  /* the Piano's pitch, a chord's notes on the scale in each voicing: 1 */
{
    int ok = 1, ch, v, k, i;
    uint8_t keep[4];
    memcpy(keep, proj.kbd, 4);
    cd_kpress = 7;                              /* (key 7, C: 900 cents under A4) */
    proj.kbd[0] = 1, proj.kbd[1] = 1, proj.kbd[2] = 0;
    ok &= fm_fabsf(cd_cents(cd_key_near(-900.0f + 1200.0f * (float)proj.par[P_OCTAVE])) - cd_snap(-900.0f + 1200.0f * (float)proj.par[P_OCTAVE])) < 50.0f;
    cd_kpress = -1;
    for (ch = 0; ch < 5; ch++)
        for (i = 0; i < 2; i++) {
            const int8_t *C = CD_KCHORD[i][ch];
            ok &= C[0] == 0 && C[1] > C[0] && C[2] > C[1] && (C[3] < 0 || C[3] > C[2]);
        }
    for (v = 0; v < 3; v++)                     /* (played: only notes of the scale are asked for) */
        for (k = 3; k < 12; k++) {
            uint32_t n0;
            proj.kbd[2] = 3, proj.kbd[3] = (uint8_t)v;
            n0 = (uint32_t)cd.pluck_n;
            cd_key_chord(k, 0.0f, 80, 64, 100);
            ok &= (uint32_t)cd.pluck_n - n0 == 3u;
            for (i = 0; i < 16; i++)
                fm_voice_off(CD_PLUCK + i);
        }
    memcpy(proj.kbd, keep, 4);
    return ok;
}

static project_t auto_before;
static uint8_t auto_dirty_before, auto_stopped_before;
static uint32_t auto_writes_before;

static int expect(const char *what, const char *val)
{
    int got;
    if (!strcmp(what, "autorestored"))
        got = memcmp(&proj, &auto_before, sizeof proj) == 0 && ui.dirty == auto_dirty_before && amb.stopped == auto_stopped_before && jr.writes == auto_writes_before;
    else if (!strcmp(what, "shownbpm")) { char n[12], v[12];
        amb_knob_text(SC_NKNOB, n, v); got = atoi(v); }
    else if (!strcmp(what, "tempobpm"))                 /* the Tempo page's, this scene's; notes waiting for the grid */
        got = amb_bpm(proj.tempo[amb_slot()]);   /* (0: Off) */
    else if (!strcmp(what, "bassl"))               /* the Blend page's Bass level, this scene's (its Notes' till turned) */
        got = sc_bass_level(amb_slot(), amb.kv[4]);
    else if (!strcmp(what, "tempobass"))           /* the Tempo page's Bass: 0 Slow, 1 Medium, 2 Fast */
        got = AMB_BASS_SPEED[proj.bass[amb_slot()]];
    else if (!strcmp(what, "tempogrid"))
        got = proj.tempo[amb_slot()][1];
    else if (!strcmp(what, "cdqn"))
        got = cd.qn;
    else if (!strcmp(what, "umute"))                    /* the mutes: bits by part, muted, waiting for the bar */
        got = cd_umute;
    else if (!strcmp(what, "upend"))
        got = cd_upend;
    else if (!strcmp(what, "dirty"))
        got = ui.dirty;
    else if (!strcmp(what, "cdsteady"))            /* a Steady track plays through the rests: 1 */
        got = cd_steady_check();
    else if (!strcmp(what, "cdanswer"))            /* the answer keeps to the range, softer, ends on a chord tone: 1 */
        got = cd_answer_check();
    else if (!strcmp(what, "cdturn"))              /* the conductor's loop turns keep the notes: 1 */
        got = cd_turn_check();
    else if (!strcmp(what, "cdaway"))              /* the motif's notes away from home, the most over 400 chord moves */
        got = cd_away_check(400);
    else if (!strncmp(what, "part", 4) && what[4] >= '0' && what[4] <= '9')   /* partN: the patch part N was given */
        got = fm_part_patch_set[(what[4] - '0') % FM_NPART];
    else if (!strcmp(what, "seawaves"))            /* Sunset Sea: breakers that broke, glints, keys played */
        got = (int)sea.waves;
    else if (!strcmp(what, "seaglints"))
        got = (int)sea.glints;
    else if (!strcmp(what, "seakeys"))
        got = (int)sea.keys;
    else if (!strcmp(what, "seaday"))              /* Sunset Sea: the time of day x 1000 */
        got = (int)(sea.day * 1000.0f);
    else if (!strcmp(what, "seamoonseen"))         /* how much of its moon's disc was seen in the last frame, % */
        got = (int)(sea.moon_seen * 100.0f);
    else if (!strcmp(what, "sunover")) {          /* the sun's pixels over anything but the sky (the cape, clouds) */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= SEA_C_SUN && r8_fb.px[k] < SEA_C_SUN + 6 &&
                   sc_art_layer(r8_bg.px[k], SEA_C_ART) != SC_L_SKY;
    } else if (!strcmp(what, "snflakes")) {       /* Snowfield: flakes that settled since the last look (or since
                                                  * it started: a smaller count than last seen is a new start) */
        static uint32_t seen;
        if (sn.flakes < seen)
            seen = 0;
        got = (int)(sn.flakes - seen);
        seen = sn.flakes;
    } else if (!strcmp(what, "snclumps"))         /* clumps that landed, keys played */
        got = (int)sn.clumps;
    else if (!strcmp(what, "snkeys"))
        got = (int)sn.keys;
    else if (!strcmp(what, "snveil"))             /* Snowfield: the sky's grey x 100 */
        got = (int)(sn.veil * 100.0f);
    else if (!strcmp(what, "sunlit")) {           /* the sun's pixels on the frame (ACC disc + sunset halo when lit) */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += (sc_art_layer(r8_fb.px[k], SEA_C_ART) == SC_L_ACC && sea.night <= 0.7f) ||
                   (r8_fb.px[k] >= SEA_C_SUN && r8_fb.px[k] < SEA_C_SUN + 6);
    } else if (!strcmp(what, "snsunlit")) {       /* (the Snowfield's) */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= SN_C_SUN && r8_fb.px[k] < SN_C_SUN + 6;
    } else if (!strcmp(what, "blots")) {          /* blots of ink spreading now */
        got = host_blots();
    } else if (!strcmp(what, "snowcut")) {        /* the grove's flakes put out in mid-air since snowcutreset */
        got = snow_cut;
    } else if (!strcmp(what, "snowseen")) {       /* .. its flakes on the picture now */
        int k;
        for (got = 0, k = 0; k < (int)((float)BB_NSN * bb.snow); k++)
            got += bb.sn_in[k >> 3] >> (k & 7) & 1;
    } else if (!strcmp(what, "snowghosts")) {     /* .. those falling on after the snow thinned */
        int k;
        for (got = 0, k = 0; k < BB_NSN; k++)
            got += bb.gh[k >> 3] >> (k & 7) & 1;
    } else if (!strcmp(what, "savefades")) {     /* the save breaths (fade, write, back) begun so far */
        got = save_fades;
    } else if (!strcmp(what, "blotsmax")) {       /* .. the most at once since blotsreset */
        got = blots_max;
    } else if (!strcmp(what, "fbmax")) {          /* the highest color on the frame (inside the scene's palette) */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got = r8_fb.px[k] > got ? r8_fb.px[k] : got;
    } else if (!strcmp(what, "drawns")) {         /* the scene's draw timed on this machine, ns a call (200 calls: to
                                                  * compare drafts; the FM-1's own is its HUD's) */
        double t0 = now_ns();
        int k;
        for (k = 0; k < 200 && amb.sc; k++)
            amb.sc->draw();
        got = (int)((now_ns() - t0) / 200.0);
        printf("  (draw %d ns)\n", got);
    } else if (!strcmp(what, "auswells"))           /* Aurora: swells heard, stars flared heard, shooting stars,
                                                  * keys played; the aurora's strength x 100; its moon seen, % */
        got = (int)au.swells;
    else if (!strcmp(what, "auflares"))
        got = (int)au.flares;
    else if (!strcmp(what, "aumeteors")) {        /* (shooting stars since the last look, as snflakes) */
        static uint32_t seen;
        if (au.meteors < seen)
            seen = 0;
        got = (int)(au.meteors - seen);
        seen = au.meteors;
    }
    else if (!strcmp(what, "aukeys"))
        got = (int)au.keys;
    else if (!strcmp(what, "auaur"))
        got = (int)(au.aur * 100.0f);
    else if (!strcmp(what, "aujump")) {           /* the curtains' biggest move in a frame since the last look */
        got = au_jump;
        au_jump = 0;
    } else if (!strcmp(what, "aumoonseen"))
        got = (int)(au.moon_seen * 100.0f);
    else if (!strcmp(what, "aulit")) {            /* the aurora's pixels on the frame (none over the land) */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= AU_C_AUR && r8_fb.px[k] < AU_C_AUR + AU_NAB * AU_NAL &&
                   sc_art_layer(r8_bg.px[k], AU_C_ART) == SC_L_SKY;
    } else if (!strcmp(what, "auover")) {         /* the aurora's (the moon's, a star's) pixels over the land */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= AU_C_AUR && r8_fb.px[k] < AU_C_INK &&
                   sc_art_layer(r8_bg.px[k], AU_C_ART) != SC_L_SKY;
    } else if (!strcmp(what, "bbleaves"))         /* Bamboo Grove: maple leaves landed, those heard, knocks, gusts'
                                                  * swells, strokes drawn, cranes' calls, keys; the moon seen x 100 */
        got = (int)bb.leaves;
    else if (!strcmp(what, "bbheard"))
        got = (int)bb.heard;
    else if (!strcmp(what, "bbknocks"))
        got = (int)bb.knocks;
    else if (!strcmp(what, "bbswells"))
        got = (int)bb.swells;
    else if (!strcmp(what, "bbstrokes"))
        got = (int)bb.strokes;
    else if (!strcmp(what, "bbcalls"))
        got = (int)bb.calls;
    else if (!strcmp(what, "bbkeys"))
        got = (int)bb.keys;
    else if (!strcmp(what, "bbmoonseen"))
        got = (int)(bb.moon_seen * 100.0f);
    else if (!strcmp(what, "wosongs"))          /* Spring Willow: songs, answers, the donkey's bells, gusts' swells,
                                                  * the owl's calls, keys; the rider's column (< -40: away); stopped */
        got = (int)wo.songs;
    else if (!strcmp(what, "woanswers"))
        got = (int)wo.answers;
    else if (!strcmp(what, "wobells"))
        got = (int)wo.bells;
    else if (!strcmp(what, "woswells"))
        got = (int)wo.swells;
    else if (!strcmp(what, "woowls"))
        got = (int)wo.owls;
    else if (!strcmp(what, "wokeys"))
        got = (int)wo.keys;
    else if (!strcmp(what, "worider"))
        got = (int)wo.rx;
    else if (!strcmp(what, "wosunlit")) {         /* its sun's pixels on the frame */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= WO_C_SUN && r8_fb.px[k] < WO_C_SUN + 6;
    } else if (!strcmp(what, "womoonseen"))
        got = (int)(wo.moon_seen * 100.0f);
    else if (!strcmp(what, "rnrings"))          /* Mountain Rain: drops ringing on the pond, those heard, drops off
                                                  * the eaves, big drops heard, showers' swells, keys; the rain x 100;
                                                  * the lamp x 100 */
        got = (int)rn.rings;
    else if (!strcmp(what, "rnheard"))
        got = (int)rn.heard;
    else if (!strcmp(what, "rndrips"))
        got = (int)rn.drips;
    else if (!strcmp(what, "rndrops"))
        got = (int)rn.drops;
    else if (!strcmp(what, "rnswells"))
        got = (int)rn.swells;
    else if (!strcmp(what, "rnshowers"))
        got = (int)rn.showers;
    else if (!strcmp(what, "rnkeys"))
        got = (int)rn.keys;
    else if (!strcmp(what, "rnrain"))
        got = (int)(rn.rain * 100.0f);
    else if (!strcmp(what, "rnlamp"))
        got = (int)(rn.lamp * 100.0f);
    else if (!strcmp(what, "rnlit")) {            /* the lamp's pixels on the frame */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= RN_C_LAMP && r8_fb.px[k] < RN_C_REFL + 4;
    } else if (!strcmp(what, "snmoonseen"))         /* how much of its moon's disc was seen in the last frame, % */
        got = (int)(sn.moon_seen * 100.0f);
    else if (!strcmp(what, "snsunover")) {        /* its sun's pixels over anything but the sky */
        int k;
        for (got = 0, k = 0; k < R8_W * R8_H; k++)
            got += r8_fb.px[k] >= SN_C_SUN && r8_fb.px[k] < SN_C_SUN + 6 &&
                   sc_art_layer(r8_bg.px[k], SN_C_ART) != SC_L_SKY;
    } else if (!strncmp(what, "ptone", 5))        /* ptoneN: part N's tone as last set (fm_part_tone, -100..100) */
        got = fm_part_tone_set[atoi(what + 5) % FM_NPART];
    else if (!strncmp(what, "plevel", 6))         /* plevelN: part N's level, as last set */
        got = fm_part_level_set[atoi(what + 6) % FM_NPART];
    else if (!strcmp(what, "bedvol"))             /* every bed's volume (the mixer's Nature page, PRESETS), as last set */
        got = fm_bed_vol_set;
    else if (!strncmp(what, "bedlevel", 8))        /* bedlevelN: bed N's level, as last set (0 the wind, 1 water) */
        got = fm_bed_level_set[atoi(what + 8) % FM_NBED];
    else if (!strncmp(what, "bedmod", 6))          /* bedmodN: bed N's modulation, as last set (0 the wind) */
        got = fm_bed_mod_set[atoi(what + 6) % FM_NBED];
    else if (!strcmp(what, "lastkey"))            /* the white key of the last scene note (conductor.c) */
        got = cd.last_deg;
    else if (!strcmp(what, "textfit")) {          /* every knob's name and every value it can show, in this
                                                  * scene and on the Key page, fit its quarter of the bar (56 px), and
                                                  * the scene's name its tab: the ones that don't */
        const int16_t (*kt)[4] = amb.sc == &SCENE_BAMBOO ? BB_KNOB : amb.sc == &SCENE_WILLOW ? WO_KNOB : amb.sc == &SCENE_RAIN ? RN_KNOB : amb.sc == &SCENE_AURORA ? AU_KNOB : amb.sc == &SCENE_SNOW ? SN_KNOB : SEA_KNOB;
        int i, v;
        got = 0;
        if (!amb.sc) {
            printf("  textfit: no scene playing\n");
            got = 99;
        }
        for (i = 0; amb.sc && i < SC_NUSED; i++) {
            int16_t keep = amb.kv[i];
            int lo = kt[i][0], hi = kt[i][1] > kt[i][0] ? kt[i][1] : 100;
            for (v = lo; v <= hi; v++) {
                char n[12], val[12];
                const felucca_font_t *f;
                if (kt[i][1] > kt[i][0])
                    amb.kv[i] = (int16_t)v;
                else
                    proj.par[P_REVERB] = (int16_t)v;
                amb.sc->knob_text(i, n, val);
                f = amb_val_font(val);
                if (text_w(f, val) > 56 || text_w(amb_name_font(n), n) > 56) {
                    if (got < 8)
                        printf("  textfit: %s knob %d \"%s\" = \"%s\" (%d, %d px)\n", amb.sc->name, i, n, val,
                               (int)text_w(amb_name_font(n), n), (int)text_w(f, val));
                    got++;
                }
            }
            amb.kv[i] = keep;
        }
        if (amb.sc && 28 + text_w(amb_name_font("Mood"), "Mood") / 2 + 3 + 4 > 56) {   /* (the tweaked mood's dot after
                                                  * the Mood knob's name: inside its card) */
            printf("  textfit: the tweaked mood's dot\n");
            got++;
        }
        for (i = 0; amb.sc && i < 4; i++) {           /* the Key page (every scene's): its names and every value */
            int k;
            for (k = 0; k < AMB_KEYN[i]; k++) {
                const char *nm = AMB_KEYS[AMB_KEYNAME + i], *val = AMB_KEYS[AMB_KEYO[i] + k];
                const felucca_font_t *f = amb_val_font(val);
                if (text_w(f, val) > 56 || text_w(amb_name_font(nm), nm) > 56) {
                    printf("  textfit: Key page \"%s\" = \"%s\" (%d px)\n", nm, val, (int)text_w(f, val));
                    got++;
                }
            }
        }
        if (amb.sc) {                                 /* the mixer's Sound page: each word in its column */
            int k;
            for (k = 0; k < AMB_NSOUND; k++) {
                char w[2][12];
                amb_two_words(AMB_SOUND_VAL[k], w[0], w[1]);
                if (text_w(&FONT_XS, w[0]) > 44 || text_w(&FONT_XS, w[1]) > 44) {
                    printf("  textfit: the mixer's sound \"%s\"\n", AMB_SOUND_VAL[k]);
                    got++;
                }
            }
        }
        if (amb.sc) {                             /* the FX mode: its names and values (each number at its widest),
                                                  * its tabs */
            int k, w = 0;
            for (k = 0; k < AMB_NFX; k++)
                if (text_w(amb_name_font(AMB_FX_NAME[k]), AMB_FX_NAME[k]) > 56) {
                    printf("  textfit: FX \"%s\"\n", AMB_FX_NAME[k]);
                    got++;
                }
            if (amb_val_font("740 ms") != &FONT_M || amb_val_font("100") != &FONT_M || amb_val_font("Off") != &FONT_M) {
                printf("  textfit: FX values\n");
                got++;
            }
            for (k = 0; k < FM_RV_N + FM_DL_N; k++) {   /* the kinds, in the face the card falls back to */
                const char *nm = k < FM_RV_N ? AMB_RV_NAME[k] : AMB_DL_NAME[k - FM_RV_N];
                if (text_w(amb_val_font(nm), nm) > 56) {
                    printf("  textfit: FX kind \"%s\"\n", nm);
                    got++;
                }
            }
            for (k = 0; k < AMB_NFXPAGE; k++)
                w += (int)text_w(&FONT_XS, AMB_FXPAGE_NAME[k]);
            if (w > 224 - 6 * AMB_NFXPAGE) {
                printf("  textfit: FX tabs (%d px of their words)\n", w);
                got++;
            }
        }
        if (amb.sc) {                             /* the track mode's screen: the tracks' words in their 44 px, each
                                                  * track's name with each sound it can play (the face falls back), the
                                                  * line under them, the pages' words, every name in 54 px and every
                                                  * value at its widest in a face that fits 53 px */
            static const char *const WIDE[] = {"Soft Swell", "Triangle", "Falling", "Rising", "Square", "Random", "Normal", "+12",
                                               "-12", "100", "R7", "L7", "32", "Scene", "Off", "On",
                                               "Stone 8", "Metal 8", "Glass 8", "Super", "Dust", "O-U", "One", "40"};
            char v[24];
            int k, w = 0, keep = amb.etrack;
            for (k = 0; k < AMB_NTRACK; k++)
                if (text_w(&FONT_XS, AMB_TRACK_NAME[k]) > 42) {
                    printf("  textfit: track mode's track \"%s\"\n", AMB_TRACK_NAME[k]);
                    got++;
                }
            for (k = 0; k < AMB_NTRACK; k++) {
                int32_t x = text_w(&FONT_S, AMB_TRACK_NAME[k]) + 22, j;
                for (j = 1; j < AMB_NSOUND; j++) {   /* (its whole name: "Modal Wood") */
                    amb_sound_full(j, v);
                    if (text_w(&FONT_S, v) > 204 - x) {
                        printf("  textfit: track mode's title \"%s %s\"\n", AMB_TRACK_NAME[k], v);
                        got++;
                    }
                }
            }
            for (k = 0; k < (int)NSCENES; k++) {
                copy_str(v, SCENES[k]->name, 12);
                if (text_w(&FONT_XS, v) + text_w(&FONT_XS, " - MIDI 5 - EDIT to close") > 216
                    || text_w(&FONT_XS, "keys and MIDI 16 - EDIT to close") > 216) {
                    printf("  textfit: track mode's line under the title\n");
                    got++;
                }
            }
            {                                 /* the whole screens' titles, the page number at their right */
                static const char *const T[3] = {"Effects - Chorus", "Mixer - Reverb", "Global - Channels"};
                for (k = 0; k < 3; k++)
                    if (text_w(&FONT_S, T[k]) > 190) {
                        printf("  textfit: the title \"%s\"\n", T[k]);
                        got++;
                    }
            }
            for (k = 0; k < AMB_NTPAGE; k++)
                w += (int)text_w(&FONT_XS, AMB_TPAGE_NAME[k]);
            if (w > 228 - 4 * AMB_NTPAGE) {
                printf("  textfit: track mode's pages (%d px of their words)\n", w);
                got++;
            }
            for (k = 0; k < AMB_NT; k++)
                if (text_w(amb_tname_font(AMB_T_NAME[k]), AMB_T_NAME[k]) > 54) {
                    printf("  textfit: track mode's name \"%s\"\n", AMB_T_NAME[k]);
                    got++;
                }
            for (k = 0; k < FM_NENG; k++)              /* (the Sound's name: its engine's) */
                if (text_w(amb_tname_font(AMB_ENG_NAME[k]), AMB_ENG_NAME[k]) > 54) {
                    printf("  textfit: track mode's name \"%s\"\n", AMB_ENG_NAME[k]);
                    got++;
                }
            for (k = 0; k < (FM_NENG - 1) * 8; k++)    /* (the other engines' FM and Tone pages, their tabs) */
                if (text_w(amb_tname_font(AMB_ENG_T[k / 8][k % 8]), AMB_ENG_T[k / 8][k % 8]) > 54) {
                    printf("  textfit: track mode's name \"%s\"\n", AMB_ENG_T[k / 8][k % 8]);
                    got++;
                }
            for (k = 1; k < FM_NENG; k++)
                if (w - (int)text_w(&FONT_XS, AMB_TPAGE_NAME[2]) + (int)text_w(&FONT_XS, AMB_ENG_NAME[k]) > 228 - 4 * AMB_NTPAGE) {
                    printf("  textfit: track mode's pages with \"%s\"\n", AMB_ENG_NAME[k]);
                    got++;
                }
            for (k = 0; k < (int)(sizeof WIDE / sizeof WIDE[0]); k++)
                if (text_w(amb_tval_font(WIDE[k]), WIDE[k]) > 53) {
                    printf("  textfit: track mode's value \"%s\"\n", WIDE[k]);
                    got++;
                }
            for (k = 1; k < AMB_NSOUND; k++)
                if (text_w(amb_tval_font(AMB_SOUND_VAL[k]), AMB_SOUND_VAL[k]) > 53) {
                    printf("  textfit: track mode's sound \"%s\"\n", AMB_SOUND_VAL[k]);
                    got++;
                }
            amb.etrack = (uint8_t)keep;
        }
        if (amb.sc) {                             /* the status bar: each scene's name with its widest mood, playing from
                                                  * a sequencer ("EXT"), the widest key and scale, the load at 100 %,
                                                  * MIDI out on: the left ones inside the bar, the battery still shown.
                                                  * And as it starts (its first mood, playing, a plain key: A, drifting
                                                  * to D or E, in Pyeongjo, Gyemyeon or Bright), the load two digits:
                                                  * all three on the right shown */
            char key[24], wk[24] = "", dk[24] = "";
            int k, j, m, nr;
            static const uint8_t FIVE[3] = {SC_YO, SC_MINYO, SC_BRIGHT};
            for (k = 1; k < 13; k++)
                for (j = 0; AMB_KEYS[k][1] != '#' && j < 3; j++) {
                    copy_str(key, AMB_KEYS[k], 2);
                    copy_str(key + strlen(key), " ", 1);
                    copy_str(key + strlen(key), AMB_KEYS[13 + AMB_SCALE_POS[FIVE[j]]], 11);
                    if (text_w(&FONT_XS, key) > text_w(&FONT_XS, dk))
                        copy_str(dk, key, 23);
                }
            for (k = 0; k < (int)NSCENES; k++) {
                int32_t x = amb_bar_items(SCENES[k]->name, SCENES[k]->mood_name(0), 1, dk, "99%", 1, 100, &nr, 0, 0);
                printf("  (the bar as it starts: \"%s %s %s\" to %d px, %d of the right's 3)\n", SCENES[k]->name,
                       SCENES[k]->mood_name(0), dk, (int)x, nr);
                if (nr < 3) {
                    printf("  textfit: the bar as %s starts leaves out %d on the right\n", SCENES[k]->name, 3 - nr);
                    got++;
                }
            }
            uint8_t keep = proj.scale;
            for (k = 0; k < 12; k++)                 /* (the Key page's names for the scale playing: AMB_SCALE_POS) */
                for (j = 1; j < AMB_KEYN[1]; j++) {
                    proj.scale = AMB_SCALE_AT[j];
                    if (k == 0 && AMB_SCALE_POS[cd_scale_of(-1)] != j) {
                        printf("  textfit: the bar's name for scale %d\n", AMB_SCALE_AT[j]);
                        got++;
                    }
                    copy_str(key, AMB_KEYS[1 + k], 2);
                    copy_str(key + strlen(key), " ", 1);
                    copy_str(key + strlen(key), AMB_KEYS[13 + j], 11);
                    if (text_w(&FONT_XS, key) > text_w(&FONT_XS, wk))
                        copy_str(wk, key, 23);
                }
            proj.scale = keep;
            for (k = 0; k < (int)NSCENES; k++) {
                const char *wm = "";
                int32_t x;
                for (m = 0; m < SCENES[k]->nmood; m++)
                    if (text_w(&FONT_XS, SCENES[k]->mood_name(m)) > text_w(&FONT_XS, wm))
                        wm = SCENES[k]->mood_name(m);
                x = amb_bar_items(SCENES[k]->name, wm, 2, wk, "100%", 1, 100, &nr, 0, 0);
                printf("  (the bar: \"%s %s EXT %s\" to %d px, %d of the right's 3)\n", SCENES[k]->name, wm, wk, (int)x, nr);
                if (x > 234 || nr < 1) {
                    printf("  textfit: the bar \"%s %s %s\" (%d px)\n", SCENES[k]->name, wm, wk, (int)x);
                    got++;
                }
            }
        }
        if (amb.sc) {                             /* the pages' tabs along the card: their words, 6 px each around them */
            int w = 0;
            for (i = 0; i < SC_NPAGE; i++)
                w += (int)text_w(&FONT_XS, amb_page_name(i));
            if (w > 224 - 6 * SC_NPAGE) {
                printf("  textfit: the tabs (%d px of their words, %d at most)\n", w, 224 - 6 * SC_NPAGE);
                got++;
            }
        }
    } else if (!strcmp(what, "fontxs"))            /* the smallest face's height, px (11 px Open Sans: 13) */
        got = FONT_XS.h;
    else if (!strcmp(what, "race"))               /* screen transfers whose buffer was written before they ended */
        got = (long)lcd_races;
    else if (!strcmp(what, "stale"))              /* strips whose screen differed from the drawn frame (sent in part) */
        got = (long)r8_stale;
#ifndef OM_WEB
    else if (!strcmp(what, "r8guard"))            /* guard bytes changed round the scene's two buffers: a write past
                                                  * their rows (render8.c); every script is looked at when it ends */
        got = r8_guard_bad();
#endif
    else if (!strncmp(what, "led", 3)) {          /* ledNAME: a button's light: 2 bright, 1 dim, 0 off */
        int i;
        for (got = -1, i = 0; i < NB; i++)
            if (!strcmp(what + 3, BTN_N[i]))
                got = (lit_btn >> i & 1u) ? 2 : (dim_set ? (int)(dim_btn >> i & 1u) : glow_on);
    } else if (!strcmp(what, "keylit")) {         /* how many keys are bright */
        uint32_t m = lit_keys;
        for (got = 0; m; m &= m - 1u)
            got++;
    } else if (!strncmp(what, "keylight", 8)) {   /* keylightwN / keylightbN: a key's light, 2 bright, 1 dim, 0 off */
        int n = atoi(what + 9), id = what[8] == 'w' ? WHITE_K[n & 15] : BLACK_K[n % 11];
        got = (lit_keys >> id & 1u) ? 2 : (dim_set ? (int)(dim_keys >> id & 1u) : 0);
    } else if (!strcmp(what, "scene"))              /* which scene (SCENES[] in ui.c: 0 the Sunset Sea, 1 the Snowfield) */
        got = proj.scene;
    else if (!strncmp(what, "sound", 5))          /* soundN: scene slot N's sounds' version, as saved */
        got = proj.sound[atoi(what + 5) % PROJ_NSLOT];
    else if (!strcmp(what, "scnotes"))            /* notes the conductor has played (echoes apart) */
        got = (int)cd.notes;
    else if (!strcmp(what, "keyoff"))             /* the drift's key offset, cents */
        got = (int)cd.key_off;
    else if (!strcmp(what, "scalecur"))           /* the drift's scale (the engine's, in a scene) */
        got = cd.scale_cur;
    else if (!strcmp(what, "key1cents"))          /* the pitch white key 1 plays now (the engine's tuning), cents */
        got = (int)fm_key_cents(1);
    else if (!strcmp(what, "changes"))            /* key or scale moves so far */
        got = (int)cd.changes;
    else if (!strcmp(what, "drifted"))            /* 1 if the drift has moved the key or the scale */
        got = cd.key_off != 0.0f || cd.scale_cur != proj.par[P_SCALE];
    else if (!strcmp(what, "quiets"))             /* the notes' rests */
        got = (long)cd.quiets;
    else if (!strcmp(what, "loopnotes"))          /* notes the loops chose */
        got = (long)cd.loop_notes;
    else if (!strcmp(what, "arc"))                /* the arc now, -100 .. 100 */
        got = (long)(cd.arc * 100.0f);
    else if (!strcmp(what, "breaths"))            /* the drone's breaths, and those sat out */
        got = (long)cd.dv_breaths;
    else if (!strcmp(what, "sits"))
        got = (long)cd.dv_sits;
    else if (!strcmp(what, "barink") || !strcmp(what, "cardink")) {   /* the status bar's (rows 0..23) or the card's
                                                  * (164..239) pixels on the screen that are not the UI's paper */
        int k, y0 = what[0] == 'b' ? 0 : AMB_CARD_Y, y1 = what[0] == 'b' ? AMB_BAR_H : 240;
        lcd_flush_host();
        for (got = 0, k = y0 * 240; k < y1 * 240; k++)
            got += fb[k] != swap16(r8_ui_bg);
    } else if (!strcmp(what, "barmsg"))           /* the status bar shows a message now (say), not the status */
        got = amb_bar_msg() && !amb_ui_hidden() && !r8_ui_only;
    else if (!strcmp(what, "page"))               /* the knobs' page shown (0 the scene's, Mix, Nature, 3 Music, Key, Tempo) */
        got = amb.page;
    else if (!strcmp(what, "card"))               /* the knobs' card drawn now (1), or the scene alone (0) */
        got = amb_card();
    else if (!strcmp(what, "bare"))               /* the visual mode (HOME held): the card only while a knob turns */
        got = proj.bare;
    else if (!strncmp(what, "tsound", 6))         /* tsoundN: track N's sound, 1..4, 5 Play (0 the scene's) */
        got = amb_tsound(atoi(what + 6) - 1);
    else if (!strcmp(what, "echooct"))            /* a key's echo above the key, cents */
        got = (int)(cd_echo_up(3) - cd_cents(3) + 0.5f);
    else if (!strcmp(what, "runstale")) {         /* an accent's run after a bird let go: its notes on another track */
        int j;
        for (j = 0; j < CD_NRUN; j++) {
            cd.run[j].at = 0;
            cd.run[j].part = 1;
        }
        cd_run(0.5f, 1, 3, 100, 0.5f);
        got = 0;
        for (j = 0; j < CD_NRUN; j++) {
            got += cd.run[j].at && cd.run[j].part;
            cd.run[j].at = 0;
            cd.run[j].part = 0;
        }
    } else if (!strcmp(what, "answer"))             /* the Play track's answer (SEQ, the mixer's Notes page) */
        got = proj.play[FM_TR_NOTES];
    else if (!strcmp(what, "theme"))              /* the UI's colors: 0 light, 1 dark (the global menu) */
        got = proj.theme;
    else if (!strcmp(what, "barhide"))            /* the bar's items hidden, a bit each (ui.c AMB_BAR_*) */
        got = proj.barhide;
    else if (!strcmp(what, "menu"))               /* the global menu (GLO: 1), the whole screen */
        got = amb.menu;
    else if (!strncmp(what, "cc16_", 5))          /* cc16_N: channel 16's CC N, as last sent (-1: never) */
        got = cc16[atoi(what + 5) & 127];
    else if (!strcmp(what, "lights"))             /* the keys' lights (the menu's Lights): 0 Off, 1 Full, 2 Auto */
        got = proj.leds;
    else if (!strcmp(what, "mpage"))              /* its page shown, 0 MIDI Out, 1 MIDI In, 2 Receive, 3 Screen, 4 Status */
        got = amb.mpage;
    else if (!strcmp(what, "mflags"))             /* its MIDI: the flags (app.h MF_*), Play Ch, Track Ch, Send as saved */
        got = proj.midiflags;
    else if (!strcmp(what, "mplay"))
        got = proj.mplay;
    else if (!strcmp(what, "mtrack"))
        got = proj.mtrack;
    else if (!strcmp(what, "msend"))              /* MIDI Out as saved: Send (ui.c AMB_MS_*), Line, Max Len, Channel - 1 */
        got = proj.mout[0];
    else if (!strcmp(what, "mline"))
        got = proj.mout[1];
    else if (!strcmp(what, "mlen"))
        got = proj.mout[2];
    else if (!strcmp(what, "mch"))
        got = proj.mout[3];
    else if (!strncmp(what, "mpch", 4))           /* mpchN: part N's channel out now (fm_part_midi's, -1 none) */
        got = fm_part_mch_set[atoi(what + 4) & 7];
    else if (!strcmp(what, "mlastpart"))          /* the part the last MIDI note in went to (-1: dropped, its port off) */
        got = midi_last;
    else if (!strcmp(what, "thru"))               /* the TRS jack's messages sent on to USB out (Thru) */
        got = midi_thru;
    else if (!strcmp(what, "contrast") || !strcmp(what, "contrastdim")) {   /* the lowest contrast x 10 of the two
                                                  * themes on each of their grounds (the paper, a card, the bar): the
                                                  * ink (contrast), or the dim words and the warm color (contrastdim:
                                                  * only on big values, the 3:1 rule) (WCAG's ratio, the RGB565 colors) */
        static const int GROUND[3] = {0, 1, 5};
        int th, j, f, dim = what[8] != 0;
        double lo = 99.0;
        for (th = 0; th < 2; th++)
            for (f = dim ? 2 : 3; f <= (dim ? 4 : 3); f += 2)
                for (j = 0; j < 3; j++) {
                    double a = lum565(AMB_THEME[th][f]), b = lum565(AMB_THEME[th][GROUND[j]]);
                    double c = (a > b ? a + 0.05 : b + 0.05) / (a > b ? b + 0.05 : a + 0.05);
                    if (c < lo)
                        lo = c;
                }
        got = (long)(lo * 10.0);
    }
    else if (!strcmp(what, "edit"))               /* the track mode (EDIT: 1), the whole screen */
        got = amb.edit;
    else if (!strcmp(what, "etrack"))             /* the track it shows, 0..3 the scene's, 4 Play */
        got = amb.etrack;
    else if (!strcmp(what, "tpage"))              /* its page shown, 0 Track .. 5 Motion */
        got = amb.tpage;
    else if (!strncmp(what, "tr", 2) && what[2] >= '0' && what[2] <= '4' && what[3] == '_')   /* trN_F: track N's
                                                                  * field F as shown (ui.c: fumi.h FM_TR_*, AMB_T_*) */
        got = amb_tr_get(what[2] - '0', atoi(what + 4) % AMB_NT);
    else if (!strncmp(what, "cdtn", 4))           /* cdtnN: part N's Notes, as the conductor has it */
        got = cd_tn[atoi(what + 4) % FM_NPART];
    else if (!strcmp(what, "keypic"))             /* the keys' picture (the Play track's Picture: 1 on) */
        got = sc_key_pic;
    else if (!strncmp(what, "pbyte", 5) && what[5] >= '0' && what[5] <= '7' && what[6] == '_')   /* pbyteN_K: part N's
                                                                         * patch byte K as it plays (134 the algorithm) */
        got = fm_part_byte(what[5] - '0', atoi(what + 7));
    else if (!strcmp(what, "cdbird"))             /* a bird: 2 .. 4 soft calls on the High, high in the range: 1 */
        got = cd_bird_check();
    else if (!strcmp(what, "anim"))               /* the cards are moving (amb_anim) */
        got = amb_an_dx(0) != 0;
    else if (!strcmp(what, "pillok"))             /* the lit tab has arrived */
        got = amb.pl_x == amb.pt_x && amb.pl_w == amb.pt_w;
    else if (!strcmp(what, "mix"))                /* the mixer (ENV) open */
        got = amb.mix;
    else if (!strcmp(what, "mxpage"))             /* its page, 0 Sound .. 4 Notes */
        got = amb.mxpage;
    else if (!strcmp(what, "kbd0") || !strcmp(what, "kbd1") || !strcmp(what, "kbd2") || !strcmp(what, "kbd3"))
        got = proj.kbd[what[3] - '0'];
    else if (!strcmp(what, "cdkeys"))             /* the keys' layer: Piano's pitch, every chord in the scale: 1 */
        got = cd_keys_check();
    else if (!strcmp(what, "fxm"))                /* the FX mode (LFO): the effects on the card (1) */
        got = amb.fxm;
    else if (!strcmp(what, "fxdrift")) {          /* the drift's effects moved off their setting now (ui.c amb_dr) */
        int k;
        got = 0;
        for (k = 0; k < AMB_NDRIFT; k++)
            got += amb_dr.sent[k] != -128 && amb_dr.sent[k] != 0;
    } else if (!strcmp(what, "fxpage"))             /* the FX mode's page shown, 0 Reverb .. 5 Color */
        got = amb.fxpage;
    else if (!strncmp(what, "fmfx", 4))           /* fmfxN: the engine's effect N (fumi.h FM_FX_*), as last set */
        got = fm_fx_set[atoi(what + 4) % FM_NFX];
    else if (!strncmp(what, "fx", 2) && what[2] >= '0' && what[2] <= '9')   /* fxN: this scene's effect N (ui.c AMB_FX_*,
                                                                               * as kept: the kinds in fx2) */
        got = atoi(what + 2) % AMB_NFX < PROJ_NFX ? proj.fx[amb_slot()][atoi(what + 2) % AMB_NFX]
                                                   : proj.fx2[amb_slot()][atoi(what + 2) % AMB_NFX - PROJ_NFX];
    else if (!strncmp(what, "fader", 5))          /* faderN: track N's (1..5, 5 Play) fader as the mixer shows it */
        got = amb_tr_get((atoi(what + 5) + 4) % 5, AMB_T_FADER);
    else if (!strncmp(what, "fmfader", 7))        /* fmfaderN: part N's fader as given the engine (-1: the scene's) */
        got = fm_part_fader_set[atoi(what + 7) % FM_NPART];
    else if (!strncmp(what, "dsend", 5))          /* dsendN: part N's delay send, as last set */
        got = fm_part_dsend_set[atoi(what + 5) % FM_NPART];
    else if (!strncmp(what, "meter", 5))          /* meterN: part N's meter as the mixer draws it (0..100+) */
        got = (int)(fm_part_meter[atoi(what + 5) % FM_NPART] * (100.0f / 0.18f));
    else if (!strncmp(what, "send", 4))           /* sendN: part N's reverb send, as last set */
        got = fm_part_send_set[atoi(what + 4) % FM_NPART];
    else if (!strncmp(what, "ped", 3) && what[3] >= '1' && what[3] <= '7' && what[4] >= '0' && what[4] <= '3')
        got = fm_part_edit_set[what[3] - '0'][what[4] - '0'];   /* pedNK: part N's touch K (fumi.h FM_ED_*), as
                                                                 * last given to the engine */
    else if (!strcmp(what, "tweaks"))             /* the scene's tweaked moods, a bit each */
        got = proj.tweak[SCENES[proj.scene % NSCENES]->slot % PROJ_NSLOT];
    else if (!strcmp(what, "resetm"))             /* the mood the Mood knob is on "Reset" of, or -1 */
        got = amb.reset_m;
    else if (!strcmp(what, "confirm"))            /* a reset asking (1 everything, 2 a mood, 3 a track's sound), or 0 */
        got = amb.cf;
    else if (!strncmp(what, "trraw", 5) && what[6] == '_')   /* trrawN_F: track N's field F as kept (0: the instrument's) */
        got = amb_trec(what[5] - '0')[atoi(what + 7) % FM_TRN];
    else if (!strncmp(what, "tedraw", 6))         /* tedrawN: track N's touch as kept (four nibbles) */
        got = *amb_tedp(what[6] - '0');
    else if (!strncmp(what, "tredited", 8))       /* treditedN: track N's sound not as its instrument has it */
        got = amb_tr_edited(what[8] - '0');
    else if (!strcmp(what, "saying"))             /* a message up now, on whatever screen (barmsg: the first screen's) */
        got = amb_bar_msg();
    else if (!strncmp(what, "mxstate", 7))        /* mxstateN: mixer column N's foot (1..5): 0 its knob, 1 Mute, 2 Next,
                                                  * 3 Trim, 4 MIDI */
        got = amb_mx_state(atoi(what + 7) - 1);
    else if (!strncmp(what, "cardfixed", 9))      /* cardfixedK: the first screen's knob K (0..3) of the page shown held
                                                  * in the mixer ("Fixed") */
        got = amb_card_fixed(amb_knob_at(amb.page * 4 + atoi(what + 9)));
    else if (!strcmp(what, "fxbypshown")) {       /* the effects' page shown says its effect is bypassed */
        char b[24];
        got = amb_fx_byp_page(b);
    }
    else if (!strcmp(what, "bassleft"))           /* the bass: bars left of its phrase (a note's or a rest's) */
        got = cd.bass_left;
    else if (!strcmp(what, "bassheld"))           /* .. its note of now still held by the engine (not let go, not cut) */
        got = cd.bass_on && fm_voice_held(CD_BASS + 2 * (int)cd.bass_bank);
    else if (!strcmp(what, "bassids"))            /* its two ids held by the engine now: bit 0, bit 1 */
        got = fm_voice_held(CD_BASS) | fm_voice_held(CD_BASS + 2) << 1;
    else if (!strcmp(what, "touched"))            /* the card's knob marked as just turned (0..3), or -1 */
        got = plat_ms() < amb.touch_until ? amb.touched : -1;
    else if (!strcmp(what, "sayown"))             /* the bar says a mood is "your own now" (its first tweak) */
        got = amb_bar_msg() && !strncmp(ui.msg[1], "your own", 8);
    else if (!strcmp(what, "midiheld")) {         /* the notes MIDI in holds now */
        int k;
        for (got = 0, k = 0; k < MIDI_NSLOT; k++)
            got += midi_slot[k] != 0;
    }
    else if (!strcmp(what, "notegap")) {         /* the longest stretch with no scene note since the last look, s */
        printf("  (longest gap ended %.0f s in)\n", gap_at / 1000.0);
        got = (long)(gap_max / 1000u);
        gap_max = 0;
    } else if (!strcmp(what, "sentavg")) {         /* the share of the screen sent a frame, %, since the last look */
        got = sent_frames ? (long)(100.0 * sent_tot / (double)sent_frames / (240.0 * 240.0) + 0.5) : 0;
        printf("  (sends ~%.1f ms a frame)\n", sent_frames ? send_us / 1000.0 / (double)sent_frames : 0.0);
        sent_tot = 0.0;
        send_us = 0.0;
        sent_frames = 0;
    } else if (!strcmp(what, "progsframe"))         /* the most journal programs in one frame (a save a piece a
                                                  * frame in a scene, the key lights scanned between) */
        got = jr_progs_max;
    else if (!strcmp(what, "heavies"))            /* heavy falls the conductor has sounded */
        got = cd.heavy_n;
    else if (!strcmp(what, "echoes"))             /* echoes the conductor has played */
        got = (int)cd.echoes;
    else if (!strcmp(what, "drones")) {           /* the drone's notes held (three voices, two ids each: 0..5) */
        int k;
        for (got = 0, k = 0; k < 6; k++)
            got += fm_voice_held(FM_VOICE_ID + k);
    } else if (!strncmp(what, "note", 4) && what[4] >= '0' && what[4] <= '9') {   /* noteN: 1 if channel 1's note N
                                                                                      * sounds, held (the Play track's) */
        int k, n = atoi(what + 4);
        for (got = 0, k = 0; k < MIDI_NSLOT; k++)
            got |= midi_slot[k] == (uint16_t)(n + 1) && fm_voice_held(FM_MIDI_VID + k);
    }
    else if (!strncmp(what, "voice", 5))          /* voiceN: 1 if the scene note FM_VOICE_ID + N sounds, held */
        got = fm_voice_held(FM_VOICE_ID + atoi(what + 5));
    else if (!strcmp(what, "kept"))               /* the scene's picture is kept (REC) */
        got = 0;                                   /* (nothing is kept) */
    else if (!strcmp(what, "regrows"))            /* new pictures grown in this scene (PLAY, nights) */
        got = (int)amb.regrows;
    else if (!strcmp(what, "seed16"))             /* the picture's seed, low 16 bits */
        got = (int)(amb.seed & 0xFFFFu);
    else if (!strcmp(what, "fade"))               /* the palette's brightness, 0..256 */
        got = (int)r8_fade;
    else if (!strcmp(what, "dronetop") || !strcmp(what, "dronelow")) {   /* over every chord, at the tuning now: */
        int c0 = cd.chord, c;                         /* the highest upper note / the lowest root, Hz */
        float top = 0.0f, low = 1e9f, dc[3];
        for (c = 0; c < 5; c++) {
            cd.chord = c;
            cd_drone_cents(dc);
            top = fmaxf(top, 440.0f * powf(2.0f, fmaxf(dc[1], dc[2]) / 1200.0f));
            low = fminf(low, 440.0f * powf(2.0f, dc[0] / 1200.0f));
        }
        cd.chord = c0;
        got = (int)(what[5] == 't' ? top : low);
    } else if (!strcmp(what, "tonic"))              /* white key 0, the drone's home: its note, 0 C .. 11 B */
        got = ((int)lroundf((cd_cents(0) + 900.0f) / 100.0f) % 12 + 12) % 12;
    else if (!strcmp(what, "chord"))
        got = cd.chord;
    else if (!strcmp(what, "scalenow"))
        got = cd.scale_cur;
    else if (!strncmp(what, "knob", 4))           /* knobN: the current scene's saved knob N (0..7) */
        got = amb.kv[atoi(what + 4) % SC_NKNOB];
    else if (!strcmp(what, "jr_progs"))           /* page programs into the save journal */
        got = (int)jr_progs;
    else if (!strcmp(what, "jr_reclaims"))        /* journal sectors reclaimed when it was full */
        got = (int)jr.reclaims;
    else if (!strcmp(what, "jr_free"))            /* erased journal slots left in a row */
        got = jr.free;
    else if (!strcmp(what, "jr_erases"))          /* sector erases of the save journal (at boot only) */
        got = (int)jr_erases;
    else if (!strcmp(what, "save_seq"))           /* the project's save count */
        got = (int)proj.save_seq;
    else if (!strcmp(what, "store_writes"))
        got = (int)store_writes;
    else if (!strcmp(what, "midi_out"))
        got = (int)midi_out_count;
    else if (!strcmp(what, "mididup"))            /* note-ons sent over the same note still on (since midireset) */
        got = (int)midi_dup;
    else if (!strncmp(what, "midimaxlen", 10))    /* midimaxlenN: the longest note out on channel N, ms (since midireset) */
        got = (int)midi_maxlen[(atoi(what + 10) - 1) & 15];
    else if (!strncmp(what, "midion", 6))         /* midionN: note-ons sent on channel N (1..16) */
        got = (int)midi_on_ch[(atoi(what + 6) - 1) & 15];
    else if (!strcmp(what, "midiopen")) {         /* notes sent on with no off yet (none stuck: 0 once let go) */
        int c, n;
        for (got = 0, c = 0; c < 16; c++)
            for (n = 0; n < 128; n++)
                got += midi_open[c][n];
    } else if (!strcmp(what, "cclate")) {         /* counter notes waiting longer than any is asked to (a scene
                                                   * left: none of its own by the old clock) */
        int n;
        for (got = 0, n = 0; n < cd_cqn; n++)
            got += (int32_t)(cd_cq[n].at - cd.now_ms) > 2000;
    } else if (!strcmp(what, "stopped"))            /* MIDI's Stop holds the scene's own music */
        got = amb.stopped;
    else if (!strcmp(what, "fmtape"))             /* the tape as the engine has it */
        got = fm_tape_set;
    else if (!strcmp(what, "fxbyp"))              /* the effects' bypass bits (ARP + black keys, ui.c AMB_BYP_*) */
        got = amb.fxbyp;
    else if (!strcmp(what, "demo"))               /* the demo on (GLO's Demo page) */
        got = amb.demo;
    else if (!strncmp(what, "pmood", 5))          /* pmoodN: scene slot N's mood in the project */
        got = proj.mood[atoi(what + 5) % PROJ_NSLOT];
    else if (!strcmp(what, "cdrange"))            /* the conductor's range now: its lowest white key x 100 + how many */
        got = cd.lo * 100 + cd.n;
    else if (!strcmp(what, "cdmute"))             /* the tracks left to MIDI (CC 122), bit p part p */
        got = cd_mute;
    else if (!strcmp(what, "nvoices"))
        got = fm_nvoices;
    else if (!strcmp(what, "cmddrops"))           /* engine commands dropped so far (its queue full) */
        got = (int)fm_cmd_drops;
    else if (!strcmp(what, "custom"))
        got = fm_patch_custom;
    else if (!strcmp(what, "grains"))             /* the delay's Grains: pieces begun, heads that crossed the writing */
        got = fm_gr_begun;
    else if (!strcmp(what, "grbad"))
        got = fm_gr_bad;
    else if (!strcmp(what, "dlon"))
        got = fm_dly_on();
    else if (!strcmp(what, "playbend10"))
        got = (int)(fm_play_bend_now * 10.0f + (fm_play_bend_now < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "bend10"))
        got = (int)(fm_bend_cents * 10.0f);
    else if (!strncmp(what, "par", 3))            /* parN: parameter N (fumi.h P_*) */
        got = proj.par[atoi(what + 3)];
    else if (!strcmp(what, "peak_db_max") || !strcmp(what, "peak_db_min")) {
        double db = 20.0 * log10(peak_out > 1e-9f ? peak_out : 1e-9f);
        int bad = what[8] == 'm' && what[9] == 'a' ? db > atof(val) : db < atof(val);
        printf("%s peak %.1f dBFS (%s %s)\n", bad ? "FAIL" : "  ok", db, what + 8, val);
        return bad;
    } else {
        printf("FAIL unknown expect %s\n", what);
        return 1;
    }
    if (val[0] == '<' || val[0] == '>') {
        int lim = (int)strtol(val + 1, 0, 0);
        if (val[0] == '<' ? got >= lim : got <= lim) {
            printf("FAIL expect %s %s, got %d\n", what, val, got);
            return 1;
        }
        printf("  ok %s == %d (%s)\n", what, got, val);
        return 0;
    }
    if (got != (int)strtol(val, 0, 0)) {
        printf("FAIL expect %s == %s, got %d\n", what, val, got);
        return 1;
    }
    printf("  ok %s == %d\n", what, got);
    return 0;
}

#ifndef OM_WEB
int main(int argc, char **argv)
{
    FILE *sc;
    char line[512], out[400];
    const char *dir = argc > 2 ? argv[2] : ".";
    int lineno = 0, fails = 0;
    if (argc < 2) {
        fprintf(stderr, "usage: zen_host SCRIPT [OUTDIR]\n");
        return 2;
    }
    sc = fopen(argv[1], "r");
    if (!sc) {
        perror(argv[1]);
        return 2;
    }
    snprintf(out, sizeof out, "%s/midi_out.txt", dir);
    midi_log = fopen(out, "w");
    r8_guard_arm();
    boot();
    while (fgets(line, sizeof line, sc)) {
        char cmd[32] = {0}, a[256] = {0}, b[64] = {0}, c[64] = {0};
        lineno++;
        if (line[0] == '#' || sscanf(line, "%31s %255s %63s %63s", cmd, a, b, c) < 1)
            continue;
        if (!strcmp(cmd, "wait"))
            run_ms((uint32_t)atoi(a));
        else if (!strcmp(cmd, "press") || !strcmp(cmd, "release") || !strcmp(cmd, "tap") || !strcmp(cmd, "hold")) {
            int i = find_name(BTN_N, NB, a);
            if (i < 0) {
                printf("line %d: no button %s\n", lineno, a);
                return 2;
            }
            if (cmd[0] != 'r')
                held_btn |= 1u << i;
            if (cmd[0] == 't' || cmd[0] == 'h')
                run_ms(cmd[0] == 'h' ? 700 : 40);   /* (hold: PLAY's new picture) */
            if (cmd[0] != 'p')
                held_btn &= ~(1u << i);
            run_ms(cmd[0] == 't' || cmd[0] == 'h' ? 40 : 2);
        } else if (!strcmp(cmd, "key") || !strcmp(cmd, "tapkey")) {
            int k = key_of(a);
            if (cmd[0] == 't') {
                held_keys |= 1u << k;
                run_ms(60);
                held_keys &= ~(1u << k);
                run_ms(30);
            } else {
                if (!strcmp(b, "down"))
                    held_keys |= 1u << k;
                else
                    held_keys &= ~(1u << k);
                run_ms(2);
            }
        } else if (!strcmp(cmd, "strum")) {          /* strum A B [MS]: a finger across the white keys */
            int x = atoi(a), y = atoi(b), gap = c[0] ? atoi(c) : 25, s = y >= x ? 1 : -1;
            for (;; x += s) {
                held_keys |= 1u << WHITE_K[x & 15];
                run_ms((uint32_t)gap);
                held_keys &= ~(1u << WHITE_K[x & 15]);
                if (x == y)
                    break;
            }
            run_ms(2);
        } else if (!strcmp(cmd, "turn")) {
            int e = find_name(ENC_N, NE, a), n = atoi(b), s = n > 0 ? 1 : -1;
            uint32_t gap = c[0] ? (uint32_t)atoi(c) : 80u;
            if (e < 0) {
                printf("line %d: no encoder %s\n", lineno, a);
                return 2;
            }
            for (; n; n -= s) {
                enc_acc[e] += s;
                run_ms(gap);
            }
        } else if (!strcmp(cmd, "spin")) {
            int e = find_name(ENC_N, NE, a);
            if (e < 0) {
                printf("line %d: no encoder %s\n", lineno, a);
                return 2;
            }
            enc_acc[e] += atoi(b);
            accel_off = 1;
            run_ms(1);
            accel_off = 0;
        } else if (!strcmp(cmd, "master"))
            master = (uint32_t)atoi(a);
        else if (!strcmp(cmd, "midi") || !strcmp(cmd, "miditrs")) {
            uint32_t s = (uint32_t)strtoul(a, 0, 16), d1 = (uint32_t)strtoul(b, 0, 16), d2 = (uint32_t)strtoul(c, 0, 16);
            uint32_t cin = s >= 0xF0 ? 0x0F : s >> 4;
            min_trs[mi_w % MQ] = (uint8_t)(cmd[4] == 't');
            min_ts[mi_w % MQ] = now_ms;
            min_q[mi_w++ % MQ] = cin | s << 8 | d1 << 16 | d2 << 24;
        } else if (!strcmp(cmd, "midiclk")) {        /* midiclk N: N pulses of a MIDI clock */
            int n = atoi(a);
            min_last_ts = now_ms;
            while (n-- > 0)
                cd_clock(0);
        } else if (!strcmp(cmd, "wav")) {
            snprintf(out, sizeof out, "%s/%s", dir, a);
            wav_open(out);
        } else if (!strcmp(cmd, "wavstop"))
            wav_close();
        else if (host_extra_cmd(cmd, a, b, dir))
            ;
        else if (!strcmp(cmd, "autobaseline")) {
            auto_before = proj; auto_dirty_before = ui.dirty; auto_stopped_before = amb.stopped; auto_writes_before = jr.writes;
        }
        else if (!strcmp(cmd, "peakreset"))
            peak_out = 0.0f;
        else if (!strcmp(cmd, "shot")) {
            snprintf(out, sizeof out, "%s/%s", dir, a);
            lcd_flush_host();
            png_write(out);
        } else if (!strcmp(cmd, "leds")) {
            int i;
            printf("  leds: buttons");
            for (i = 0; i < NB; i++)
                if (lit_btn >> i & 1u)
                    printf(" %s", BTN_N[i]);
            printf(" | white ");
            for (i = 0; i < 16; i++)
                printf("%c", (lit_keys >> WHITE_K[i] & 1u) ? '#' : '.');
            printf(" black ");
            for (i = 0; i < 11; i++)
                printf("%c", (lit_keys >> BLACK_K[i] & 1u) ? '#' : '.');
            printf("\n");
        } else if (!strcmp(cmd, "expect"))
        {
            int bad = expect(a, b);
            if (bad)
                printf("  (line %d)\n", lineno);  /* (where the script failed) */
            fails += bad;
        }
        else if (!strcmp(cmd, "drawbench")) {    /* drawbench: the scene's draw, timed on the host (ms a frame, 200
                                                  * frames): for comparing, not the FM-1's own figure */
            struct timespec t0, t1;
            int n;
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (n = 0; n < 200; n++)
                amb.sc->draw();
            clock_gettime(CLOCK_MONOTONIC, &t1);
            printf("drawbench %s: %.3f ms a frame\n", amb.sc->name,
                   ((double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) * 1e-6) / 200.0);
        } else if (!strcmp(cmd, "load")) {          /* load N: the audio's time as the FM-1 would measure it, of 256 */
            fm_load_q8 = (uint16_t)atoi(a);
        } else if (!strcmp(cmd, "batt")) {          /* batt N: the battery's reading from now */
            host_batt = atoi(a);
        } else if (!strcmp(cmd, "keystep") || !strcmp(cmd, "scalestep")) {   /* keystep / scalestep D: the player's
                                                  * key or scale D steps (in a scene SELECT and ALGORITHM turn
                                                  * Activity and the Mood now: the tests' way to them) */
            if (cmd[0] == 'k')
                knob_set(P_HON, proj.par[P_HON] + atoi(a));
            else
                knob_set(P_SCALE, ((proj.par[P_SCALE] + atoi(a)) % SC_N + SC_N) % SC_N);   /* (round past either end) */
            cd.key_off = 0.0f;
            cd_scale_set(proj.par[P_SCALE]);
            cd.drone_wait = 60;
            run_ms(20);
        } else if (!strcmp(cmd, "dawns")) {         /* dawns N: N of the scene's dawns now (the key's slow drift, * a day is half an hour) */
            int n = atoi(a);
            while (n-- > 0)
                cd_dawn();
            run_ms(100);
        } else if (!strcmp(cmd, "dayat")) {         /* dayat F: the time of day now (0 dawn .. 0.25 noon .. 0.5 dusk; for
                                                  * looking at a time's picture) */
            if (amb.sc == &SCENE_BAMBOO)
                bb.day = (float)atof(a);
            else if (amb.sc == &SCENE_WILLOW)
                wo.day = (float)atof(a);
            else if (amb.sc == &SCENE_RAIN)
                rn.day = (float)atof(a);
            else if (amb.sc == &SCENE_AURORA)
                au.day = (float)atof(a);
            else if (amb.sc == &SCENE_SNOW)
                sn.day = (float)atof(a);
            else
                sea.day = (float)atof(a);
            run_ms(100);
        } else if (!strcmp(cmd, "age")) {           /* age S: the scene's clocks S s on at once (as if it had played
                                                  * that long: a day, a fortnight) */
            uint32_t s = (uint32_t)atol(a);
            sc_clock_t *c = amb.sc == &SCENE_BAMBOO ? &bb.clk : amb.sc == &SCENE_WILLOW ? &wo.clk : amb.sc == &SCENE_RAIN ? &rn.clk : amb.sc == &SCENE_AURORA ? &au.clk : amb.sc == &SCENE_SNOW ? &sn.clk : &sea.clk;
            c->s = (c->s + s) % SC_FOLD;
            if (amb.sc == &SCENE_AURORA)
                au.wclk.s = (au.wclk.s + s) % SC_FOLD;
            run_ms(100);
        } else if (!strcmp(cmd, "snowcutreset"))
            snow_cut = 0;
        else if (!strcmp(cmd, "blotsreset"))    /* blotsreset: blotsmax from 0 again */
            blots_max = 0;
        else if (!strcmp(cmd, "demoms"))
            amb_demo_ms = (uint32_t)atoi(a);
        else if (!strcmp(cmd, "framems"))
            host_frame_ms = (uint32_t)atoi(a);
        else if (!strcmp(cmd, "midireset"))     /* midireset: count the note-ons sent (midionN) from 0 again */
        {
            memset(midi_on_ch, 0, sizeof midi_on_ch);
            memset(midi_maxlen, 0, sizeof midi_maxlen);
            midi_dup = 0;
        } else if (!strcmp(cmd, "moutset")) {     /* moutset S,L,M,C: MIDI Out set at once (Send, Line, Max Len,
                                                  * Channel - 1), as the menu leaves it (the old scripts' Multi: 9,0,5,0) */
            int v[4] = {2, 0, 2, 0};
            sscanf(a, "%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3]);
            proj.mout[0] = (uint8_t)v[0], proj.mout[1] = (uint8_t)v[1], proj.mout[2] = (uint8_t)v[2], proj.mout[3] = (uint8_t)v[3];
            knob_set(P_MIDI_OUT, v[0] != AMB_MS_OFF);
            amb_midi_map();
        } else if (!strcmp(cmd, "autoplay"))      /* autoplay 0|1: the next boot (reboot) stopped as the FM-1, or playing */
            host_autoplay = atoi(a);
        else if (!strcmp(cmd, "oldsound"))       /* oldsound N: scene slot N's knobs as if saved before its sounds
                                                  * changed (proj.sound[N] = 0): the next save and boot renew them */
            proj.sound[atoi(a) % PROJ_NSLOT] = 0;
        else if (!strcmp(cmd, "flashfail"))      /* flashfail N: see flash_fail (0 the flash works again) */
            flash_fail = atoi(a);
        else if (!strcmp(cmd, "jrreadfail")) {   /* fail reads covering this byte; count flash changes from here */
            jr_fail_byte = atoi(a);
            jr_erases = jr_progs = 0;
        }
        else if (!strcmp(cmd, "jrtear"))         /* jrtear N: a power cut on the Nth journal program from now */
            jr_tear = atoi(a) - 1;
        else if (!strcmp(cmd, "jrold")) {        /* jrold N: the journal erased, then the project as the firmware before
                                                  * kept it (a 512-byte "KbJ1" record: the format 5 project up to the
                                                  * effects) in that size's slot N (0..63): the next boot reads it */
            uint8_t b[JR_OLD_SLOT], v5[sizeof(project_t)];
            jr_hdr_t h;
            uint32_t len = (uint32_t)offsetof(project_v5_t, fxok);
            host_v5(v5);
            memset(jr_flash, 0xFF, sizeof jr_flash);
            memset(b, 0xFF, sizeof b);
            memcpy(b, v5, len);
            h.magic = JR_OLD_MAGIC;
            h.seq = 1;
            h.len = len;
            h.crc = jr_crc(b, len);
            memcpy(b + JR_OLD_SLOT - 16u, &h, sizeof h);
            memcpy(jr_flash + (uint32_t)(atoi(a) & 63) * JR_OLD_SLOT, b, sizeof b);
        }
        else if (!strcmp(cmd, "jrlen")) {        /* jrlen N: the journal erased, then the format 5 project's first N
                                                  * bytes as a build with a shorter project kept it (a 1024-byte "KbJ2"
                                                  * record, slot 0; poke5 changed its bytes) */
            uint8_t b[JR_V2_SLOT];
            jr_hdr_t h;
            uint32_t len = (uint32_t)atoi(a);
            len = len < 8u ? 8u : len > sizeof(project_v5_t) ? (uint32_t)sizeof(project_v5_t) : len;
            memset(jr_flash, 0xFF, sizeof jr_flash);
            memset(b, 0xFF, sizeof b);
            if (!host_v5_ok)
                host_v5(host_v5_img);
            memcpy(b, host_v5_img, len);
            h.magic = JR_V2_MAGIC;
            h.seq = 1;
            h.len = len;
            h.crc = jr_crc(b, len);
            memcpy(b + JR_V2_SLOT - 16u, &h, sizeof h);
            memcpy(jr_flash, b, sizeof b);
            host_v5_ok = 0;
        } else if (!strcmp(cmd, "poke"))          /* poke OFF V: the project's byte OFF set to V (-128..255) */
            ((uint8_t *)&proj)[(uint32_t)atoi(a) % sizeof proj] = (uint8_t)atoi(b);
        else if (!strcmp(cmd, "poke5")) {         /* poke5 OFF V: as poke, in the format 5 project jrlen keeps next
                                                  * (the project as it is, then each poke5 over it) */
            if (!host_v5_ok)
                host_v5(host_v5_img);
            host_v5_ok = 1;
            host_v5_img[(uint32_t)atoi(a) % sizeof(project_v5_t)] = (uint8_t)atoi(b);
        }
        else if (!strcmp(cmd, "reboot")) {
            memset(&proj, 0, sizeof proj);
            boot();
        } else if (!strcmp(cmd, "r8stray")) {      /* r8stray: two stray writes, one past the frame buffer's end and one
                                                  * before the background's start (tests/guardproof.zen: the guard
                                                  * bytes must catch them, or they check nothing) */
            r8_fb.px[R8_W * R8_H] = 0;
            r8_bg.px[-1] = 0;
        } else if (!strcmp(cmd, "echo"))
            printf("%s", line + 5);
        else {
            printf("line %d: unknown command %s\n", lineno, cmd);
            return 2;
        }
    }
    wav_close();
    if (midi_log)
        fclose(midi_log);
    fails += expect("r8guard", "0");              /* (no script ends with a write past a scene buffer) */
    printf("host: %u ms simulated, %u blits, render %.1f%% of real time (host CPU)%s\n", now_ms, blits,
           render_budget_ns_total > 0 ? 100.0 * render_ns_total / render_budget_ns_total : 0.0,
           fails ? ", EXPECTATIONS FAILED" : "");
    return fails ? 1 : 0;
}
#endif /* OM_WEB */
