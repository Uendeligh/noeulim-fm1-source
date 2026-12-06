/* SPDX-License-Identifier: GPL-3.0-only */
/* Portions Copyright (C) 2026 Uendeligh */
/* ZEN-1's scene renderer: an 8-bit indexed framebuffer, a 256-color palette, and a blitter that turns it
 * into RGB565 strips on the way to the screen. Included by ui.c (after gfx.c), on the device and on the host.
 *
 *   surfaces   r8_fb (what is drawn each frame) and r8_bg (the background, drawn once and copied in at the start of
 *              a frame), both in pool RAM, 240 x R8_H (the 140 rows the screen shows of the scene).
 *   palette    r8_base[] (RGB888, what the scene sets) -> r8_pal[] (RGB565, byte-swapped as the panel takes it),
 *              through a tint (r8_pal_commit): dawn, dusk and night are a palette, not a redraw.
 *   blit       NOEULIM: the screen in three, the status bar (rows 0..23), the scene (24..163: its 140 rows, row 0 at
 *              screen row 24) and the knobs' card (164..239), sent as the strips of R8_STRIPS through the two halves of
 *              gfx.c's canvas, ping-pong: one strip is made while the DMA sends the other. A scene strip is converted
 *              through the palette; a UI strip (the bar's, the card's; every strip while r8_ui_only) is filled with
 *              r8_ui_bg. Then an overlay callback draws the UI on it in RGB565 with gfx.c's own text and shapes, in
 *              screen coordinates: on a UI strip always, on a scene strip only where over() says (the HUD).
 *
 * The hot loops take plain buffer pointers, so they can move to an -O2 unit if the device needs it. */

#define R8_W 240
#define R8_H 140                            /* the scene's buffer: all of its rows are on the screen */
#define R8_SCR_H 240                        /* the screen */
#define R8_VIEW_Y 24                        /* the scene on the screen: rows 24 .. 163 */
#define R8_VIEW_H R8_H
#define R8_NSTRIP 8
#define R8_STRIP 40                         /* the tallest strip: 2 x 240 x 40 and the two slots fit gfx.c's 240 x 144 */
/* the strips (screen row, rows): the bar, the scene's five, the card's two. Every one a whole number of bands
 * (R8_BAND), R8_STRIP at most */
static const uint8_t R8_STRIPS[R8_NSTRIP][2] = {{0, 24},   {24, 28},  {52, 28},  {80, 28},
                                                {108, 28}, {136, 28}, {164, 40}, {204, 36}};
static uint8_t r8_ui_only;                  /* 1: every strip a UI strip (the track mode, the calibration screen) */
static uint16_t r8_ui_bg;                   /* a UI strip's paper (RGB565; ui.c sets it each frame) */

typedef struct {
    uint8_t *px;
    int32_t w, h;                           /* 240 x R8_H */
} surf_t;

#if defined(OM_HOST) && !defined(OM_WEB)
/* the host's check against a write past a buffer (the FM-1 has none: it would land in the pool's other data): each
 * buffer has R8_GUARD bytes on both sides, 0xA5 until a stray write (or a scene that reads them: the picture shows
 * it). The simulator arms them at start and looks when a script ends (expect r8guard: now); R8_GUARD is more than
 * the 100 rows the buffers once had below the picture */
#define R8_GUARD (R8_W * 100)
static struct { uint8_t lo[R8_GUARD], px[R8_W * R8_H], hi[R8_GUARD]; } r8_fb_m __attribute__((aligned(16))),
    r8_bg_m __attribute__((aligned(16)));   /* (px read a word at a time: aligned as the device's arrays are) */
