#!/bin/bash
# Files from Fab are not in Git: their licence lets the game use them, not share them as files. This keeps track of them.
# Usage: Tools/fab.sh list            write ArtSource/Fab/files.txt from what is on this computer
#        Tools/fab.sh check           say which listed files are missing here
#        Tools/fab.sh copy <folder>   copy them to a folder or drive, to carry to your own Windows PC (package.ps1 -Fab <folder>)
cd "$(dirname "$0")/.." || exit 1; L=ArtSource/Fab/files.txt; D="MS CustomAssets Smart Materials Textures MSPresets Fab"
case "$1" in
list) mkdir -p ArtSource/Fab; { echo "# size in bytes and path of every Fab file the game uses. Made by Tools/fab.sh list. Sources and licences are in ASSETS.md"; for d in $D; do [ -d "Content/$d" ] && find "Content/$d" -type f ! -name .DS_Store -print0 | xargs -0 stat -f '%z %N'; done | LC_ALL=C sort -k2; } > "$L"; grep -vc '^#' "$L" | sed 's/$/ files listed/';;
check) N=0; M=0; while read -r s f; do [ "$s" = "#" ] && continue; N=$((N+1)); [ -f "$f" ] || { M=$((M+1)); [ $M -le 5 ] && echo "missing $f"; }; done < "$L"; echo "$((N-M)) of $N Fab files are here"; [ $M = 0 ];;
copy) [ -n "$2" ] || { echo "Say where to"; exit 1; }; mkdir -p "$2"; for d in $D; do [ -d "Content/$d" ] && ditto "Content/$d" "$2/$d"; done; du -sh "$2";;
*) sed -n '2,6p' "$0"; exit 1;;
esac
