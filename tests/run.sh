#!/usr/bin/env bash
# Every check that needs no game: the unit test, then the launcher end to end against fake game folders.
#
#   bash tests/run.sh
#
# ZIG and SDL2_DIR are passed on to build/build-win.sh when it has to build the launcher.
set -u
cd "$(dirname "$0")/.." || exit 1
ZIG=${ZIG:-zig}
OUT=build/tests
fail=0
mkdir -p "$OUT"

say() { printf '\n== %s\n' "$1"; }
bad() { printf 'FAILED: %s\n' "$1"; fail=1; }

say "the launcher (build/build-win.sh)"
if bash build/build-win.sh; then :; else bad "build/build-win.sh"; fi

say "games: finding the four games and sh-pc.ini"
if "$ZIG" cc -O1 -std=gnu11 tests/games_test.c src/games.c src/ini.c -o "$OUT/games_test.exe" &&
    (cd "$OUT" && ./games_test.exe); then :; else bad "games_test"; fi

say "e2e: the menu, the Play path, a dropped folder and Escape"
if bash tests/e2e.sh; then :; else bad "e2e"; fi

printf '\n'
if [ "$fail" = 0 ]; then echo "tests: all passed"; else echo "tests: FAILURES"; fi
exit "$fail"