#define r8_fb_px (r8_fb_m.px)
#define r8_bg_px (r8_bg_m.px)
static void r8_guard_arm(void)
{
    memset(r8_fb_m.lo, 0xA5, R8_GUARD);
    memset(r8_fb_m.hi, 0xA5, R8_GUARD);
    memset(r8_bg_m.lo, 0xA5, R8_GUARD);
    memset(r8_bg_m.hi, 0xA5, R8_GUARD);
}
static int r8_guard_bad(void)               /* guard bytes changed, of the four */
{
    const uint8_t *g[4] = {r8_fb_m.lo, r8_fb_m.hi, r8_bg_m.lo, r8_bg_m.hi};
    int i, k, bad = 0;
    for (i = 0; i < 4; i++)
        for (k = 0; k < R8_GUARD; k++)
            bad += g[i][k] != 0xA5;
    return bad;
}
#else
static uint8_t r8_fb_px[R8_W * R8_H] OM_POOL;
static uint8_t r8_bg_px[R8_W * R8_H] OM_POOL;
#endif
static surf_t r8_fb = {r8_fb_px, R8_W, R8_H}, r8_bg = {r8_bg_px, R8_W, R8_H};
static uint32_t r8_base[256];               /* 0xRRGGBB */
static uint16_t r8_pal[4][256];             /* RGB565, byte-swapped; four of each: the color between two of
                                             * the panel's steps, each a quarter step on, shown in a 2 x 2 ordered
                                             * pattern (a pixel's x and y, odd or even), so a color that changes slowly
                                             * changes a quarter of its pixels at a time, evenly spread, not all at once
                                             * ("pops" in Hotaru's dark sky). (A 4 x 4 one, 8 KB, left the
                                             * pool too little room; with colors made in whole 8-bit levels, a green
                                             * level is a quarter step either way) */
static int32_t r8_fade = 256;               /* the whole palette's brightness, 0..256 (a fade through dark) */

static uint8_t r8_full = 1;                 /* everything to the screen at the next blit (r8_blit) */

/* ------------------------------------------------------------- palette --- */
static void r8_pal_set(int i, uint32_t rgb) { r8_base[i & 255] = rgb; }

/* two colors (0xRRGGBB), t 0..1 */
static uint32_t r8_mix(uint32_t a, uint32_t b, float t)
{
    uint32_t c = 0;
    int sh;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    for (sh = 0; sh < 24; sh += 8) {
        float x = (float)((a >> sh) & 255u), y = (float)((b >> sh) & 255u);
        c |= (uint32_t)(x + (y - x) * t + 0.5f) << sh;
    }
    return c;
}

/* n entries from i0, a -> b (both 0xRRGGBB) */
static void r8_pal_ramp(int i0, int n, uint32_t a, uint32_t b)
{
    int k;
    for (k = 0; k < n; k++) {
        int t = n > 1 ? k * 256 / (n - 1) : 0;
        uint32_t r = (((a >> 16) & 255u) * (uint32_t)(256 - t) + ((b >> 16) & 255u) * (uint32_t)t) >> 8,
                 g = (((a >> 8) & 255u) * (uint32_t)(256 - t) + ((b >> 8) & 255u) * (uint32_t)t) >> 8,
                 bl = ((a & 255u) * (uint32_t)(256 - t) + (b & 255u) * (uint32_t)t) >> 8;
        r8_base[(i0 + k) & 255] = r << 16 | g << 8 | bl;
    }
}

/* the FM-1's panel shows its darkest colors lighter than they are (Hotaru's night field
 * "washed out"). A scene may ask for them pressed down: r8_dark(pct) bends each channel v -> v * (v/255)^(pct/100),
 * which leaves white alone and darkens the darks the most. 0: off */
/* 4 x 4 ordered dither thresholds, 0..15, row by row (the palette's patterns, r8_dith) */
static const uint8_t R8_BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static uint8_t r8_dark_lut[256], r8_dark_pct;
static void r8_dark_set(int pct)
{
    int v;
    pct = pct < 0 ? 0 : pct > 200 ? 200 : pct;
    if (pct == r8_dark_pct && r8_dark_lut[255])
        return;
    r8_dark_pct = (uint8_t)pct;
    for (v = 0; v < 256; v++) {
        float u = (float)v * (1.0f / 255.0f);
        r8_dark_lut[v] = (uint8_t)((float)v * fm_exp2f((float)pct * 0.01f * fm_log2f(u > 1e-4f ? u : 1e-4f)) + 0.5f);
    }
}
/* a scene's curve. The calibration photo (the FM-1): the panel has almost no gamma: gray 96 looked
 * near white, 16..40 plain mid grays; a color wants roughly squaring (~100) to look as meant. Sakura was drawn on
 * the panel as it is (0) */
static void r8_dark(int pct) { r8_dark_set(pct); }

/* the palette the screen gets: each color multiplied by `mul` (0xRRGGBB, 255 = unchanged: night is a dark blue),
 * then mixed toward `wash` by amt/256 (a haze, a sunset glow), then the dark curve (r8_dark) */
