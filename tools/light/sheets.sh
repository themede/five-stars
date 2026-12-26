#!/bin/bash
# Lays the pictures of shots.sh side by side: before, now, now with rays.
#   bash tools/light/sheets.sh <before> <after> <folder for the sheets>
cd "$(dirname "$0")/../.." || exit 1
b=build_light/shots/$1; a=build_light/shots/$2; to=$3; mkdir -p "$to"
for f in "$a"/*_high.png; do
    v=$(basename "$f" _high.png)
    [ -f "$b/$v.png" ] && [ -f "$a/${v}_off.png" ] || continue
    powershell -NoProfile -ExecutionPolicy Bypass -Command "& tools/city_look/sheet.ps1 -Out '$to/$v.jpg' -Cols 3 -W 1066 -Pictures '$b/$v.png','$a/${v}_off.png','$f' -Captions 'before','now, without rays','now, with rays'"
    echo "$to/$v.jpg"
done
