#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 XxXJoker13XxX and contributors
#
# tools/sign_release.sh and tools/make_release.py on a small package tree with a
# throwaway key (never the JkFlow key): the list names our files and never
# eboot.bin; the OpenSSL signature is one the launcher's own check accepts
# (OFFICIAL); a changed byte gives CHANGED; a key that is not the compiled-in
# one is refused before signing.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
t="$(mktemp -d)"
trap 'rm -rf "$t"' EXIT
checks=0; failed=0
ok() { checks=$((checks + 1)); }
fail() { checks=$((checks + 1)); failed=$((failed + 1)); echo "FAIL test_sign_release: $1"; }

app="$t/app"
mkdir -p "$app/blur-files/amax-dxvk" "$app/sce_module" "$app/win/wine/lib/wine/x86_64-unix" "$app/win/wine/lib/wine/x86_64-windows" "$app/sce_sys"
echo client > "$app/blur-files/d3d9.c988.dll"; echo v7 > "$app/blur-files/amax-dxvk/dxvk.dll"
echo dds > "$app/blur-files/buttons-ps3.dds"; echo "file x" > "$app/blur-files/manifest.txt"
echo eboot > "$app/eboot.bin"; echo icon > "$app/sce_sys/icon0.png"
for m in relocated_wine_app dxvknative libvulkan wowblur; do echo "$m" > "$app/sce_module/$m.prx"; done
for m in dxvknative wowblur; do echo "u$m" > "$app/win/wine/lib/wine/x86_64-unix/$m.prx"; done
echo wow > "$app/win/wine/lib/wine/x86_64-windows/wowblur.dll"

# a throwaway key and its public header
openssl genpkey -algorithm ed25519 -out "$t/k.key" 2>/dev/null
pub=$(openssl pkey -in "$t/k.key" -pubout -outform DER | tail -c 32 | od -An -v -tx1 | tr -s ' \n' ' ')
{ printf 'static const unsigned char BL_RELEASE_PK[32] = {'; for b in $pub; do printf ' 0x%s,' "$b"; done; echo ' };'; } > "$t/key.h"
export JKFLOW_RELEASE_KEY="$t/k.key" JKFLOW_RELEASE_PUBKEY_H="$t/key.h"

bash "$root/tools/sign_release.sh" list "$app" "JkFlow test" > "$t/list.log" && ok || fail "list"
txt="$app/jkflow-files/release.txt"
[ "$(head -1 "$txt")" = "JKFLOW-RELEASE 1" ] && [ "$(sed -n 2p "$txt")" = "build JkFlow test" ] && ok || fail "header lines"
[ "$(($(wc -l < "$txt") - 2))" = 11 ] && ok || fail "11 files listed (4 blur-files + 7 modules): $(wc -l < "$txt")"
grep -q '  eboot.bin$' "$txt" && fail "eboot.bin listed" || ok
grep -q '  sce_sys/' "$txt" && fail "sce_sys listed" || ok
for want in blur-files/buttons-ps3.dds blur-files/amax-dxvk/dxvk.dll sce_module/relocated_wine_app.prx sce_module/libvulkan.prx sce_module/dxvknative.prx; do
    grep -q "  $want\$" "$txt" && ok || fail "$want not listed"
done
[ ! -e "$app/jkflow-files/release.sig" ] && ok || fail "list left a signature"

bash "$root/tools/sign_release.sh" sign "$app" > "$t/sign.log" 2>&1 && ok || { fail "sign"; cat "$t/sign.log"; }
[ "$(stat -c %s "$app/jkflow-files/release.sig")" = 64 ] && ok || fail "signature not 64 bytes"

# the launcher's own check accepts the OpenSSL signature
cat > "$t/v.c" <<'EOF'
#include "bl_release.h"
#include <stdio.h>
#include <string.h>
static unsigned char pk[32];
int main(int c, char **v) {
    for (int i = 0; i < 32; i++) { unsigned x; sscanf(v[2] + 2 * i, "%2x", &x); pk[i] = (unsigned char)x; }
    BlRelease r; bl_release_verify(v[1], pk, &r);
    printf("%s %d %d\n", bl_release_word(&r), r.files, r.changed); (void)c; return 0; }
EOF
cc -std=c11 -I"$root/src" "$t/v.c" "$root/src/bl_release.c" "$root/src/bl_ed25519.c" "$root/src/bl_fs.c" "$root/src/bl_sha256.c" -o "$t/v" \
    && ok || fail "checker build"
hex=$(echo $pub | tr -d ' ')
[ "$("$t/v" "$app" "$hex")" = "official 11 0" ] && ok || fail "launcher check: $("$t/v" "$app" "$hex")"
echo "client!" > "$app/blur-files/d3d9.c988.dll"
[ "$("$t/v" "$app" "$hex")" = "changed 11 1" ] && ok || fail "changed file: $("$t/v" "$app" "$hex")"
bash "$root/tools/sign_release.sh" check "$app" > /dev/null 2>&1 && fail "check passed a changed file" || ok

# a key that is not the compiled-in one is refused (nothing signed)
openssl genpkey -algorithm ed25519 -out "$t/other.key" 2>/dev/null
rm -f "$app/jkflow-files/release.sig"
JKFLOW_RELEASE_KEY="$t/other.key" bash "$root/tools/sign_release.sh" sign "$app" > /dev/null 2>&1 && fail "other key signed" || ok
[ ! -e "$app/jkflow-files/release.sig" ] && ok || fail "other key left a signature"
# a missing module stops the list
rm "$app/sce_module/libvulkan.prx"
bash "$root/tools/sign_release.sh" list "$app" "x" > /dev/null 2>&1 && fail "list without libvulkan" || ok

echo "test_sign_release: $checks checks, $failed failed"
[ $failed = 0 ]
