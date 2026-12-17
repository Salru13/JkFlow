/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/* The "Official Build" badge (owner decision 2026-12-17): Ed25519 over
 * jkflow-files/release.txt, then every listed file by SHA-256. Signed with
 * the RFC 8032 test key only (bl_sign.h). */
#define _POSIX_C_SOURCE 200809L
#include "bl_test.h"
#include "bl_sign.h"
#include "bl_ed25519.h"
#include "bl_release.h"
#include "bl_release_key.h"
#include "bl_screens.h"
#include "bl_sha256.h"
#include "bl_strings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char root[64];

static void put(const char *rel, const char *text)
{
    char p[700], d[700];
    snprintf(p, sizeof p, "%s/%s", root, rel);
    snprintf(d, sizeof d, "%s", p);
    char *slash = strrchr(d, '/');
    *slash = 0;
    bl_fs_mkdirs(d);
    FILE *f = fopen(p, "wb");
    if (!f) { perror(p); exit(2); }
    fputs(text, f);
    fclose(f);
}

static const char *const RELS[] = {
    "blur-files/d3d9.c988.dll", "blur-files/amax-dxvk/dxvk.dll", "blur-files/manifest.txt",
    "sce_module/relocated_wine_app.prx", "sce_module/dxvknative.prx",
};
#define NRELS (int)(sizeof RELS / sizeof RELS[0])

/* A package tree like /app0: eboot.bin (not listed), our files (listed). */
static void tree(int sign)
{
    char cmd[200];
    if (root[0]) { snprintf(cmd, sizeof cmd, "rm -rf '%s'", root); if (system(cmd) != 0) exit(2); }
    snprintf(root, sizeof root, "/tmp/bl-rel-XXXXXX");
    if (!mkdtemp(root)) exit(2);
    put("eboot.bin", "ELF eboot");
    put("blur-files/d3d9.c988.dll", "client");
    put("blur-files/amax-dxvk/dxvk.dll", "V7");
    put("blur-files/manifest.txt", "file d3d9.dll x 1\n");
    put("sce_module/relocated_wine_app.prx", "title");
    put("sce_module/dxvknative.prx", "server");
    sign_release(root, RELS, NRELS, sign);
}

static BlRelease verify(void)
{
    BlRelease r;
    CHECK_EQ(bl_release_verify(root, test_pk, &r), 0);
    return r;
}

static void ed25519_rfc8032_vector1(void)
{
    unsigned char pk[32], sig[64];
    sign_unhex(T1_PK, pk, 32);
    sign_unhex(T1_SIG, sig, 64);
    CHECK_EQ(bl_ed25519_verify(sig, (const unsigned char *)"", 0, pk), 0);
    sig[10] ^= 1;
    CHECK(bl_ed25519_verify(sig, (const unsigned char *)"", 0, pk) != 0);
    sig[10] ^= 1;
    CHECK(bl_ed25519_verify(sig, (const unsigned char *)"x", 1, pk) != 0);
    CHECK(bl_ed25519_verify(NULL, (const unsigned char *)"", 0, pk) != 0);
}

static void release_official(void)
{
    tree(1);
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_OFFICIAL);
    CHECK_EQ(r.files, NRELS);
    CHECK_EQ(r.changed, 0);
    CHECK(r.reason == NULL);
    CHECK(r.key_id && strlen(r.key_id) == 8);
    CHECK(r.version && !strcmp(r.version, "JkFlow test"));
    CHECK(r.key_label && !strcmp(r.key_label, "JkFlow release key"));
    CHECK(!strcmp(bl_release_word(&r), "official"));
    /* eboot.bin is not listed (the PS4 rewrites it at install): changing it changes nothing */
    put("eboot.bin", "ELF eboot rewritten by the installer");
    CHECK_EQ(verify().state, BL_REL_OFFICIAL);
}

static void release_one_byte_changed(void)
{
    tree(1);
    put("blur-files/d3d9.c988.dll", "clienT");
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_CHANGED);
    CHECK_EQ(r.changed, 1);
    CHECK_EQ(r.files, NRELS);
    CHECK(!strcmp(bl_release_word(&r), "changed"));
    put("sce_module/relocated_wine_app.prx", "title2");
    CHECK_EQ(verify().changed, 2);
}

static void release_missing_file(void)
{
    tree(1);
    char p[700];
    snprintf(p, sizeof p, "%s/sce_module/dxvknative.prx", root);
    CHECK_EQ(unlink(p), 0);
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_CHANGED);
    CHECK_EQ(r.changed, 1);
}

