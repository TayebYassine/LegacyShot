#!/usr/bin/env bash
# Check the import table of a built exe against the target allow-list.
set -euo pipefail

usage() {
    echo "usage: check_imports.sh <exe> <32|64>"
    exit 2
}

[ $# -eq 2 ] || usage
exe=$1
bits=$2

[ -f "$exe" ] || { echo "missing file: $exe"; exit 1; }

case "$bits" in
32)
    objdump=i686-w64-mingw32-objdump
    want_os=4.0
    want_sub=4.0
    allowed="kernel32.dll user32.dll gdi32.dll advapi32.dll shell32.dll comctl32.dll winmm.dll ole32.dll oleaut32.dll avifil32.dll msvfw32.dll"
    ;;
64)
    objdump=x86_64-w64-mingw32-objdump
    want_os=5.2
    want_sub=5.2
    allowed="kernel32.dll user32.dll gdi32.dll advapi32.dll shell32.dll comctl32.dll winmm.dll ole32.dll oleaut32.dll avifil32.dll msvfw32.dll"
    ;;
*) usage ;;
esac

command -v "$objdump" >/dev/null || { echo "missing tool: $objdump"; exit 1; }

dump=$("$objdump" -p "$exe")
fail=0

os_major=$(printf '%s\n' "$dump" | awk '/MajorOSystemVersion/{print $2}')
os_minor=$(printf '%s\n' "$dump" | awk '/MinorOSystemVersion/{print $2}')
sub_major=$(printf '%s\n' "$dump" | awk '/MajorSubsystemVersion/{print $2}')
sub_minor=$(printf '%s\n' "$dump" | awk '/MinorSubsystemVersion/{print $2}')

if [ "$os_major.$os_minor" != "$want_os" ]; then
    echo "FAIL: OS version is $os_major.$os_minor, want $want_os"
    fail=1
fi
if [ "$sub_major.$sub_minor" != "$want_sub" ]; then
    echo "FAIL: subsystem version is $sub_major.$sub_minor, want $want_sub"
    fail=1
fi

dlls=$(printf '%s\n' "$dump" | awk -F': ' '/DLL Name:/{print tolower($2)}' \
    | sort -u)
for dll in $dlls; do
    ok=0
    for a in $allowed; do
        [ "$dll" = "$a" ] && ok=1
    done
    if [ "$ok" -eq 0 ]; then
        echo "FAIL: import not allowed: $dll"
        fail=1
    fi
done

if [ "$bits" = "32" ]; then
    # Win9x has few W functions. Our 32-bit build must stay ANSI only.
    # Exception: the Watcom CRT startup imports these two. Win95 exports
    # them as stubs, and Watcom lists Win95 as a target.
    allowed_wide="GetCommandLineW GetModuleFileNameW"
    wide=$(printf '%s\n' "$dump" \
        | awk '/^[[:space:]]+[0-9a-f]+[[:space:]]+[0-9]+[[:space:]]+[A-Za-z_]/{print $3}' \
        | grep -E 'W$' | grep -vxE "$(echo "$allowed_wide" | tr ' ' '|')" \
        || true)
    if [ -n "$wide" ]; then
        echo "FAIL: wide-char imports in 32-bit build:"
        printf '%s\n' "$wide"
        fail=1
    fi
fi

if [ "$fail" -ne 0 ]; then
    echo "import check failed: $exe"
    exit 1
fi

echo "import check ok: $exe"
