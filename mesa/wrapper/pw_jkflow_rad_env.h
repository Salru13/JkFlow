/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/* JkFlow 1.01 product libvulkan: the only thing <System>/rad.env may say.
 *
 * The launcher writes one line, "ORBIS_VKLIFT=0x4cd\n" (bl_native.h BL_VKLIFT_MASK).
 * The bench wrapper setenv'd every KEY=VALUE line of the file, which put the whole
 * driver debug switchboard (ORBIS_*, RADV_*, MESA_*, ACO_DEBUG) behind a file copy
 * (audit of PKG 298, finding 1). Here a line counts only when it is, byte for byte,
 *
 *     ORBIS_VKLIFT=0x<1..3 hex digits>   then "\n", "\r\n" or the end of the file
 *
 * with a value that is not 0 and has no bit outside PW_JKFLOW_VKLIFT_ALLOWED. No
 * leading or trailing blanks, no other radix, no other name. Anything else is not
 * a setting: the line is skipped. The value handed on is rendered again from the
 * number, so no byte of the file reaches the environment.
 *
 * A header (include <stdio.h> first) so the host test compiles the very text the
 * PRX is built from (test_rad_env.c). */
#ifndef PW_JKFLOW_RAD_ENV_H
#define PW_JKFLOW_RAD_ENV_H

/* vk-lift r2 per-draw cuts (radv_cmd_buffer.c): 0x1 GETENV, 0x2 SAMEPIPE, 0x4 SHADERS,
 * 0x8 NOVBPF, 0x10 KEEPDESC, 0x20 SAMEBIND, 0x40 FASTEMIT, 0x80 NOSHPF, 0x400 NOCOUNT.
 * Not allowed: 0x100 STATS (a log line every 65536 binds) and 0x200 PGODUMP. */
#define PW_JKFLOW_VKLIFT_ALLOWED 0x4ffu
#define PW_JKFLOW_VKLIFT_NAME "ORBIS_VKLIFT"
/* The file is one short line; nothing past these many lines is looked at. */
#define PW_JKFLOW_RAD_ENV_MAX_LINES 16

/* 0 when `line` (NUL-terminated, as fgets returns it) is not an accepted setting,
 * else the mask. `whole` is 0 when fgets filled its buffer without reaching the end
 * of the line: such a line is never a setting. */
static unsigned pw_jkflow_vklift_line(const char *line, int whole)
{
    static const char prefix[] = PW_JKFLOW_VKLIFT_NAME "=0x";
    unsigned value = 0, digits = 0, i;

    if (!whole) return 0;
    for (i = 0; i < sizeof(prefix) - 1; i++)
        if (line[i] != prefix[i]) return 0;
    line += sizeof(prefix) - 1;
    for (; digits < 4; digits++, line++) {
        const char c = *line;
        unsigned d;

        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a') + 10;
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A') + 10;
        else break;
        value = value << 4 | d;
    }
    if (digits < 1 || digits > 3) return 0;
    if (line[0] == '\r' && line[1] == '\n') line++;
    if (line[0] == '\n') line++;
    if (line[0]) return 0;
    if (!value || (value & ~PW_JKFLOW_VKLIFT_ALLOWED)) return 0;
    return value;
}

/* "0x" and up to three lower-case hex digits into out[8]. */
static void pw_jkflow_vklift_text(unsigned value, char out[8])
{
    unsigned n = 0, shift = 8;

    out[n++] = '0';
    out[n++] = 'x';
    while (shift && !(value >> shift & 0xf)) shift -= 4;
    for (;; shift -= 4) {
        const unsigned d = value >> shift & 0xf;

        out[n++] = (char)(d < 10 ? '0' + d : 'a' + (d - 10));
        if (!shift) break;
    }
    out[n] = 0;
}

/* The mask the file sets, 0 for none. The first accepted line wins; a line longer
 * than the buffer is skipped whole, its tail included. Reads at most
 * PW_JKFLOW_RAD_ENV_MAX_LINES buffers. */
static unsigned pw_jkflow_vklift_from_file(FILE *file)
{
    char line[64];
    int continued = 0, n;

    for (n = 0; n < PW_JKFLOW_RAD_ENV_MAX_LINES && fgets(line, sizeof(line), file); n++) {
        unsigned len = 0, value;
        int whole;

        while (line[len]) len++;
        whole = len < sizeof(line) - 1 || line[len - 1] == '\n';
        value = continued ? 0 : pw_jkflow_vklift_line(line, whole);
        continued = !whole;
        if (value) return value;
    }
    return 0;
}

#endif
