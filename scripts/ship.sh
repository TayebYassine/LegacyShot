#!/usr/bin/env bash
# LegacyShot: build the install media in dist/.
# Needs the setup files (make setup), mtools (mformat, mcopy) and
# xorriso or genisoimage.
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd -- "$SCRIPT_DIR/.." && pwd)
DIST="$ROOT/dist"
FLOPPY_KB=1440

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

die() {
    printf 'error: %s\n' "$*" >&2
    exit 1
}

command -v mformat >/dev/null || die "missing tool: mformat (mtools)"
command -v mcopy >/dev/null || die "missing tool: mcopy (mtools)"
command -v dd >/dev/null || die "missing tool: dd"

VERSION=$(cat "$ROOT/VERSION")
[ -n "$VERSION" ] || die "VERSION is empty"

# The 386 setup: small, for a 486 and older Pentium machines.
setup386_file() {
    local out="$DIST/LegacyShot-$VERSION-setup-386-$1.exe"
    [ -f "$out" ] || die "missing setup: $out (run make setup)"
    echo "$out"
}

# The NSIS setup: the normal Windows installer, with an uninstaller.
nsis_file() {
    local out="$DIST/LegacyShot-$VERSION-setup-$1.exe"
    [ -f "$out" ] || die "missing setup: $out (run make setup)"
    echo "$out"
}

# One 1.44 MB FAT12 floppy. Old Windows reads 8.3 names only.
# SETUP.EXE installs; RUN32.EXE and RUN64.EXE are the bare program, for
# old CPUs where the setup does not start.
make_floppy() {
    local suffix=$1 setup=$2 app=$3 run ima img size text
    ima="$DIST/LegacyShot-$VERSION-floppy-$suffix.ima"
    img="$DIST/LegacyShot-$VERSION-floppy-$suffix.img"
    size=$(( $(stat -c%s "$setup") + $(stat -c%s "$app") ))
    if [ "$size" -gt $((FLOPPY_KB * 1024)) ]; then
        die "the files are too big for a floppy: $suffix"
    fi
    if [ "$suffix" = "x86-32" ]; then
        run=RUN32.EXE
        text="$TMP/FLOPPY32.TXT"
    else
        run=RUN64.EXE
        text="$TMP/FLOPPY64.TXT"
    fi
    rm -f "$ima" "$img"
    dd if=/dev/zero of="$ima" bs=1024 count=$FLOPPY_KB status=none
    mformat -i "$ima" -f 1440 -v LEGACYSHOT ::
    mcopy -i "$ima" "$setup" ::/SETUP.EXE
    mcopy -i "$ima" "$app" "::$run"
    mcopy -i "$ima" "$text" ::/README.TXT
    cp "$ima" "$img"
    echo "$ima"
    echo "$img"
}

# One CD image with both setup files and 8.3 names. Windows 95 ignores
# Joliet, so the short names are the ones that count there.
make_iso() {
    local setup32=$1 setup64=$2 nsis32=$3 nsis64=$4 app32=$5 app64=$6
    local iso stage
    iso="$DIST/LegacyShot-$VERSION-cd.iso"
    stage="$TMP/cd"
    mkdir -p "$stage"
    cp "$setup32" "$stage/SETUP.EXE"
    cp "$setup64" "$stage/SETUP64.EXE"
    cp "$nsis32" "$stage/NSETUP.EXE"
    cp "$nsis64" "$stage/NSETUP64.EXE"
    cp "$app32" "$stage/RUN32.EXE"
    cp "$app64" "$stage/RUN64.EXE"
    cp "$TMP/CD.TXT" "$stage/README.TXT"
    if command -v xorriso >/dev/null; then
        xorriso -as mkisofs -J -joliet-long -r -V LEGACYSHOT \
            -o "$iso" "$stage" >/dev/null
    elif command -v genisoimage >/dev/null; then
        genisoimage -J -joliet-long -r -V LEGACYSHOT -o "$iso" "$stage" \
            >/dev/null
    else
        die "need xorriso or genisoimage"
    fi
    echo "$iso"
}

printf 'LegacyShot %s\n\nSETUP.EXE  Setup for Windows 95 (OSR2 or later), 98, ME, NT 4.0,\n           2000 and XP (32-bit).\nRUN32.EXE  The program alone, with no setup. Copy it to the hard disk\n           and run it.\n' \
    "$VERSION" >"$TMP/FLOPPY32.TXT"

printf 'LegacyShot %s\n\nSETUP.EXE  Setup for Windows XP x64 Edition.\nRUN64.EXE  The program alone, with no setup. Copy it to the hard disk\n           and run it.\n' \
    "$VERSION" >"$TMP/FLOPPY64.TXT"

printf 'LegacyShot %s\n\nTwo setups are on this CD.\n\nNSETUP.EXE     The normal setup, with an uninstaller. Use this on a\n               Pentium or newer CPU, Windows 95 (OSR2 or later), 98,\n               ME, NT 4.0, 2000 and XP (32-bit).\nNSETUP64.EXE   The normal setup for Windows XP x64 Edition.\n\nSETUP.EXE      A small setup for old machines: a 486 or an early\n               Pentium, Windows 95 (OSR2 or later), 98, ME, NT 4.0,\n               2000 and XP (32-bit). The program is inside this file.\nSETUP64.EXE    The small setup for Windows XP x64 Edition.\n\nRUN32.EXE      The 32-bit program alone, with no setup.\nRUN64.EXE      The 64-bit program alone, with no setup.\n\nIf a setup does not start, copy RUN32.EXE or RUN64.EXE to the hard\ndisk and rename it to LegacyShot.exe.\n' \
    "$VERSION" >"$TMP/CD.TXT"

APP32="$DIST/LegacyShot-$VERSION-x86-32.exe"
APP64="$DIST/LegacyShot-$VERSION-x86-64.exe"
[ -f "$APP32" ] || die "missing build: $APP32 (run make all)"
[ -f "$APP64" ] || die "missing build: $APP64 (run make all)"

if [ ! -f "$DIST/LegacyShot-$VERSION-setup-386-x86-32.exe" ] ||
    [ ! -f "$DIST/LegacyShot-$VERSION-setup-386-x86-64.exe" ] ||
    [ ! -f "$DIST/LegacyShot-$VERSION-setup-x86-32.exe" ] ||
    [ ! -f "$DIST/LegacyShot-$VERSION-setup-x86-64.exe" ]; then
    make -C "$ROOT" --no-print-directory setup >/dev/null ||
        die "could not build the setup files (run make setup)"
fi

SETUP32=$(setup386_file x86-32)
SETUP64=$(setup386_file x86-64)
NSIS32=$(nsis_file x86-32)
NSIS64=$(nsis_file x86-64)
echo "$SETUP32"
echo "$SETUP64"
echo "$NSIS32"
echo "$NSIS64"
make_floppy x86-32 "$SETUP32" "$APP32"
make_floppy x86-64 "$SETUP64" "$APP64"
make_iso "$SETUP32" "$SETUP64" "$NSIS32" "$NSIS64" "$APP32" "$APP64"