static void r8_pal_commit_range_ex(int i0, int n, uint32_t mul, uint32_t wash, int amt, int darken);
static void r8_pal_commit_range(int i0, int n, uint32_t mul, uint32_t wash, int amt);
/* a color (0..255 each) as the panel's step of pattern q shows it (r8_pal[q]: the 2 x 2 pattern, a pixel's x odd
 * or even x 2 + its row's; in eighths of a red or blue step, quarters of a green one) */
static uint16_t r8_565(uint32_t r, uint32_t g, uint32_t b, int q)
{
    static const uint8_t D[4] = {1, 5, 7, 3};
    uint32_t d = D[q & 3], r5 = (r + d) >> 3, g6 = (2u * g + d) >> 3, b5 = (b + d) >> 3;
    r5 = r5 > 31u ? 31u : r5;
    g6 = g6 > 63u ? 63u : g6;
    b5 = b5 > 31u ? 31u : b5;
    return (uint16_t)(r5 << 11 | g6 << 5 | b5);
}
static void r8_pal_commit(uint32_t mul, uint32_t wash, int amt) { r8_pal_commit_range(0, 256, mul, wash, amt); }
/* a range of the palette committed on its own terms (what glows at night is not darkened with the rest) */
static void r8_pal_commit_range(int i0, int n, uint32_t mul, uint32_t wash, int amt)
{
    r8_pal_commit_range_ex(i0, n, mul, wash, amt, 1);
}
static void r8_pal_commit_range_ex(int i0, int n, uint32_t mul, uint32_t wash, int amt, int darken)
{
    int i;
    uint32_t mr = (mul >> 16) & 255u, mg = (mul >> 8) & 255u, mb = mul & 255u;
    uint32_t wr = (wash >> 16) & 255u, wg = (wash >> 8) & 255u, wb = wash & 255u, a = (uint32_t)(amt < 0 ? 0 : amt > 256 ? 256 : amt);
    uint32_t f = (uint32_t)r8_fade;
    for (i = i0; i < i0 + n && i < 256; i++) {
        uint32_t c = r8_base[i];
        uint32_t r = ((c >> 16) & 255u) * mr / 255u, g = ((c >> 8) & 255u) * mg / 255u, b = (c & 255u) * mb / 255u;
        r = ((r * (256u - a) + wr * a) >> 8) * f >> 8;
        g = ((g * (256u - a) + wg * a) >> 8) * f >> 8;
        b = ((b * (256u - a) + wb * a) >> 8) * f >> 8;
        if (darken && r8_dark_pct) {
            r = r8_dark_lut[r > 255u ? 255u : r];
            g = r8_dark_lut[g > 255u ? 255u : g];
            b = r8_dark_lut[b > 255u ? 255u : b];
        }
        {
            int q;
            for (q = 0; q < 4; q++)
                r8_pal[q][i] = swap16(r8_565(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b, q));
        }
    }
}

/* ---------------------------------------------------------- primitives --- */
/* 4 x 4 ordered dither: a pixel at (x, y) shows the upper color when t (0..16) is above its threshold */
static inline int r8_dith(int32_t x, int32_t y, int t) { return t > R8_BAYER[(y & 3) * 4 + (x & 3)]; }

static void r8_copy(surf_t *dst, const surf_t *src)
{
    uint32_t n = (uint32_t)(dst->w * dst->h), i;
    const uint32_t *s = (const uint32_t *)src->px;
    uint32_t *d = (uint32_t *)dst->px;
    for (i = 0; i < n / 4u; i++)
        d[i] = s[i];
}

static inline void r8_pset(surf_t *s, int32_t x, int32_t y, uint8_t c)
{
    if ((uint32_t)x < (uint32_t)s->w && (uint32_t)y < (uint32_t)s->h)
        s->px[y * s->w + x] = c;
}

