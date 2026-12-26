#!/bin/bash
# Regenerate every mountain, planet and boulder. Small ones side by side, big ones alone so memory stays safe.
cd "$(dirname "$0")/../.."; g() { uv run -q --no-project --python 3.12 --with numpy --with scipy --with scikit-image --with numba Tools/Art/mountains.py "$1" 2>&1 | tail -6; }
if [ -n "$1" ]; then for n in "$@"; do g $n; done; exit; fi
g SM_Mtn_Shard; g SM_Mtn_ShardB & g SM_Planet_A & g SM_Planet_B & wait; g SM_Mtn_Spire & g SM_Mtn_Arch & wait; g SM_Mtn_Ridge; g SM_Mtn_Massif
