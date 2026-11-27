/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* sc_clock.h: a scene's clock over 30 days of frames (16..50 ms, as the scenes' steps get them). Every step moves it
 * on by its dt (within the float's grain near the fold), it stays inside the fold, it keeps the time; and a float
 * summed alone, the way the scenes kept time before, stalls in the same days (or this tests nothing). */
#include <stdio.h>
#include "../../firmware/src/app/sc_clock.h"

int main(void)
{
    static const uint32_t DT_MS[7] = {16, 17, 23, 28, 35, 41, 50};
    sc_clock_t c = {0, 0.0f};
    uint64_t ms = 0;
    float was = 0.0f, naive = 0.0f, worst = 0.0f, off;
    uint32_t i, stalls = 0, bad = 0;
    for (i = 0; ms < 30ull * 86400000ull; i++) {
        uint32_t dt_ms = DT_MS[i % 7u];
        float dt = (float)dt_ms * 0.001f, now = sc_clock(&c, dt), step = now - was, err;
        if (step < 0.0f)                                 /* (past the fold) */
            step += (float)SC_FOLD;
        err = step - dt;
        if (err < 0.0f)
            err = -err;
        if (err > worst)
            worst = err;
        if (now < 0.0f || now > (float)SC_FOLD || err > 0.008f)   /* (79199.99.. rounds to the fold itself: the same time) */
            bad++;
        if (naive + dt == naive)
            stalls++;
        naive += dt;
        was = now;
        ms += dt_ms;
    }
    off = was - (float)(uint32_t)(ms % (SC_FOLD * 1000ull)) * 0.001f;
    if (off < 0.0f)
        off = -off;
    printf("  %u steps, 30 days: worst step %.4f s off its dt, %.3f s off the time at the end; a float alone stalled "
           "%u times\n", i, (double)worst, (double)off, stalls);
    if (bad || off > 1.0f || !stalls) {
        printf("  FAIL (%u bad steps)\n", bad);
        return 1;
    }
    return 0;
}
