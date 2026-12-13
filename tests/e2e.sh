#!/usr/bin/env bash
# The launcher against four fake game folders: scripted keys walk the real menu, a stub .exe stands in for each
# game's executable, and a dropped folder is matched to its game.
#
#   bash tests/run.sh          (builds the launcher, runs this)
set -u
cd "$(dirname "$0")/.." || exit 1
ZIG=${ZIG:-zig}
OUT=build/tests/e2e
fail=0
bad() { echo "FAILED: $1"; fail=1; }

[ -f build/sh-pc.exe ] || { echo "build/sh-pc.exe is missing: run build/build-win.sh first"; exit 1; }
[ -f dist/SDL2.dll ] || { echo "dist/SDL2.dll is missing: the launcher opens its window with it"; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT/home" "$OUT/g3" "$OUT/g4" "$OUT/empty"
"$ZIG" cc -target x86_64-windows-gnu -O1 tests/stub_game.c -o "$OUT/g3/sh3-pc-launcher.exe" || exit 1
cp "$OUT/g3/sh3-pc-launcher.exe" "$OUT/g4/SILENT HILL 4.exe"
cp build/sh-pc.exe "$OUT/home/"
cp dist/SDL2.dll "$OUT/home/"

winpath() { (cd "$1" && { pwd -W 2>/dev/null || pwd; } | sed 's#/#\\#g'); }
g3=$(winpath "$OUT/g3")
g4=$(winpath "$OUT/g4")
empty=$(winpath "$OUT/empty")
printf '# written by the launcher\nlast=2\nsh3_dir=%s\n' "$g3" > "$OUT/home/sh-pc.ini"

# 1: the row saved last (Silent Hill 3) is selected and Return starts the port's launcher, which the stub stands
# in for. Escape at 3 s closes the launcher once the game has ended, and the run has to exit 0.
( cd "$OUT/home" && SHPC_KEYS="1:Return,3:Escape" SHPC_LOG=1 timeout -s KILL 30 ./sh-pc.exe > run1.log 2>&1 )
code=$?
[ "$code" = 0 ] || bad "the launcher exited $code; expected 0 after Escape"
grep -q "sh3: ready: sh3-pc-launcher.exe" "$OUT/home/run1.log" || bad "the sh3 row does not say what it found"
grep -q "sh1: no folder yet" "$OUT/home/run1.log" || bad "an unset row does not say so"
grep -q "play: started sh3-pc-launcher.exe in " "$OUT/home/run1.log" || bad "Return did not start the sh3 port"
grep -q "play: sh3-pc-launcher.exe ended (0)" "$OUT/home/run1.log" || bad "the launcher did not see the game end"
[ -f "$OUT/g3/stub-ran.txt" ] || bad "the stub game did not run in its own folder"

# 2: a dropped folder is matched by the executable inside it, not by the selected row, and the row moves to it.
printf '# written by the launcher\nlast=3\nsh3_dir=%s\n' "$g3" > "$OUT/home/sh-pc.ini"
( cd "$OUT/home" && SHPC_DROP="$g4" SHPC_KEYS="1.5:Return,3:Escape" SHPC_LOG=1 timeout -s KILL 30 ./sh-pc.exe \
    > run2.log 2>&1 )
[ $? = 0 ] || bad "the dropped-folder run did not exit 0"
grep -q "found Silent Hill 4: The Room in " "$OUT/home/run2.log" || bad "the dropped folder was not identified as SH4"
grep -q "play: started SILENT HILL 4.exe in " "$OUT/home/run2.log" || bad "the dropped game was not started"
[ -f "$OUT/g4/stub-ran.txt" ] || bad "the dropped game's stub did not run"
grep -q "sh4_dir=" "$OUT/home/sh-pc.ini" || bad "the dropped folder was not saved to sh-pc.ini"

# 3: a row whose folder holds no executable says so instead of starting something.
printf '# written by the launcher\nlast=1\nsh2_dir=%s\n' "$empty" > "$OUT/home/sh-pc.ini"
( cd "$OUT/home" && SHPC_KEYS="1:Return,2.5:Escape" SHPC_LOG=1 timeout -s KILL 30 ./sh-pc.exe > run3.log 2>&1 )
[ $? = 0 ] || bad "the empty-folder run did not exit 0"
grep -q "play: Silent Hill 2 - no game exe in that folder" "$OUT/home/run3.log" \
    || bad "a folder with no exe was not reported"
grep -q "play: started" "$OUT/home/run3.log" && bad "a folder with no exe started something"

# 4: Escape alone closes the launcher and the selection is kept.
printf '# written by the launcher\nlast=1\n' > "$OUT/home/sh-pc.ini"
( cd "$OUT/home" && SHPC_KEYS="1:Down,1.5:Down,2:Escape" SHPC_LOG=1 timeout -s KILL 30 ./sh-pc.exe > run4.log 2>&1 )
[ $? = 0 ] || bad "the Escape run did not exit 0"
grep -q "launcher: closed" "$OUT/home/run4.log" || bad "the launcher did not close on Escape"
grep -q "last=3" "$OUT/home/sh-pc.ini" || bad "the selected row was not saved"

if [ "$fail" = 0 ]; then
    echo "e2e: a row started its port, a dropped folder found its game, an empty folder was reported, Escape closed it"
fi
exit "$fail"
