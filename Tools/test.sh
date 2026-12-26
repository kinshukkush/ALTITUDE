#!/bin/bash
# Run the automatic tests without opening a window. Usage: Tools/test.sh [filter]   Default: Altitude
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; mkdir -p "$R/Saved/Logs"; L="$R/Saved/Logs/autotest.log"
"$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$R/Altitude.uproject" -ExecCmds="Automation RunTests ${1:-Altitude};Quit" -unattended -nullrhi -nosplash -nosound -stdout -FullStdOutLogOutput > "$L" 2>&1
grep -E "Test Completed|LogAutomationController: (Error|Info|Display: [a-z])|No automation tests matched|Fatal|Assertion" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-240
