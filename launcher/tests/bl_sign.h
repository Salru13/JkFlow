/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/* Tests only: a signed jkflow-files/release.txt made with the RFC 8032 test
 * key (never the JkFlow release key, whose secret half is not in the repo). */
#ifndef BL_SIGN_H
#define BL_SIGN_H
#include "bl_fs.h"
#include "bl_release.h"
#include "../third_party/tweetnacl/tweetnacl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* RFC 8032 section 7.1, TEST 1 */
#define T1_SEED "9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60"
#define T1_PK   "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a"
#define T1_SIG  "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b"

static __attribute__((unused)) void sign_unhex(const char *h, unsigned char *out, size_t n)
{
    for (size_t i = 0; i < n; i++) { unsigned v; sscanf(h + 2 * i, "%2x", &v); out[i] = (unsigned char)v; }
}

static __attribute__((unused)) unsigned char test_pk[32], test_sk[64];

static __attribute__((unused)) void test_keys(void)
{
    sign_unhex(T1_SEED, test_sk, 32);
    sign_unhex(T1_PK, test_sk + 32, 32);
    sign_unhex(T1_PK, test_pk, 32);
}

/* The raw 64-byte signature of the file txt, written to sig. */
static __attribute__((unused)) void sign_file(const char *txt, const char *sig)
{
    FILE *f = fopen(txt, "rb");
    if (!f) { perror(txt); exit(2); }
    static unsigned char buf[1 << 20];
    size_t n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    unsigned char *sm = malloc(n + 64);
    unsigned long long smlen = 0;
    crypto_sign(sm, &smlen, buf, n, test_sk);
    f = fopen(sig, "wb");
    if (!f) { perror(sig); exit(2); }
    fwrite(sm, 1, 64, f);
    fclose(f);
    free(sm);
}

/* <app_root>/jkflow-files/release.txt over the files rels[0..n) (paths
 * relative to app_root), then release.sig when sign. */
static __attribute__((unused)) void sign_release(const char *app_root, const char *const *rels, int n, int sign)
{
    char dir[600], path[700], sha[65];
    snprintf(dir, sizeof dir, "%s/" BL_RELEASE_FILES, app_root);
    bl_fs_mkdirs(dir);
    static char text[1 << 16];
    size_t len = (size_t)snprintf(text, sizeof text, BL_RELEASE_HEADER "\nbuild JkFlow test\n");
    for (int i = 0; i < n; i++) {
        snprintf(path, sizeof path, "%s/%s", app_root, rels[i]);
        if (bl_fs_sha256(path, sha, NULL) != 0) { fprintf(stderr, "sign_release: no %s\n", path); exit(2); }
        len += (size_t)snprintf(text + len, sizeof text - len, "%s  %s\n", sha, rels[i]);
    }
    snprintf(path, sizeof path, "%s/release.txt", dir);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    fwrite(text, 1, len, f);
    fclose(f);
    if (!sign) return;
    char sig[700];
    snprintf(sig, sizeof sig, "%s/release.sig", dir);
    sign_file(path, sig);
}
#endif
