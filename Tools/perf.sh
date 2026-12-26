#!/bin/bash
# True 1080p speed of the packaged app, one run after another with nothing else running. Usage: [T=perf] [Q=2] Tools/perf.sh "label|extra options" ...
cd "$(dirname "$0")/.." || exit 1
for X in "$@"; do printf '%-22s ' "${X%%|*}"; LIMIT=${LIMIT:-80} Tools/app.sh -RenderOffscreen -ForceRes -NoVSync "-ExecCmds=t.MaxFPS 0${CMD:+,$CMD}" -AltTest=${T:-perf} -AltQuality=${Q:-2} ${X#*|} | grep -oE "size=[0-9x]+|avg=[0-9.]+|low1=[0-9.]+|median=[0-9.]+|worst=[0-9.]+|drawn=[0-9]+|FAILED" | tr '\n' ' '; echo; done
