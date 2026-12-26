#!/bin/bash
# Make the Mac app in Packaged/<Config>/ALTITUDE.app. Usage: Tools/package.sh [Development|Shipping]
R="$(cd "$(dirname "$0")/.." && pwd)"; UE="${UE_ROOT:-$(cat "$R/.ue_root" 2>/dev/null)}"; C="${1:-Development}"; mkdir -p "$R/Saved/Logs"
"$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$R/Altitude.uproject" -noP4 -platform=Mac -clientconfig=$C -build -cook -stage -pak -unattended -utf8output -nodebuginfo > "$R/Saved/Logs/package.log" 2>&1 || { grep -E "Error:|error:|ERROR" "$R/Saved/Logs/package.log" | sort -u | head -20; exit 1; }
O="$R/Packaged/$C"; mkdir -p "$O"; A=$(ls -d "$R"/Saved/StagedBuilds/Mac/Altitude*.app | head -1); rm -rf "$O/ALTITUDE.app"; ditto "$A" "$O/ALTITUDE.app" && codesign --verify --deep "$O/ALTITUDE.app" && du -sh "$O/ALTITUDE.app"
