#!/usr/bin/env bash
# build.sh host    build/host/myg80 (pictures and tests, no car needed)
# build.sh target  build/myg80/ (the app folder for the car) and dist/myg80-<version>.g80pkg
# Needs g80-platform (G80_PLATFORM=<path>), clang, lld, llvm, cairo, freetype, python3 + Pillow, and NanumGothic.
set -euo pipefail
D="$(cd "$(dirname "$0")" && pwd)"
P="${G80_PLATFORM:-$D/../../g80-platform}"
NANUM="${NANUM_DIR:-/usr/share/fonts/truetype/nanum}"
source "$P/tools/toolchain.sh"
fonts() {
    mkdir -p "$1"
    cp "$NANUM/NanumGothic.ttf" "$1/HDR.ttf"
    cp "$NANUM/NanumGothicBold.ttf" "$1/HDB.ttf"
}
case "${1:-host}" in
host)
    "$P/sdk/c/build.sh" host >/dev/null
    mkdir -p "$D/build/host"
    hcc -o "$D/build/host/myg80" "$D/myg80.c" $("$P/sdk/c/flags.sh" host-cflags) $("$P/sdk/c/flags.sh" host-libs)
    fonts "$D/build/host/data/fonts" ;;
target)
    O="$D/build/myg80"; V="$(cat "$D/VERSION")"
    "$P/sdk/c/build.sh" target >/dev/null
    rm -rf "$O"; mkdir -p "$O/bin" "$O/data" "$D/dist"
    xcc -c "$D/myg80.c" $("$P/sdk/c/flags.sh" target-cflags) -o "$D/build/myg80.o"
    xlink "$O/bin/myg80" "$D/build/myg80.o" "$("$P/sdk/c/flags.sh" target-lib)" -- $("$P/sdk/c/flags.sh" target-xlibs)
    fonts "$O/data/fonts"
    cp "$D/FONT-LICENSE.txt" "$O/data/fonts/LICENSE.txt"
    python3 "$D/make_icon.py" "$O/data/icon.png"
    cp "$D/app.json" "$O/"
    PYTHONPATH="$P/g80card" python3 -m g80card pack-app "$O" "$D/dist/myg80-$V.g80pkg" --version "$V" --media sd,usb --cars DH.USA.SOP.10.031
    PYTHONPATH="$P/g80card" python3 -m g80card check "$D/dist/myg80-$V.g80pkg" ;;
*) echo "usage: build.sh host|target" >&2; exit 2 ;;
esac
