#!/bin/bash
# Press every key, button, stick and the mouse on both drones, through the real window. Usage: Tools/keys.sh [app]   With "app" it tests the packaged game instead of the source.
# Missions 0 to 6 in menu order, 0g is the gun drone in free flight, menus is every page with keys, gamepad and mouse. ONLY="menus 0g" runs just those. Table: Saved/Keys/results.txt
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; O="$R/Saved/Keys"; mkdir -p "$O"; rm -f "$O"/*.txt "$O"/*.log
one() { local L="$O/$1.log"; local A=(-game); [ "$2" = app ] && { B=$(ls "$R/Packaged/${CONFIG:-Development}/ALTITUDE.app/Contents/MacOS/"* | head -1); A=("$B"); } || A=("$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$R/Altitude.uproject" -game)
	"${A[@]}" -windowed -ResX=640 -ResY=360 -RenderOffscreen -ForceRes -nosplash -nosound -unattended -UseFixedTimeStep -FPS=30 -AltQuality=0 -AltTest=$([ "$1" = menus ] && echo menus || echo keys$1) -stdout -FullStdOutLogOutput > "$L" 2>&1 & local G=$!; ( sleep "${LIMIT:-200}"; kill $G ) 2>/dev/null & local W=$!; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null
	grep -q "ALTTEST done" "$L" || echo "FAIL keys$1 did not finish" >> "$O/results.txt"; grep -E "ALTTEST (PASS|FAIL)" "$L" | sed 's/.*ALTTEST //' >> "$O/results.txt"; }
[ -n "$ONLY" ] && { for K in $ONLY; do one $K "$1" & done; wait; } 2>/dev/null || for P in "menus 0" "0g 1" "2 3" "4 5" "6"; do for K in $P; do one $K "$1" & done; wait; done 2>/dev/null
echo "PASS $(grep -c '^PASS' "$O/results.txt")  FAIL $(grep -c '^FAIL' "$O/results.txt")"; grep '^FAIL' "$O/results.txt"
