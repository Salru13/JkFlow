/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright 2026 XxXJoker13XxX and contributors
 *
 * JkFlow 1.01 input delay. While the game draws through its own renderer the
 * title loop slept one 16 ms tick between pad reads, so XInput handed Blur a
 * pad state up to 16 ms old (about 8 ms on average), for all four players.
 * The tick now sleeps in slices and reads the pad between them for XInput.
 * pw_pad_track keeps only the latest batch's edges, so edges seen in a slice
 * are collected here and handed to the tick's own consumers (menu, keyboard
 * keys, close combo) exactly once; a read that brought no new batch adds none.
 */
#ifndef PW_PAD_SLICE_H
#define PW_PAD_SLICE_H
#include "pw_pad.h"

typedef struct PwPadSliceAcc {
    uint32_t pressed, released;
    uint64_t seen_batches;
} PwPadSliceAcc;

/* After any read: keep the edges of a batch not seen before. */
static inline void pw_pad_slice_note(PwPadSliceAcc *acc, const PwPad *core)
{
    if (core->stats.batches == acc->seen_batches) return;
    acc->pressed |= core->pressed_edges;
    acc->released |= core->released_edges;
    acc->seen_batches = core->stats.batches;
}

/* After the tick's own read: its edges become everything since the last merge. */
static inline void pw_pad_slice_merge(PwPadSliceAcc *acc, PwPad *core)
{
    pw_pad_slice_note(acc, core);
    core->pressed_edges = acc->pressed;
    core->released_edges = acc->released;
    acc->pressed = acc->released = 0;
}

#endif