/* ---------------------------------------------------------------- blit --- */
/* only what changed goes to the screen (after Melodee's gfx.c "diff", GPL-3.0-only): the SPI was ~20 ms a
 * frame, the whole screen, more than any scene's drawing. Every 8 x 4 block is hashed (32 bits) against what was last
 * sent there; runs of dirty bands x runs of dirty blocks across them are the rectangles sent. A full-width one goes
 * straight from the strip; a narrower one through one of two slots in the canvas past the strips.
 *
 * only what changed is converted, too (photos: B 13-17 ms with a third sent; the palette's lookup
 * of every pixel and the hashing of every block were most of it). While the palette is as it was, a scene strip's
 * blocks are hashed in the frame's own 8-bit pixels (r8_sumf), and only the bands to be sent are converted. A strip
 * whose colors can't be known from its pixels alone, is made and hashes its colors whole (r8_sum), as before: a UI
 * strip always; a scene strip when the palette changed (the day, a fade), when the UI is drawn over it (the HUD), or
 * was the frame before (a UI strip then: the track mode). Each table is kept true of what the screen shows, whichever
 * way a strip went.
 *
 * And the buffers (black bands seen on the FM-1): a transfer goes on while the next strip is made, so before any
 * buffer is written (a half, a slot) the transfer reading it, if any, is waited for (r8_fly). Counting on the
 * halves taking turns is not enough: a strip with nothing to send breaks it.
 *
 * Everything goes whole when asked (r8_full: a scene's start, back from the instrument), and one 4-row band a frame in
 * turn regardless, so a change a hash missed is put right within 60 frames (~1.5 s) */
#define R8_BAND 4
#define R8_BLK 8
#define R8_NBAND (R8_SCR_H / R8_BAND)
#define R8_NBLK (R8_W / R8_BLK)
#define R8_SBAND (R8_STRIP / R8_BAND)
#define R8_NRUN 12                          /* runs of blocks sent a band at most (more: the last one reaches on) */
#define R8_SLOT 2880                        /* px a slot: 2 of them in cv_px past the two halves (240 x 24 there) */
static uint32_t r8_sum[R8_NBAND * R8_NBLK] OM_POOL;    /* the colors sent, by block (the screen's) */
static uint32_t r8_sumf[R8_NBAND * R8_NBLK] OM_POOL;   /* the 8-bit pixels they came from (the palette unchanged) */
static uint8_t r8_roll, r8_slot, r8_ovl;    /* (r8_ovl: the strips the UI was on, the frame before: a bit each) */
static int8_t r8_fly = -1;                  /* the buffer a transfer may still be reading: 0, 1 a half, 2, 3 a slot */
static uint32_t r8_palsum;
static uint32_t r8_sent;                    /* pixels sent, the last frame (the HUD's share) */
#ifdef OM_HOST
static uint32_t r8_stale;                   /* strips whose screen differed from what was drawn (the host's tests) */
#endif

static void r8_mine(int id)                 /* about to write buffer id: the transfer reading it done first */
{
    if (r8_fly == id) {
        lcd_sync();
        r8_fly = -1;
    }
}

static uint32_t r8_mix32(uint32_t h, uint32_t v)
{
    h = (h ^ v) * 2654435761u;
    h ^= h >> 15;                           /* (high bits back down: a multiply alone only carries them up, and the same
                                             * small change in several pixels could cancel) */
    h *= 2246822519u;                       /* (NOEULIM: and mixed once more. One round still let a palette's drift of
                                             * a step in a few pixels' lowest green cancel out: a block went unsent,
                                             * the host's stale check caught it in the Snowfield's ink) */
    return h ^ (h >> 13);
}
static uint32_t r8_hash(const uint16_t *p)  /* an 8 x 4 block of a strip's colors */
{
    const uint32_t *q = (const uint32_t *)p;
    uint32_t h = 2166136261u, r, i;
    for (r = 0; r < R8_BAND; r++, q += R8_W / 2)
        for (i = 0; i < R8_BLK / 2; i++)
            h = r8_mix32(h, q[i]);
    return h;
}
/* an 8 x 4 block of the frame's own pixels, from its row fy */
static uint32_t r8_hashf(int32_t sx, int32_t fy)
{
    uint32_t h = 2166136261u;
    const uint8_t *p = r8_fb.px + fy * R8_W + sx;
    int32_t r;
    for (r = 0; r < R8_BAND; r++, p += R8_W) {
        const uint32_t *q = (const uint32_t *)p;
        h = r8_mix32(r8_mix32(h, q[0]), q[1]);
    }
    return h;
}