static void release_bad_signature(void)
{
    tree(1);
    char p[700], sig[80];
    snprintf(p, sizeof p, "%s/" BL_RELEASE_FILES "/release.sig", root);
    CHECK_EQ(bl_fs_read(p, sig, sizeof sig), 64);
    sig[20] ^= 0x40;
    FILE *f = fopen(p, "wb");
    fwrite(sig, 1, 64, f);
    fclose(f);
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK(r.reason != NULL && strstr(r.reason, "signature") != NULL);
    CHECK(r.version == NULL);
    /* the list edited after signing (a file re-hashed to someone's own) */
    tree(1);
    put("blur-files/d3d9.c988.dll", "someone else's client");
    char txt[700];
    snprintf(txt, sizeof txt, "%s/" BL_RELEASE_FILES "/release.sig", root);
    char keep[64];
    CHECK_EQ(bl_fs_read(txt, sig, sizeof sig), 64);
    memcpy(keep, sig, 64);
    sign_release(root, RELS, NRELS, 0);              /* new list, the old signature */
    r = verify();
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK(r.reason != NULL);
    /* the right list under another key (the JkFlow key in the launcher) */
    tree(1);
    BlRelease k;
    bl_release_verify(root, BL_RELEASE_PK, &k);
    CHECK_EQ(k.state, BL_REL_UNOFFICIAL);
    CHECK(k.reason != NULL);
    (void)keep;
}

static void release_no_signature(void)
{
    tree(0);
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK(r.reason == NULL);                          /* no signature at all */
    CHECK(!strcmp(bl_release_word(&r), "unofficial"));
    /* a signature of the wrong size */
    put(BL_RELEASE_FILES "/release.sig", "short");
    CHECK_EQ(verify().state, BL_REL_UNOFFICIAL);
    /* no jkflow-files at all (a build from source) */
    char cmd[200];
    snprintf(cmd, sizeof cmd, "rm -rf '%s/" BL_RELEASE_FILES "'", root);
    CHECK_EQ(system(cmd), 0);
    r = verify();
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK(r.reason == NULL);
    /* NULL arguments: unofficial, never a crash */
    CHECK_EQ(bl_release_verify(NULL, test_pk, &r), 0);
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK_EQ(bl_release_verify(root, NULL, &r), 0);
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK_EQ(bl_release_verify(root, test_pk, NULL), 0);
}

/* A signed list that names a path outside the app root, or has another header, is never official. */
static void release_bad_lists_refused(void)
{
    tree(0);
    char text[600], sha[65], p[700];
    bl_sha256_hex("x", 1, sha);
    snprintf(text, sizeof text, BL_RELEASE_HEADER "\nbuild X\n%s  ../outside\n", sha);
    put(BL_RELEASE_FILES "/release.txt", text);
    snprintf(p, sizeof p, "%s/" BL_RELEASE_FILES "/release.txt", root);
    char sig[700];
    snprintf(sig, sizeof sig, "%s/" BL_RELEASE_FILES "/release.sig", root);
    sign_file(p, sig);
    BlRelease r = verify();
    CHECK(r.state != BL_REL_OFFICIAL);
    CHECK(r.reason != NULL);
    /* another product's header */
    snprintf(text, sizeof text, "OTHER-RELEASE 1\nbuild X\n");
    put(BL_RELEASE_FILES "/release.txt", text);
    sign_file(p, sig);
    CHECK_EQ(verify().state, BL_REL_UNOFFICIAL);
    /* a signed list with no files */
    snprintf(text, sizeof text, BL_RELEASE_HEADER "\nbuild X\n");
    put(BL_RELEASE_FILES "/release.txt", text);
    sign_file(p, sig);
    CHECK_EQ(verify().state, BL_REL_UNOFFICIAL);
    /* the same list under its own folder name and header (verify_in) */
    tree(1);
    CHECK_EQ(bl_release_verify_in(root, BL_RELEASE_FILES, "OTHER-RELEASE 1", test_pk, &r), 0);
    CHECK_EQ(r.state, BL_REL_UNOFFICIAL);
    CHECK_EQ(bl_release_verify_in(root, BL_RELEASE_FILES, BL_RELEASE_HEADER, test_pk, &r), 0);
    CHECK_EQ(r.state, BL_REL_OFFICIAL);
}

