/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
#define _POSIX_C_SOURCE 200809L
#include "bl_release.h"
#include "bl_ed25519.h"
#include "bl_fs.h"
#include "bl_sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_key_id[9], g_version[64];
const char *bl_release_hash_cache;

#define REL_TEXT_MAX (1u << 20)
#define REL_REASON_BAD "The signature does not match the JkFlow release key."
#define REL_REASON_FORMAT "The signed file list could not be read."

static int safe_rel(const char *rel)
{
    if (!rel[0] || rel[0] == '/' || strstr(rel, "..") || strchr(rel, 92)) return 0;   /* no backslash */
    return 1;
}

const char *bl_release_word(const BlRelease *r)
{
    return !r ? "unofficial" : r->state == BL_REL_OFFICIAL ? "official" : r->state == BL_REL_CHANGED ? "changed" : "unofficial";
}

int bl_release_app_root(const char *package_files_dir, char *out, unsigned cap)
{
    if (!package_files_dir || !out || cap == 0) return -1;
    if (snprintf(out, cap, "%s", package_files_dir) >= (int)cap) { out[0] = 0; return -1; }
    size_t n = strlen(out);
    while (n > 1 && out[n - 1] == '/') out[--n] = 0;
    char *cut = strrchr(out, '/');
    if (!cut || cut == out || !cut[1]) { out[0] = 0; return -1; }
    *cut = 0;
    return 0;
}

int bl_release_verify_in(const char *app_root, const char *files_dir, const char *header, const unsigned char pk[32],
                         BlRelease *out)
{
    if (!out) return 0;
    memset(out, 0, sizeof *out);
    out->state = BL_REL_UNOFFICIAL;
    if (!app_root || !pk || !files_dir || !header) return 0;
    {
        char sha[65];
        bl_sha256_hex(pk, 32, sha);
        for (int i = 0; i < 8; i++) g_key_id[i] = (char)(sha[i] >= 'a' ? sha[i] - 32 : sha[i]);
        g_key_id[8] = 0;
        out->key_id = g_key_id;
    }
    char txt[1024], sigp[1024];
    if (snprintf(txt, sizeof txt, "%s/%s/release.txt", app_root, files_dir) >= (int)sizeof txt ||
        snprintf(sigp, sizeof sigp, "%s/%s/release.sig", app_root, files_dir) >= (int)sizeof sigp)
        return 0;
    char sig[66];
    if (bl_fs_read(sigp, sig, sizeof sig) != 64) return 0;                  /* reason NULL: no signature */
    char *text = malloc(REL_TEXT_MAX);
    if (!text) return 0;
    long tn = bl_fs_read(txt, text, REL_TEXT_MAX);
    if (tn < 0) { free(text); return 0; }                                  /* no list: no signature either */
    if (bl_ed25519_verify((const unsigned char *)sig, (const unsigned char *)text, (size_t)tn, pk) != 0) {
        out->reason = REL_REASON_BAD;
        free(text);
        return 0;
    }
    /* signed: now the files */
    if (memchr(text, 0, (size_t)tn)) { out->reason = REL_REASON_FORMAT; free(text); return 0; }
    char *save = NULL, *line = strtok_r(text, "\n", &save);
    if (!line || strcmp(line, header) != 0) { out->reason = REL_REASON_FORMAT; free(text); return 0; }
    int changed = 0, files = 0, bad = 0;
    while ((line = strtok_r(NULL, "\n", &save))) {
        if (!strncmp(line, "build ", 6)) { snprintf(g_version, sizeof g_version, "%s", line + 6); out->version = g_version; continue; }
        if (strlen(line) < 67 || line[64] != ' ' || line[65] != ' ') { bad = 1; break; }
        const char *rel = line + 66;
        if (!safe_rel(rel)) { bad = 1; break; }
        char path[1024], sha[65];
        files++;
        if (snprintf(path, sizeof path, "%s/%s", app_root, rel) >= (int)sizeof path || bl_fs_sha256_cached(bl_release_hash_cache, path, sha, NULL) != 0 ||
            strncmp(sha, line, 64) != 0)
            changed++;
    }
    free(text);
    if (bad || files == 0) { out->reason = REL_REASON_FORMAT; out->version = NULL; return 0; }
    out->key_label = "JkFlow release key";
    out->changed = changed;
    out->files = files;
    out->state = changed ? BL_REL_CHANGED : BL_REL_OFFICIAL;
    return 0;
}

int bl_release_verify(const char *app_root, const unsigned char pk[32], BlRelease *out)
{
    return bl_release_verify_in(app_root, BL_RELEASE_FILES, BL_RELEASE_HEADER, pk, out);
}
