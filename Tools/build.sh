#!/bin/bash
# Compile on this Mac. Usage: Tools/build.sh [Editor|""]   Set UE_ROOT if Unreal is somewhere else.
set -e; R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"
"$UE/Engine/Build/BatchFiles/Mac/Build.sh" "Altitude${1-Editor}" Mac Development -Project="$R/Altitude.uproject" -WaitMutex
