#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 XxXJoker13XxX and contributors
#
# JkFlow 1.01 title changes on a tree prepared by "prepare_blur100.py r4" (which already
# copied the 1.01 launcher sources of this repository into it):
#   - TweetNaCl for the launcher (launcher/third_party/tweetnacl -> prospero/third_party/tweetnacl);
#   - input delay: pads read between 4 ms sleep slices (apply_pad_slice.py, pw_pad_slice.h);
#   - the DXVK configuration file written in place with an exact length check
#     (wine64_main.dxvkconf.diff);
#   - build ID BLUR-1.01, package version 01.01.
#   apply_101.sh TREE
set -euo pipefail
tree="${1:?TREE (e.g. $JKFLOW_BUILD_ROOT/blur-launcher-r4)}"
here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "$here/../.." && pwd)"
main="$tree/prospero/native/wine64_main.c"
[ -f "$main" ] && [ -f "$tree/build-launcher.sh" ] || { echo "$tree is not a prepared title tree" >&2; exit 2; }
! grep -q pw_pad_slice "$main" || { echo "$tree already has the 1.01 changes" >&2; exit 2; }
mkdir -p "$tree/prospero/third_party/tweetnacl"
cp "$repo/launcher/third_party/tweetnacl/tweetnacl.c" "$repo/launcher/third_party/tweetnacl/tweetnacl.h" \
   "$tree/prospero/third_party/tweetnacl/"
python3 -I "$here/apply_pad_slice.py" "$tree"
(cd "$tree" && patch -p1 --no-backup-if-mismatch < "$here/wine64_main.dxvkconf.diff")
grep -q "PW_BUILD_ID=BLUR-1.00 PKG_VERSION=01.00" "$tree/build-launcher.sh"
sed -i 's#PW_BUILD_ID=BLUR-1.00 PKG_VERSION=01.00#PW_BUILD_ID=BLUR-1.01 PKG_VERSION=01.01#' "$tree/build-launcher.sh"
# The 1.01 wine64_main.c of the shipped title (8cf37de5) has this SHA-256:
echo "bf9e3c4020227289063774ad66772ecff2b867a6cfded795d01903206d7ba184  $main" | sha256sum -c
