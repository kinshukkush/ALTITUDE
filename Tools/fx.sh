#!/bin/bash
# Rebuild the Niagara effects. Unreal cannot delete and remake them in one session, so the old generated files go first.
R="$(cd "$(dirname "$0")/.." && pwd)"; A="$*"; for n in ${A:-NS_Impact NS_Trail NS_Sparks NS_Snow NS_Beacon NS_Waterfall}; do rm -f "$R/Content/FX/$n.uasset"; done; LIMIT=${LIMIT:-150} "$R/Tools/ue_python.sh" "Tools/Unreal/fx.py${A:+ $A}"
