#!/bin/bash
# Build the third level (L_Archipelago3) again from the second one. Usage: Tools/world3.sh [few]
# Unreal cannot replace a level it has just deleted, so the old copy is removed here first. It holds nothing that map_world3.py does not make.
cd "$(dirname "$0")/.." || exit 1; rm -f Content/Maps/L_Archipelago3.umap; LIMIT=${LIMIT:-280} Tools/ue_python.sh "Tools/Unreal/map_world3.py $*"
