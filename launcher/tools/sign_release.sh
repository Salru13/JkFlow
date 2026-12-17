#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 XxXJoker13XxX and contributors
#
# The JkFlow Official Build signature, run by the owner in WSL (two stages, as
# the owner's other launchers):
#   bash launcher/tools/sign_release.sh list APP_ROOT BUILD_ID
#        writes APP_ROOT/jkflow-files/release.txt (tools/make_release.py) and removes
#        any old release.sig: the package is "Unofficial build" until signed
#   bash launcher/tools/sign_release.sh sign APP_ROOT
#        signs that release.txt with the secret key into release.sig (raw 64-byte
#        Ed25519) and checks it with the public key compiled into the launcher
#        (src/bl_release_key.h); the key's public half must be that key
#   bash launcher/tools/sign_release.sh check APP_ROOT
#        only the check
# APP_ROOT: a package-inputs folder or a staged package tree (the PKG's /app0).
# Key: ~/.jkflow-keys/release.key (JKFLOW_RELEASE_KEY overrides). It never goes in
# the repo or OneDrive. A passphrase-protected key asks for it here.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
key="${JKFLOW_RELEASE_KEY:-$HOME/.jkflow-keys/release.key}"
pkh="${JKFLOW_RELEASE_PUBKEY_H:-$here/../src/bl_release_key.h}"   # the override is for tests only
die() { echo "sign_release: $*" >&2; exit 1; }
phase="${1:-}"; root="${2:-}"
[ -n "$phase" ] && [ -d "$root" ] || { sed -n 5,18p "$0"; exit 2; }
txt="$root/jkflow-files/release.txt"
sig="$root/jkflow-files/release.sig"

pub_pem() {   # the public key of bl_release_key.h as PEM, on stdout
    local hex
    hex=$(grep -o '0x[0-9a-fA-F][0-9a-fA-F]' "$pkh" | sed 's/0x//' | tr -d '\n')
    [ ${#hex} = 64 ] || die "no 32-byte public key in $pkh"
    echo "-----BEGIN PUBLIC KEY-----"
    printf '%s' "302a300506032b6570032100$hex" | xxd -r -p | base64 -w0; echo
    echo "-----END PUBLIC KEY-----"
}

check() {
    [ -f "$txt" ] && [ -f "$sig" ] || die "no $txt or $sig"
    [ "$(stat -L -c %s "$sig")" = 64 ] || die "release.sig is not 64 bytes"
    local p; p=$(mktemp); pub_pem > "$p"
    if ! openssl pkeyutl -verify -pubin -inkey "$p" -rawin -in "$txt" -sigfile "$sig" >/dev/null 2>&1; then
        rm -f "$p"; die "release.sig does not verify with src/bl_release_key.h"
    fi
    rm -f "$p"
    # every listed file is there at its hash (what the launcher checks)
    (cd "$root" && tail -n +3 "$txt" | sha256sum -c --quiet -) || die "a listed file differs from release.txt"
    echo "signature verified: $(($(wc -l < "$txt") - 2)) files, Official Build"
}

case "$phase" in
list)
    build="${3:-}"; [ -n "$build" ] || die "list needs a BUILD_ID"
    python3 -I "$here/make_release.py" "$root" "$build"
    ;;
sign)
    [ -f "$key" ] || die "no key at $key"
    [ -f "$txt" ] || die "no $txt (run: sign_release.sh list first)"
    mine=$(openssl pkey -in "$key" -pubout 2>/dev/null) || die "cannot read $key"
    [ "$mine" = "$(pub_pem)" ] || die "$key is not the key of src/bl_release_key.h"
    openssl pkeyutl -sign -inkey "$key" -rawin -in "$txt" -out "$sig"
    check
    ;;
check) check ;;
*) sed -n 5,18p "$0"; exit 2 ;;
esac
