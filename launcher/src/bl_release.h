/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/*
 * The "Official Build" badge (owner decision 2026-12-17, the design of the
 * owner's other launchers). The package carries <app_root>/jkflow-files/release.txt:
 *
 *   JKFLOW-RELEASE 1
 *   build <build id>
 *   <sha256>  <path relative to app_root>      (one line per file of ours: blur-files/,
 *                                              the title and renderer prx files; never
 *                                              eboot.bin, which the PS4 rewrites at install)
 *
 * and release.sig, the raw 64-byte Ed25519 signature of release.txt by the
 * JkFlow release key (made offline by tools/sign_release.sh). OFFICIAL: the
 * signature checks with pk and every listed file is there at its hash;
 * CHANGED: signed, but files differ (out->changed of them); UNOFFICIAL: no
 * signature, or it does not check. Nothing is ever blocked or turned off by
 * the result: the game always starts.
 */
#ifndef BL_RELEASE_H
#define BL_RELEASE_H

typedef enum BlReleaseState { BL_REL_UNOFFICIAL = 0, BL_REL_OFFICIAL, BL_REL_CHANGED } BlReleaseState;
typedef struct BlRelease {
    BlReleaseState state;
    const char *version;      /* the signed "build" line, may be NULL */
    const char *key_label;    /* "JkFlow release key", may be NULL */
    const char *key_id;       /* first 8 hex of sha256(pk), upper case; may be NULL */
    const char *reason;       /* UNOFFICIAL: one line why; NULL: no signature */
    int changed;              /* CHANGED: how many files differ */
    int files;                /* how many files the signed list has */
} BlRelease;

#define BL_RELEASE_HEADER "JKFLOW-RELEASE 1"
#define BL_RELEASE_FILES "jkflow-files"

/* Fills out (its strings point to static storage). 0 always (the state says it). */
int bl_release_verify(const char *app_root, const unsigned char pk[32], BlRelease *out);
/* The same with another files folder and header line. */
int bl_release_verify_in(const char *app_root, const char *files_dir, const char *header, const unsigned char pk[32],
                         BlRelease *out);
/* NULL (default): every listed file is hashed at each check. Set (the
 * launcher: <state>/release-hash-cache.txt): files of BL_FS_CACHE_MIN bytes
 * or more with the same path, size, inode, mtime and ctime as last time are
 * not hashed again (bl_fs_sha256_cached). The package's big files (about
 * 70 MB, ~2 s on the console) are then hashed once per install. */
extern const char *bl_release_hash_cache;
/* "official" / "changed" / "unofficial" (events.log, session log) */
const char *bl_release_word(const BlRelease *r);
/* The app root of a package files folder ("/app0/blur-files" -> "/app0"). 0 ok. */
int bl_release_app_root(const char *package_files_dir, char *out, unsigned cap);

#endif
