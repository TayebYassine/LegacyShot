#!/usr/bin/env bash
# LegacyShot: build the installers from dist/. Needs makensis.
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd -- "$SCRIPT_DIR/.." && pwd)
DIST="$ROOT/dist"
NSI="$ROOT/installer/legacyshot.nsi"

die() {
    printf 'error: %s\n' "$*" >&2
    exit 1
}

command -v makensis >/dev/null || die "missing tool: makensis"
[ -f "$NSI" ] || die "missing script: $NSI"

VERSION=$(cat "$ROOT/VERSION")
[ -n "$VERSION" ] || die "VERSION is empty"

build() {
    local suffix=$1 exe out
    exe="$DIST/LegacyShot-$VERSION-$suffix.exe"
    out="$DIST/LegacyShot-$VERSION-setup-$suffix.exe"
    [ -f "$exe" ] || die "missing build: $exe (run make all)"
    makensis -V2 \
        -DVERSION="$VERSION" \
        -DSUFFIX="$suffix" \
        -DSOURCE="$exe" \
        -DOUT="$out" \
        -DICON="$ROOT/assets/camera.ico" \
        "$NSI" >/dev/null
    [ -f "$out" ] || die "no installer made: $out"
    echo "$out"
}

build x86-32
build x86-64
