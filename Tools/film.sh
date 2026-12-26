#!/bin/bash
# Film the title background in the real game and cut it into Content/Movies/title.mp4.
#   Tools/film.sh preview [shots]   small and quick: a sheet of stills in Saved/Film/preview.jpg
#   Tools/film.sh shoot [shots]     full size, one shot at a time, kept as Saved/Film/shot<N>.mov
#   Tools/film.sh cut               join the shots, mix the sound, write the video, its sound and a still
#   Tools/film.sh clip              the menu in use, 36 seconds with its sound, in Saved/Film/menu.mp4
#   Tools/film.sh pictures          the pictures on the mission cards, the weather choice and the Drones page
# Needs ffmpeg.
cd "$(dirname "$0")/.." || exit 1; M="$1"; shift; O=Saved/Film; mkdir -p "$O"; [ $# = 0 ] && set -- 1 2 3 4 5 6 7 8 9
UE="${UE_ROOT:-$(cat .ue_root 2>/dev/null)}"
run() { "$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Altitude.uproject" -game -windowed -ResX=$2 -ResY=$3 -RenderOffscreen -ForceRes -nosplash -nosound -unattended -UseFixedTimeStep -FPS=30 -AltFixedSize -AltQuality=$4 -AltTest=film -AltShot=$1 -AltEvery=$5 -stdout -FullStdOutLogOutput > "$O/shot$1.log" 2>&1 & local G=$!; ( sleep ${LIMIT:-240}; kill $G ) 2>/dev/null & local W=$!; wait $G 2>/dev/null; pkill -P $W 2>/dev/null; kill $W 2>/dev/null; grep -oE "FILM [0-9]+ frames.*" "$O/shot$1.log" | sed "s/^/shot $1: /"; }
case "$M" in
preview) while [ $# -gt 0 ]; do for N in "$1" "$2" "$3"; do [ -n "$N" ] && { run $N 640 360 1 ${EVERY:-24} && ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 640x360 -r 1 -i "$O/shot$N.bgra" -vf "tile=5x2:padding=4" -frames:v 1 -update 1 "$O/p$N.png"; rm -f "$O/shot$N.bgra"; } & done; wait; shift; shift 2>/dev/null; shift 2>/dev/null; done 2>/dev/null ;;
shoot) for N in "$@"; do run $N 2560 1440 2 1; ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 2560x1440 -r 30 -i "$O/shot$N.bgra" -c:v prores_ks -profile:v 2 -pix_fmt yuv422p10le -color_primaries bt709 -color_trc bt709 -colorspace bt709 -vf "scale=out_color_matrix=bt709:out_range=tv" "$O/shot$N.mov" && rm -f "$O/shot$N.bgra"; done ;;
cut) uv run -q --with numpy --with scipy python Tools/Art/film_cut.py "$@" ;;
clip) "$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Altitude.uproject" -game -windowed -ResX=1920 -ResY=1080 -RenderOffscreen -ForceRes -nosplash -nosound -unattended -AltTest=clip -stdout -FullStdOutLogOutput > "$O/clip.log" 2>&1; F=$(grep -oE "FILM [0-9]+ frames of .*" "$O/clip.log"); echo "$F"; N=$(echo "$F" | awk '{print $2}'); S=$(echo "$F" | awk '{print $7}')
  ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r "$(python3 -c "print($N/$S)")" -i "$O/menu.bgra" -ss 6.2 -stream_loop 1 -i ArtSource/Audio/S_Title.wav -i ArtSource/Audio/S_Music.wav -filter_complex "[1:a]volume=0.6[a];[2:a]volume=0.5[b];[a][b]amix=inputs=2:normalize=0,afade=t=in:d=1.5,afade=t=out:st=34:d=2[s]" -map 0:v -map "[s]" -t 36 -r 30 -c:v libx264 -preset slow -crf 24 -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart -map_metadata -1 "$O/menu.mp4" && rm -f "$O/menu.bgra"; du -h "$O/menu.mp4" ;;
pictures) "$UE/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Altitude.uproject" -game -windowed -ResX=1920 -ResY=1080 -RenderOffscreen -ForceRes -nosplash -nosound -unattended -UseFixedTimeStep -FPS=30 -AltFixedSize -AltQuality=2 -AltTest=pics -stdout -FullStdOutLogOutput > "$O/pics.log" 2>&1; grep -oE "PICTURE .*" "$O/pics.log"; mkdir -p Content/UI/Pictures
  for f in Saved/AltTests/pic_*.png; do n=$(basename "$f" .png); ffmpeg -v error -y -i "$f" -vf "scale=1120:-1:flags=lanczos$(case $n in pic_NightRaid) echo ,eq=gamma=1.7:contrast=1.08;; pic_w4) echo ,eq=gamma=1.35;; esac)" -q:v 3 -map_metadata -1 "Content/UI/Pictures/${n#pic_}.jpg"; done; ffmpeg -v error -y -ss 1.3 -i "$O/shot7.mov" -frames:v 1 -vf "scale=1120:-1:flags=lanczos" -q:v 3 -map_metadata -1 Content/UI/Pictures/Collapse.jpg ;;
*) sed -n 2,9p "$0"; exit 1 ;;
esac
