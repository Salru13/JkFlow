/* SPDX-License-Identifier: LGPL-2.1-or-later */
/* Copyright 2026 XxXJoker13XxX and contributors */
/* bl_fs_put_exact: the files another module reads as settings (<System>/rad.env
 * for the Vulkan library, <System>/cache/dxvk.conf for DXVK). Audit of PKG 298,
 * findings 1 and 6: when the launcher's write failed, the old file stayed and
 * was read instead. After the call the file holds what was asked, or is gone. */
#define _POSIX_C_SOURCE 200809L
#include "bl_test.h"
#include "bl_fs.h"

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

static char dir[200], path[240], tmp[260];

static void put(const char *p, const char *text)
{
    FILE *f = fopen(p, "wb");
    if (!f) { perror(p); exit(2); }
    fputs(text, f);
    fclose(f);
}

static const char *slurp(const char *p)
{
    static char buf[4096];
    if (bl_fs_read(p, buf, sizeof buf) < 0) return NULL;
    return buf;
}

static int fail_rename(const char *from, const char *to) { (void)from; (void)to; errno = EIO; return -1; }
static long fail_write(int fd, const void *buf, size_t n) { (void)fd; (void)buf; (void)n; errno = ENOSPC; return -1; }

static void fresh(void)
{
    char cmd[600];
    snprintf(cmd, sizeof cmd, "rm -rf '%s' && mkdir -p '%s'", dir, dir);
    if (system(cmd) != 0) exit(2);
}

static void test_writes_and_keeps(void)
{
    static const char want[] = "ORBIS_VKLIFT=0x4cd\n";
    struct stat a, b;
    fresh();
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_WRITTEN);    /* no file yet */
    CHECK(slurp(path) && !strcmp(slurp(path), want));
    CHECK(stat(path, &a) == 0);
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_SAME);       /* not written again */
    CHECK(stat(path, &b) == 0 && a.st_ino == b.st_ino);
    CHECK(access(tmp, F_OK) != 0);
}

static void test_replaces_other_content(void)
{
    static const char want[] = "ORBIS_VKLIFT=0x4cd\n";
    static const char *const old[] = {
        "ORBIS_VKLIFT=0x2\n", "MESA_LOG_FILE=/data/x.log\nORBIS_VKLIFT=0x4cd\n", "ORBIS_VKLIFT=0x4cd\nRADV_DEBUG=hang\n",
        "ORBIS_VKLIFT=0x4cd", "ORBIS_VKLIFT=0x4cd\n\n", "ORBIS_VKLIFT=0x4cc\n", "",
    };
    for (unsigned i = 0; i < sizeof old / sizeof old[0]; i++) {
        fresh();
        put(path, old[i]);
        CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_WRITTEN);
        CHECK(slurp(path) && !strcmp(slurp(path), want));
    }
    /* longer than the compare buffer, equal but for the last byte */
    static char big[1000], other[1000];
    memset(big, 'a', sizeof big - 1);
    memcpy(other, big, sizeof big);
    other[sizeof other - 2] = 'b';
    fresh();
    put(path, other);
    CHECK_EQ(bl_fs_put_exact(path, big, sizeof big - 1, 0644), BL_FS_EXACT_WRITTEN);
    CHECK(slurp(path) && !strcmp(slurp(path), big));
    CHECK_EQ(bl_fs_put_exact(path, big, sizeof big - 1, 0644), BL_FS_EXACT_SAME);
}

/* The write cannot be made: the old file must not stay. */
static void test_failed_write_removes_old_file(void)
{
    static const char want[] = "ORBIS_VKLIFT=0x4cd\n";
    char keep[400];
    /* a folder where the temporary file goes (what a user can do with a file copy) */
    fresh();
    put(path, "MESA_LOG_FILE=/data/x.log\n");
    mkdir(tmp, 0755);
    snprintf(keep, sizeof keep, "%s/keep", tmp);
    put(keep, "x");
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_NONE);
    CHECK(access(path, F_OK) != 0);
    /* the disk is full */
    fresh();
    put(path, "MESA_LOG_FILE=/data/x.log\n");
    bl_fs_write = fail_write;
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_NONE);
    bl_fs_write = bl_fs_write_default;
    CHECK(access(path, F_OK) != 0);
    CHECK(access(tmp, F_OK) != 0);
    /* the rename fails */
    fresh();
    put(path, "MESA_LOG_FILE=/data/x.log\n");
    bl_fs_rename = fail_rename;
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_NONE);
    bl_fs_rename = rename;
    CHECK(access(path, F_OK) != 0);
    CHECK(access(tmp, F_OK) != 0);
    /* nothing was there and nothing can be written: still "no file" */
    fresh();
    bl_fs_write = fail_write;
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_NONE);
    bl_fs_write = bl_fs_write_default;
    CHECK(access(path, F_OK) != 0);
    /* the file is right already: a blocked temporary file does not matter */
    fresh();
    put(path, want);
    mkdir(tmp, 0755);
    put(keep, "x");
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_SAME);
    CHECK(slurp(path) && !strcmp(slurp(path), want));
}

/* What is at the path cannot be removed either: the caller is told. */
static void test_stuck(void)
{
    static const char want[] = "ORBIS_VKLIFT=0x4cd\n";
    char keep[400];
    fresh();
    mkdir(path, 0755);
    snprintf(keep, sizeof keep, "%s/keep", path);
    put(keep, "x");
    mkdir(tmp, 0755);
    snprintf(keep, sizeof keep, "%s/keep", tmp);
    put(keep, "x");
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_STUCK);
    CHECK_EQ(bl_fs_put_exact(NULL, want, sizeof want - 1, 0644), BL_FS_EXACT_STUCK);
}

/* A link at the path is not read through and not written through. */
static void test_link(void)
{
    static const char want[] = "ORBIS_VKLIFT=0x4cd\n";
    char target[300];
    fresh();
    snprintf(target, sizeof target, "%s/target", dir);
    put(target, want);
    CHECK(symlink(target, path) == 0);
    CHECK_EQ(bl_fs_put_exact(path, want, sizeof want - 1, 0644), BL_FS_EXACT_WRITTEN);
    struct stat st;
    CHECK(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
    CHECK(slurp(target) && !strcmp(slurp(target), want));
}

/* Nothing to write: the file is removed (dxvk.conf with an empty profile part). */
static void test_empty_removes(void)
{
    fresh();
    put(path, "dxvk.hud = full\n");
    CHECK_EQ(bl_fs_put_exact(path, "", 0, 0644), BL_FS_EXACT_NONE);
    CHECK(access(path, F_OK) != 0);
    CHECK_EQ(bl_fs_put_exact(path, "", 0, 0644), BL_FS_EXACT_NONE);
}

int main(void)
{
    const char *base = getenv("TMPDIR");
    snprintf(dir, sizeof dir, "%s/bl_fs_exact.%ld", base && base[0] ? base : "/tmp", (long)getpid());
    snprintf(path, sizeof path, "%s/rad.env", dir);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    RUN(test_writes_and_keeps);
    RUN(test_replaces_other_content);
    RUN(test_failed_write_removes_old_file);
    RUN(test_stuck);
    RUN(test_link);
    RUN(test_empty_removes);
    fresh();
    rmdir(dir);
    return bl_test_report("test_fs_exact");
}