static void release_app_root(void)
{
    char a[64];
    CHECK_EQ(bl_release_app_root("/app0/blur-files", a, sizeof a), 0);
    CHECK(!strcmp(a, "/app0"));
    CHECK_EQ(bl_release_app_root("/mnt/sandbox/BLUR00001_000/app0/blur-files/", a, sizeof a), 0);
    CHECK(!strcmp(a, "/mnt/sandbox/BLUR00001_000/app0"));
    CHECK(bl_release_app_root("/blur-files", a, sizeof a) != 0);
    CHECK(bl_release_app_root("blur-files", a, sizeof a) != 0);
    CHECK(bl_release_app_root(NULL, a, sizeof a) != 0);
    CHECK(bl_release_app_root("/a/very/long/path/that/does/not/fit/in/the/buffer/blur-files", a, 16) != 0);
}

/* With the hash cache, a big listed file is hashed once; a changed one is seen. */
static void release_hash_cache(void)
{
    tree(0);
    char p[700], cache[700];
    snprintf(p, sizeof p, "%s/sce_module/libvulkan.prx", root);
    FILE *f = fopen(p, "wb");
    for (int i = 0; i < 2 * 1024 * 1024; i++) fputc(i * 7, f);
    fclose(f);
    const char *rels[] = { "blur-files/manifest.txt", "sce_module/libvulkan.prx" };
    sign_release(root, rels, 2, 1);
    snprintf(cache, sizeof cache, "%s/release-hash-cache.txt", root);
    bl_release_hash_cache = cache;
    CHECK_EQ(verify().state, BL_REL_OFFICIAL);
    unsigned before = bl_fs_hash_count;
    CHECK_EQ(verify().state, BL_REL_OFFICIAL);
    CHECK_EQ(bl_fs_hash_count - before, 1u);          /* only the small file again */
    f = fopen(p, "ab");                              /* one byte more: a new size (a same-size rewrite in the same
                                                      * coarse file-time tick would keep mtime and ctime) */
    fputc('X', f);
    fclose(f);
    BlRelease r = verify();
    CHECK_EQ(r.state, BL_REL_CHANGED);                /* new size: hashed again */
    CHECK_EQ(r.changed, 1);
    bl_release_hash_cache = NULL;
}

/* The badge text per state (owner decision 2026-12-17). */
static void badge_text_per_state(void)
{
    CHECK(!strcmp(bl_str(bl_release_badge(BL_REL_OFFICIAL)), "Official Build - made by XxXJoker13XxX"));
    CHECK(!strcmp(bl_str(bl_release_badge(BL_REL_CHANGED)), "Unofficial build - changed files"));
    CHECK(!strcmp(bl_str(bl_release_badge(BL_REL_UNOFFICIAL)), "Unofficial build"));
    CHECK(!strcmp(bl_str(bl_release_badge(7)), "Unofficial build"));
    /* only the official badge names the author */
    CHECK(strstr(bl_str(bl_release_badge(BL_REL_CHANGED)), "XxXJoker13XxX") == NULL);
    CHECK(strstr(bl_str(bl_release_badge(BL_REL_UNOFFICIAL)), "Official") == NULL);
}

/* The compiled-in key is the JkFlow one: 32 bytes, not the test key, not zero. */
static void release_key_compiled_in(void)
{
    static const unsigned char zero[32];
    CHECK(memcmp(BL_RELEASE_PK, zero, 32) != 0);
    CHECK(memcmp(BL_RELEASE_PK, test_pk, 32) != 0);
    char sha[65];
    bl_sha256_hex(BL_RELEASE_PK, 32, sha);
    BlRelease r;
    bl_release_verify("/nonexistent", BL_RELEASE_PK, &r);
    char id[9];
    for (int i = 0; i < 8; i++) id[i] = (char)(sha[i] >= 'a' ? sha[i] - 32 : sha[i]);
    id[8] = 0;
    CHECK(r.key_id && !strcmp(r.key_id, id));
    fprintf(stderr, "  JkFlow release key id %s\n", id);
}

int main(void)
{
    test_keys();
    RUN(ed25519_rfc8032_vector1);
    RUN(release_official);
    RUN(release_one_byte_changed);
    RUN(release_missing_file);
    RUN(release_bad_signature);
    RUN(release_no_signature);
    RUN(release_bad_lists_refused);
    RUN(release_app_root);
    RUN(release_hash_cache);
    RUN(badge_text_per_state);
    RUN(release_key_compiled_in);
    if (root[0]) { char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", root); if (system(cmd) != 0) return 2; }
    return bl_test_report("test_release");
}
