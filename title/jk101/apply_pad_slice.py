#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 XxXJoker13XxX and contributors
"""JkFlow 1.01 input delay: patch the title's wine64_main.c in a build tree.

The frame loop slept one 16 ms tick (PW_WINE64_TICK_US) between pad reads while
the game draws through its own renderer, so XInput saw a pad state up to 16 ms
old for all four players. The sleep becomes PW_WINE64_PAD_SLICES slices of
4 ms; between them pad 0 and the open player slots are read and handed to
XInput. Edges seen in a slice reach the tick's own consumers once
(pw_pad_slice.h). Slices run only when the pad is the game's (no title menu,
no on-screen keyboard); the tick length and every tick-counted timer stay as
they were.
  apply_pad_slice.py TREE
"""
import shutil, sys
from pathlib import Path

tree = Path(sys.argv[1])
here = Path(__file__).resolve().parent
main = tree / 'prospero/native/wine64_main.c'
text = main.read_text()


def once(old, new):
    global text
    assert text.count(old) == 1, (old[:60], text.count(old))
    text = text.replace(old, new)


once('enum { PW_WINE64_MAX_FRAME = 1920 * 1200 * 4, PW_WINE64_TICK_US = 16000,',
     'enum { PW_WINE64_PAD_SLICES = 4 };   /* JkFlow 1.01: pad reads per sleeping tick */\n'
     'enum { PW_WINE64_MAX_FRAME = 1920 * 1200 * 4, PW_WINE64_TICK_US = 16000,')
first_include = text.index('#include "')
text = text[:first_include] + '#include "pw_pad_slice.h"\n' + text[first_include:]
once('    for (uint64_t tick = 1; status == PW_OK; tick++) {\n',
     '    PwPadSliceAcc pad_slice = { 0 };\n'
     '    for (uint64_t tick = 1; status == PW_OK; tick++) {\n')
once('        int pad_read = pad_status == PW_OK && post_input && pw_pad_ps5_read(&pad) == PW_OK;\n',
     '        int pad_read = pad_status == PW_OK && post_input && pw_pad_ps5_read(&pad) == PW_OK;\n'
     '        if (pad_read) pw_pad_slice_merge(&pad_slice, &pad.core);\n')
once('        int menu_open = 0;\n', '        int menu_open = 0, pad_free = 1;\n')
once('            seen = &game_pad;\n',
     '            pad_free = !menu_open && !neutral;\n'
     '            seen = &game_pad;\n')
once('        if (!presented) usleep(PW_WINE64_TICK_US);\n',
     '''        if (!presented) {
            /* JkFlow 1.01 input delay: the tick sleeps in slices and XInput gets
             * a fresh pad between them (pad 0 and the open player slots). */
            if (pad_read && pad_free && set_pad) {
                for (int slice = 1; slice < PW_WINE64_PAD_SLICES; slice++) {
                    PwWinePad slice_state;
                    usleep(PW_WINE64_TICK_US / PW_WINE64_PAD_SLICES);
                    if (pw_pad_ps5_read(&pad) == PW_OK) {
                        pw_pad_slice_note(&pad_slice, &pad.core);
                        set_pad(pw_wine_game_pad(&pad, &slice_state) ? &slice_state : NULL);
                    }
                    for (uint32_t i = 0; players_from && set_pad_at && i < PW_PAD_PLAYERS; i++)
                        if (players.slot[i].opened && players_fed[i] && pw_pad_ps5_read(&players.slot[i]) == PW_OK)
                            set_pad_at(i + 1, pw_wine_game_pad(&players.slot[i], &slice_state) ? &slice_state : NULL);
                }
                usleep(PW_WINE64_TICK_US / PW_WINE64_PAD_SLICES);
            } else {
                usleep(PW_WINE64_TICK_US);
            }
        }
''')
main.write_text(text)
shutil.copyfile(here / 'pw_pad_slice.h', tree / 'prospero/native/pw_pad_slice.h')
print('pad slices applied:', main)
