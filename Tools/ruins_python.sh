#!/bin/bash
# Run an editor Python script inside the owner's Dark Ruins project, to read it. Nothing there is saved. Usage: Tools/ruins_python.sh /full/path/script.py
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; mkdir -p "$R/Saved/Logs"; L="$R/Saved/Logs/ruins.log"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$R/DarkRuinsMegascansSample/DarkRuinsMegascansSample.uproject" -ExecutePythonScript="$1" -unattended -nosplash -NoLoadStartupPackages -stdout -FullStdOutLogOutput ${RHI--nullrhi} > "$L" 2>&1 & G=$!
( sleep "${LIMIT:-400}"; kill -9 $G 2>/dev/null && echo "STOPPED at the time limit" ) 2>/dev/null & W=$!; disown $W 2>/dev/null; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null
grep -E "LogPython: (DR|Error)|Traceback|Assertion|Fatal" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-900 | head -80
