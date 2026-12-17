/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/* Host test of the product libvulkan's rad.env reader (pw_jkflow_rad_env.h).
 *   cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined test_rad_env.c -o t && ./t */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pw_jkflow_rad_env.h"

static int fails, checks;

static unsigned from_bytes(const char *bytes, size_t n)
{
    FILE *f = tmpfile();
    unsigned v;

    if (!f) { perror("tmpfile"); exit(2); }
    fwrite(bytes, 1, n, f);
    rewind(f);
    v = pw_jkflow_vklift_from_file(f);
    fclose(f);
    return v;
}

static void expect(const char *what, const char *bytes, size_t n, unsigned want)
{
    const unsigned got = from_bytes(bytes, n);

    checks++;
    if (got != want) { fails++; printf("FAIL %s: got 0x%x want 0x%x\n", what, got, want); }
}
#define T(text, want) expect(#text, text, sizeof(text) - 1, want)

int main(void)
{
    char text[8], big[4096];
    unsigned v;

    /* what the launcher writes, and the same with other line ends */
    T("ORBIS_VKLIFT=0x4cd\n", 0x4cd);
    T("ORBIS_VKLIFT=0x4cd", 0x4cd);
    T("ORBIS_VKLIFT=0x4cd\r\n", 0x4cd);
    T("ORBIS_VKLIFT=0x4CD\n", 0x4cd);
    T("ORBIS_VKLIFT=0x1\n", 0x1);
    T("ORBIS_VKLIFT=0x4ff\n", 0x4ff);
    T("ORBIS_VKLIFT=0x0c9\n", 0xc9);
    /* every other name is ignored, wherever it stands */
    T("MESA_LOG_FILE=/data/x.log\n", 0);
    T("ORBIS_DUMP_HUNG=1\nRADV_DEBUG=hang\nACO_DEBUG=validateir\n", 0);
    T("MESA_LOG_LEVEL=debug\nORBIS_VKLIFT=0x4cd\nORBIS_TRACE=1\n", 0x4cd);
    T("ORBIS_VKLIFT_X=0x4cd\n", 0);
    T("XORBIS_VKLIFT=0x4cd\n", 0);
    T("orbis_vklift=0x4cd\n", 0);
    T("DXVK_PS4_MAIN_SLICES_SELF=1\n", 0);
    /* strict form: no blanks, no other radix, no sign, no tail */
    T(" ORBIS_VKLIFT=0x4cd\n", 0);
    T("\tORBIS_VKLIFT=0x4cd\n", 0);
    T("ORBIS_VKLIFT =0x4cd\n", 0);
    T("ORBIS_VKLIFT= 0x4cd\n", 0);
    T("ORBIS_VKLIFT=0x4cd \n", 0);
    T("ORBIS_VKLIFT=0x4cd#\n", 0);
    T("ORBIS_VKLIFT=0X4cd\n", 0);
    T("ORBIS_VKLIFT=1229\n", 0);
    T("ORBIS_VKLIFT=02315\n", 0);
    T("ORBIS_VKLIFT=4cd\n", 0);
    T("ORBIS_VKLIFT=0x\n", 0);
    T("ORBIS_VKLIFT=\n", 0);
    T("ORBIS_VKLIFT\n", 0);
    T("ORBIS_VKLIFT=0x4cd\r", 0);
    T("ORBIS_VKLIFT=0x4cd\r\r\n", 0);
    T("ORBIS_VKLIFT=0x4cdg\n", 0);
    T("ORBIS_VKLIFT=-0x4cd\n", 0);
    T("ORBIS_VKLIFT=0x4cd;MESA_LOG_FILE=/data/x\n", 0);
    T("ORBIS_VKLIFT=0x4cd MESA_LOG_FILE=/data/x\n", 0);
    /* value: not 0, at most three digits, no developer bit */
    T("ORBIS_VKLIFT=0x0\n", 0);
    T("ORBIS_VKLIFT=0x000\n", 0);
    T("ORBIS_VKLIFT=0x04cd\n", 0);
    T("ORBIS_VKLIFT=0x14cd\n", 0);
    T("ORBIS_VKLIFT=0x7fffffff\n", 0);
    T("ORBIS_VKLIFT=0xffffffffffffffff4cd\n", 0);
    T("ORBIS_VKLIFT=0x100\n", 0);   /* STATS */
    T("ORBIS_VKLIFT=0x5cd\n", 0);   /* STATS + product mask */
    T("ORBIS_VKLIFT=0x200\n", 0);   /* PGODUMP */
    T("ORBIS_VKLIFT=0x6cd\n", 0);
    T("ORBIS_VKLIFT=0x800\n", 0);
    /* a refused line does not stop a later good one; the first good one wins */
    T("ORBIS_VKLIFT=0x100\nORBIS_VKLIFT=0x4c9\nORBIS_VKLIFT=0x4cd\n", 0x4c9);
    T("\n\n# note\nORBIS_VKLIFT=0x4cd\n", 0x4cd);
    /* empty file, NUL bytes, binary */
    T("", 0);
    T("\0ORBIS_VKLIFT=0x4cd\n", 0);
    T("\xff\xfe\x00\x01\n", 0);

    /* a long line is skipped whole: its tail is not a line of its own */
    memset(big, 'A', sizeof(big));
    memcpy(big + 63, "ORBIS_VKLIFT=0x4cd\n", 19);
    expect("tail of a long line at a buffer edge", big, 63 + 19, 0);
    memcpy(big + 126, "ORBIS_VKLIFT=0x4cd\n", 19);
    memset(big + 63, 'A', 19);
    expect("tail of a long line, second edge", big, 126 + 19, 0);
    memset(big, 'A', sizeof(big));
    big[200] = '\n';
    memcpy(big + 201, "ORBIS_VKLIFT=0x4cd\n", 19);
    expect("a good line after a long line", big, 201 + 19, 0x4cd);
    /* exactly buffer-size lines */
    memset(big, 'A', sizeof(big));
    big[62] = '\n';
    memcpy(big + 63, "ORBIS_VKLIFT=0x4cd\n", 19);
    expect("after a 63-byte line", big, 63 + 19, 0x4cd);
    /* only the first PW_JKFLOW_RAD_ENV_MAX_LINES buffers are read */
    memset(big, '\n', sizeof(big));
    memcpy(big + PW_JKFLOW_RAD_ENV_MAX_LINES - 1, "ORBIS_VKLIFT=0x4cd\n", 19);
    expect("last line inside the cap", big, PW_JKFLOW_RAD_ENV_MAX_LINES - 1 + 19, 0x4cd);
    memset(big, '\n', sizeof(big));
    memcpy(big + PW_JKFLOW_RAD_ENV_MAX_LINES, "ORBIS_VKLIFT=0x4cd\n", 19);
    expect("first line past the cap", big, PW_JKFLOW_RAD_ENV_MAX_LINES + 19, 0);
    memset(big, 'A', sizeof(big));
    expect("4096 bytes with no line end", big, sizeof(big), 0);

    /* every value: accepted exactly when it is a non-zero subset of the allowed bits,
     * and the text handed on is the number again */
    for (v = 0; v <= 0xfff; v++) {
        char line[64];
        const unsigned want = v && !(v & ~PW_JKFLOW_VKLIFT_ALLOWED) ? v : 0;
        int n = snprintf(line, sizeof(line), "ORBIS_VKLIFT=0x%x\n", v);

        checks++;
        if (from_bytes(line, (size_t)n) != want) { fails++; printf("FAIL value 0x%x\n", v); }
        if (want) {
            pw_jkflow_vklift_text(v, text);
            checks++;
            if (strtoul(text, NULL, 0) != v || text[0] != '0' || text[1] != 'x' || strlen(text) > 5) {
                fails++; printf("FAIL text 0x%x -> %s\n", v, text);
            }
        }
    }
    pw_jkflow_vklift_text(0x4cd, text);
    checks++;
    if (strcmp(text, "0x4cd")) { fails++; printf("FAIL text 0x4cd -> %s\n", text); }

    printf("rad.env reader: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
