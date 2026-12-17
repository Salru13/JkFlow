/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/*
 * Native renderer arming (BLUR 1.00: native only, decisions 19, 30, D15).
 *
 * The native client (d3d9.c988.dll) only tries the native DXVK device when
 * <game_dir>/dxn_arm.txt exists, and deletes that file first (one-shot). The
 * launcher writes it at every Play. There is no fallback in BLUR: with
 * DXVK_PS4_NATIVE_ONLY=1 a native failure ends the game (D16), and a start
 * that dies before its first frame shows E101 at the next launcher start
 * (bl_session.h).
 */
#ifndef BL_NATIVE_H
#define BL_NATIVE_H

#include <stddef.h>

#define BL_NATIVE_ARM_FILE "dxn_arm.txt"
/* Settings > Button icons: PlayStation (JkFlow 1.01). In the package's blur-files and,
 * for that setting, copied to <game_dir>; the engine client swaps the icons while it exists. */
#define BL_BUTTONS_FILE "buttons-ps3.dds"
/* Settings > Stick dead zone: Low (JkFlow 1.01). Written to <game_dir> with the percent
 * for that setting; the engine client lowers Blur's own stick dead zone while it exists. */
#define BL_STICK_FILE "stick-deadzone.txt"
#define BL_STICK_LOW_PERCENT "10"
/* JkFlow 1.01 uplift: the product libvulkan (vk-lift r2) reads ORBIS_VKLIFT from
 * <System>/rad.env. 0x4cd: Blur 4P+AI Brighton unlocked, 2 runs each on MW Bench
 * 2026-12-16: off 39.5, 0x4c9 37.3, 0x4cd 39.9 FPS. */
#define BL_VKLIFT_FILE "rad.env"
#define BL_VKLIFT_MASK "0x4cd"

/* native 1: (re)write the arm file. native 0: delete it. 0 ok, <0 when it
 * could not be written or a stale one could not be removed (Play stops: E104). */
int bl_native_prepare(const char *game_dir, int native);

/* Entries in dir other than "." and ".." (0 when it does not exist). */
int bl_dir_entries(const char *dir);

#endif
