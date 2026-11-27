/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Uendeligh */
/* A scene's clock that keeps going for weeks. A float summed alone stalls as the seconds outgrow its 24 bits (rough
 * after days, frozen near 12 days); here the whole seconds and the fraction are kept apart and the time is read back
 * folded every SC_FOLD seconds. 79200 s (22 h) is a common period of the scenes' steady waves (0.19, 0.21, 0.23 and
 * 0.03 turns a second; one in 9, 11, 330, 480 s), so those run on unbroken; what drifts with noise jumps once a fold.
 * Included by scene.h, and alone by tests/host/sc_clock_test.c. */
#pragma once
#include <stdint.h>

#define SC_FOLD 79200u
typedef struct {
    uint32_t s;                            /* whole seconds, 0 .. SC_FOLD - 1 */
    float f;                               /* and the fraction, 0 .. 1 */
} sc_clock_t;

/* dt seconds on (>= 0); the time now, 0 .. SC_FOLD s (the float near 79200 within 4 ms, never summed) */
static float sc_clock(sc_clock_t *c, float dt)
{
    c->f += dt;
    if (c->f >= 1.0f) {
        uint32_t w = (uint32_t)c->f;
        c->f -= (float)w;
        c->s = (c->s + w) % SC_FOLD;
    }
    return (float)c->s + c->f;
}
