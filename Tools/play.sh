#!/bin/bash
# Play the game from source. Usage: Tools/play.sh [extra Unreal arguments]
# The first version of the world: MAP=L_Archipelago Tools/play.sh
# Scripted test flight: Tools/play.sh -AltTest=fly      Limit in seconds: LIMIT=90
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; mkdir -p "$R/Saved/Logs"; L="$R/Saved/Logs/play.log"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$R/Altitude.uproject" ${MAP:+/Game/Maps/$MAP} -game -windowed -ResX=${RESX:-1920} -ResY=${RESY:-1080} -nosplash -stdout -FullStdOutLogOutput "$@" > "$L" 2>&1 &
G=$!; if [ -n "$LIMIT" ]; then ( sleep "$LIMIT"; kill $G 2>/dev/null && echo "stopped at the ${LIMIT}s limit" ) 2>/dev/null & W=$!; disown $W 2>/dev/null; fi
wait $G; [ -n "$W" ] && { pkill -P $W 2>/dev/null; kill $W 2>/dev/null; }
grep -E "ALTTEST|LogAlt:|Fatal|Assertion|Ensure condition" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//' | awk '!s[$0]++' | cut -c1-260 | head -60
if [[ " $* " == *" -AltTest="* ]] && ! grep -q "ALTTEST done" "$L"; then echo "ALTTEST DID NOT FINISH: count this run as FAILED"; exit 1; fi