/* rows [r0, r1) of the frame from its row fy, through the palette, into a strip's half (dst) */
static void r8_convert_rows(uint16_t *dst, int32_t fy, int32_t r0, int32_t r1)
{
    int32_t r, x;
    for (r = r0; r < r1; r++) {
        uint16_t *d = dst + r * R8_W;
        const uint16_t *pe = r8_pal[(fy + r) & 1], *po = r8_pal[2 + ((fy + r) & 1)];   /* (this row's two of the four,
                                                       * x even, odd: the pattern turned a quarter from the scenes' own
                                                       * dithers, r8_dith, so the two don't line up into stripes) */
        const uint8_t *p = r8_fb.px + (fy + r) * R8_W;
        for (x = 0; x < R8_W; x += 2) {
            d[x] = pe[p[x]];
            d[x + 1] = po[p[x + 1]];
        }
    }
}

static void r8_send(const uint16_t *strip, int32_t sy, int32_t x, int32_t y, int32_t w, int32_t h, int half)
{
    const uint16_t *src = strip + (y - sy) * R8_W + x;
    int32_t r, i, rows;
    r8_sent += (uint32_t)(w * h);
    if (w == R8_W) {
        lcd_blit(0, (uint32_t)y, R8_W, (uint32_t)h, src);
        r8_fly = (int8_t)half;
        return;
    }
    rows = R8_SLOT / w;
    while (h > 0) {
        int32_t n = h < rows ? h : rows;
        uint16_t *slot = cv_px + 2 * R8_STRIP * R8_W + r8_slot * R8_SLOT;
        r8_mine(2 + r8_slot);
        for (r = 0; r < n; r++)
            for (i = 0; i < w; i++)
                slot[r * w + i] = src[r * R8_W + i];
        lcd_blit((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)n, slot);
        r8_fly = (int8_t)(2 + r8_slot);
        r8_slot ^= 1u;
        src += n * R8_W;
        y += n;
        h -= n;
    }
}

/* the frame to the screen. overlay(sy, h) draws the UI on a strip with gfx.c's cv_* calls, in screen coordinates
 * (clipped to the strip): on every UI strip, and on a scene strip where over(sy, h) says it draws now. Returns with
 * the last transfer still running (r8_fly; lcd_sync waits for it) */
