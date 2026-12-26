#!/bin/bash
# Run the packaged app with test options. Usage: [LIMIT=60] Tools/app.sh -AltTest=perf -AltQuality=2
R="$(cd "$(dirname "$0")/.." && pwd)"; A="$R/Packaged/${CONFIG:-Development}/ALTITUDE.app"; B=$(ls "$A"/Contents/MacOS/* | head -1); mkdir -p "$R/Saved/Logs"; L="$R/Saved/Logs/app.log"
"$B" -windowed -ResX=${RESX:-1920} -ResY=${RESY:-1080} -nosplash -stdout -FullStdOutLogOutput "$@" > "$L" 2>&1 & G=$!; ( sleep "${LIMIT:-60}"; kill $G ) 2>/dev/null & W=$!; disown $W; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null
grep -E "ALTTEST|LogAlt: (Error|Warning)|Fatal|Assertion|Ensure condition" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-260 | head -40
if [[ " $* " == *" -AltTest="* ]] && ! grep -q "ALTTEST done" "$L"; then echo "ALTTEST DID NOT FINISH: count this run as FAILED"; exit 1; fi
