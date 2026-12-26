#!/bin/bash
# Run an editor Python script. Usage: Tools/ue_python.sh "Tools/Unreal/<script>.py [arguments]"   Stops after LIMIT seconds (default 240).
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; mkdir -p "$R/Saved/Logs"; N="${1##*/}"; L="$R/Saved/Logs/py_$(echo "$N" | tr -c 'A-Za-z0-9_\n' '_').log"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$R/Altitude.uproject" -ExecutePythonScript="$R/$1" -unattended -nosplash -NoLoadStartupPackages -stdout -FullStdOutLogOutput > "$L" 2>&1 & G=$!
( sleep "${LIMIT:-240}"; kill -9 $G 2>/dev/null && echo "STOPPED at the time limit: $1" ) 2>/dev/null & W=$!; disown $W 2>/dev/null; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null
grep -E "ALTPY|LogPython: Error|Traceback|Failed to compile|Assertion|Ensure condition|Fatal" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-300 | head -60