static void r8_blit(void (*overlay)(int32_t sy, int32_t h), int (*over)(int32_t sy, int32_t h))
{
    int32_t k;
    uint32_t ps = 2166136261u, i, ovl = 0;
    int palnew;
    for (i = 0; i < 512; i++)                       /* the palette as it is now (it changes with the day, the fades) */
        ps = r8_mix32(ps, ((const uint32_t *)r8_pal)[i]);
    palnew = ps != r8_palsum;
    r8_palsum = ps;
    r8_sent = 0;
    for (k = 0; k < R8_NSTRIP; k++) {
        int32_t sy = R8_STRIPS[k][0], sh = R8_STRIPS[k][1], nb = sh / R8_BAND, fy = sy - R8_VIEW_Y,
                hb = (k & 1) * R8_STRIP, b, b0, c;
        uint16_t *half = cv_px + hb * R8_W;
        uint32_t mask[R8_SBAND], conv = 0;      /* (conv: the bands converted, a bit each) */
        int scene = !r8_ui_only && sy >= R8_VIEW_Y && sy < R8_VIEW_Y + R8_VIEW_H, whole = r8_full,
            roll = (int32_t)(r8_roll % R8_NBAND) - sy / R8_BAND, ui = !scene || (over && over(sy, sh)),
            slow = whole || palnew || ui || (r8_ovl >> k & 1u);   /* (its colors hashed whole: the older way) */
        if (ui)
            ovl |= 1u << k;
        r8_mine((int)(k & 1));                /* (the half: free of the transfer still reading it) */
        if (slow) {
            if (scene)
                r8_convert_rows(half, fy, 0, sh);
            else {
                uint16_t bg = swap16(r8_ui_bg);
                for (i = 0; i < (uint32_t)(sh * R8_W); i++)
                    half[i] = bg;
            }
            conv = (1u << nb) - 1u;
            cv_w = R8_W;                     /* gfx.c's canvas, set to this strip (cv_begin would clear it) */
            cv_h = 2 * R8_STRIP;
            cv_oy = hb - sy;
            cv_y0 = hb;
            cv_y1 = hb + sh;
            if (overlay && ui)
                overlay(sy, sh);
        }
        for (b = 0; b < nb; b++) {           /* the blocks changed since they were last sent */
            uint32_t *sum = r8_sum + (sy / R8_BAND + b) * R8_NBLK, *sumf = r8_sumf + (sy / R8_BAND + b) * R8_NBLK;
            mask[b] = 0;
            for (c = 0; c < R8_NBLK; c++) {
                uint32_t hf = scene ? r8_hashf(c * R8_BLK, fy + b * R8_BAND) : 0u;
                if (slow) {
                    uint32_t h = r8_hash(half + b * R8_BAND * R8_W + c * R8_BLK);
                    if (h != sum[c] || whole || b == roll) {
                        sum[c] = h;
                        mask[b] |= 1u << c;
                    }
                } else if (hf != sumf[c] || b == roll) {
                    mask[b] |= 1u << c;
                }
                sumf[c] = hf;
            }
        }
        if (whole) {
            r8_sent += (uint32_t)(R8_W * sh);
            lcd_blit(0, (uint32_t)sy, R8_W, (uint32_t)sh, half);
            r8_fly = (int8_t)(k & 1);
            continue;
        }
        for (b = 0; b < nb;) {                /* runs of dirty bands: joined only where they changed in the same
                                               * blocks (a clean band between joined, and every band's blocks
                                               * sent across all of them, made scattered rain on Hotaru ~60 % of the
                                               * screen a frame, when ~8 % had changed) */
            uint32_t cols = 0;
            int32_t b1, run, c0[R8_NRUN], c1[R8_NRUN], n = 0;
            if (!mask[b]) {
                b++;
                continue;
            }
            b0 = b;
            b1 = b;
            while (b + 1 < nb && mask[b + 1] == mask[b0]) {
                b++;
                b1 = b;
            }
            for (run = b0; run <= b1; run++)
                cols |= mask[run];
            if (!slow) {                      /* (the run's rows, converted now: only what is sent) */
                r8_convert_rows(half, fy, b0 * R8_BAND, (b1 + 1) * R8_BAND);
                for (run = b0; run <= b1; run++) {
                    uint32_t *sum = r8_sum + (sy / R8_BAND + run) * R8_NBLK;
                    conv |= 1u << run;
                    for (c = 0; c < R8_NBLK; c++)   /* (the colors sent: their hashes true for the next slow strip) */
                        sum[c] = r8_hash(half + run * R8_BAND * R8_W + c * R8_BLK);
                }
            }
            for (c = 0; c < R8_NBLK;) {          /* its runs of dirty blocks (one clean between joined, where
                                                  * sending it costs about what another send's setting up does),
                                                  * R8_NRUN at most */
                int32_t e;
                if (!(cols >> c & 1u)) {
                    c++;
                    continue;
                }
                e = c;
                while (e + 1 < R8_NBLK && ((cols >> (e + 1) & 1u) || (e + 2 < R8_NBLK && (cols >> (e + 2) & 1u))))
                    e++;
                while (!(cols >> e & 1u))
                    e--;
                if (n == R8_NRUN) {
                    c1[R8_NRUN - 1] = e;         /* (more: the last run reaches to here) */
                } else {
                    c0[n] = c;
                    c1[n] = e;
                    n++;
                }
                c = e + 1;
            }
            for (run = 0; run < n; run++)
                r8_send(half, sy, c0[run] * R8_BLK, sy + b0 * R8_BAND, (c1[run] - c0[run] + 1) * R8_BLK,
                        (b1 - b0 + 1) * R8_BAND, (int)(k & 1));
            b = b1 + 1;
        }
#ifdef OM_HOST
        {   /* the host's check: the screen as sent (once it has arrived) is the frame as drawn, every band (expect
             * stale); what wasn't converted this frame is compared as it would have been */
            static uint16_t want[R8_W * R8_STRIP];
            int32_t j;
            memcpy(want, half, (size_t)(R8_W * sh) * sizeof want[0]);
            for (b = 0; b < nb; b++)
                if (!(conv >> b & 1u))
                    r8_convert_rows(want, fy, b * R8_BAND, (b + 1) * R8_BAND);
            for (j = 0; j < R8_W * sh; j++)
                if (lcd_view_host((uint32_t)(sy * R8_W + j)) != want[j]) {
                    r8_stale++;
                    break;
                }
        }
#endif
    }
    r8_ovl = (uint8_t)ovl;
    r8_full = 0;
    r8_roll++;
}
