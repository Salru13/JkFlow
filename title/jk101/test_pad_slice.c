/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright 2026 XxXJoker13XxX and contributors
 *
 * Host test for pw_pad_slice.h (JkFlow 1.01 input delay): the title reads the
 * pad between 4 ms sleep slices for XInput; button edges seen there must reach
 * the tick's normal edge consumers exactly once.
 *   cc -std=gnu11 -I<tree>/prospero/src -I<here> test_pad_slice.c <tree>/prospero/src/pw_pad.c
 */
#include "pw_pad.h"
#include "pw_pad_slice.h"
#include <stdio.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static const PwPadKeyMap map[] = { { 1u, 0x41, 0, 0, "a" } };
enum { CROSS = 0x4000u, CIRCLE = 0x2000u };

static void batch(PwPad *p, uint32_t buttons) { PwPadSample s = { buttons, 0, 1, 1, 0 }; pw_pad_track(p, &s, 1); }

int main(void)
{
    PwPad pad; PwPadSliceAcc acc = { 0 };

    /* Press seen only in a slice; the tick's own read has no new batch. */
    pw_pad_init(&pad, map, 1);
    batch(&pad, CROSS); pw_pad_slice_note(&acc, &pad);
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == CROSS && pad.released_edges == 0);

    /* Next tick, still no new batch: the stale edge must not come back. */
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == 0 && pad.released_edges == 0);

    /* A slice read with no new batch adds nothing either. */
    pw_pad_slice_note(&acc, &pad); pw_pad_slice_note(&acc, &pad);
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == 0 && pad.released_edges == 0);

    /* Tap inside the slices: both edges, button up, as one batch would give. */
    batch(&pad, 0); pw_pad_slice_note(&acc, &pad);          /* release Cross */
    batch(&pad, CIRCLE); pw_pad_slice_note(&acc, &pad);     /* press Circle  */
    batch(&pad, 0); pw_pad_slice_note(&acc, &pad);          /* release Circle */
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == CIRCLE);
    CHECK(pad.released_edges == (CROSS | CIRCLE));
    CHECK(pad.previous_buttons == 0);

    /* Slice edges and the tick's own fresh batch combine. */
    batch(&pad, CROSS); pw_pad_slice_note(&acc, &pad);
    batch(&pad, CROSS | CIRCLE);                            /* the tick's read */
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == (CROSS | CIRCLE) && pad.released_edges == 0);
    CHECK(acc.pressed == 0 && acc.released == 0);

    /* The tick's fresh batch alone behaves as before (no slices ran). */
    batch(&pad, CROSS);
    pw_pad_slice_merge(&acc, &pad);
    CHECK(pad.pressed_edges == 0 && pad.released_edges == CIRCLE);

    printf(fails ? "test_pad_slice: %d FAILED\n" : "test_pad_slice: all passed\n", fails);
    return fails != 0;
}
