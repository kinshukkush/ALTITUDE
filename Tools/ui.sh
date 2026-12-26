#!/bin/bash
# Open every page of the game at one window size, check that nothing leaves the screen or overlaps, and photograph each page.
#   Tools/ui.sh [name width height]...    default: 720 1280 720, 1080 1920 1080, mac 3024 1898     Pictures: Saved/AltTests/<name>_*.png
#   APP=1 tests the packaged Development game instead of the source.
cd "$(dirname "$0")/.." || exit 1; UE="${UE_ROOT:-$(cat .ue_root 2>/dev/null)}"; mkdir -p Saved/Logs; [ $# = 0 ] && set -- 720 1280 720 1080 1920 1080 mac 3024 1898
A=("$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Altitude.uproject" -game); [ -n "$APP" ] && A=("$PWD/Packaged/Development/ALTITUDE.app/Contents/MacOS/ALTITUDE"); [ -n "$APP" ] && [ ! -x "${A[0]}" ] && A=("$PWD/Packaged/Development/ALTITUDE.app/Contents/MacOS/$(/bin/ls Packaged/Development/ALTITUDE.app/Contents/MacOS | head -1)")
while [ $# -ge 3 ]; do L="Saved/Logs/ui_$1.log"
  "${A[@]}" -windowed -ResX=$2 -ResY=$3 -RenderOffscreen -ForceRes -nosplash -nosound -unattended -AltFixedSize -AltQuality=${Q:-2} -AltTest=ui -AltName=$1 -stdout -FullStdOutLogOutput > "$L" 2>&1 & G=$!; ( sleep "${LIMIT:-200}"; kill $G ) 2>/dev/null & W=$!; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null
  echo "== $1: $2 x $3"; grep -q "ALTTEST done" "$L" || echo "FAIL $1 did not finish"; grep -oE "(ALTTEST|Title film|Font missing|Picture missing).*" "$L" | grep -v "ALTTEST done"; shift 3; done
