#!/bin/bash
# Photograph the level from the ten fixed camera spots used for before/after pictures. Usage: [MAP=L_Archipelago3] [VIEWS="x:y:z:tx:ty:tz;..."] Tools/views.sh folder-name   Pictures go to Saved/Rock/<folder-name>.
cd "$(dirname "$0")/.." || exit 1; O="Saved/Rock/$1"; mkdir -p "$O"; rm -f "$O"/view_*.png
V="${VIEWS:--1900:-900:380:300:200:60;-620:-820:330:600:300:120;900:-300:420:1750:850:250;2100:-900:300:2650:-550:260;-500:-1300:700:1500:300:0;1300:-1310:-40:1380:-1375:-66;-250:-900:240:-100:-420:190;600:1500:260:-300:2300:120;2900:900:260:3700:1750:60;-1480:-290:78:-1420:-200:58}"
LIMIT=${LIMIT:-150} Tools/play.sh -RenderOffscreen -ForceRes -AltQuality=${Q:-2} -AltTest=views "-AltViews=$V" | tail -3; mv Saved/AltTests/view_*.png "$O"/
