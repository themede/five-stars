#!/bin/bash
# shot.sh <name> <flags ...> : like tools/city/shot.sh, but the pictures keep every pixel, for looking
# at letters and edges, and EXE may name another build (a "before"). Seconds it may take: T, 200.
#   bash tools/ui/shot.sh foot -newyork -at 0,0,0 -afoot -clear -hour 13 -shot 8
# Several screens in one start: -pause 5 -page 3 -press E@6;E@7 -shotfrom 5.5 -sequence 60 -shot 12
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; name=$1; shift; d=$root/build_shot/ui_$name; mkdir -p "$d"
share=${CITY_ASSETS:-/c/projects/person/.claude/worktrees/ny-merge/build_run/assets}
[ -e "$d/assets" ] || cmd //c mklink //J "$(cygpath -w "$d/assets")" "$(cygpath -w "$share")" >/dev/null
cp "${EXE:-build_city/person.exe}" build_shot/ui_look.exe
cd "$d" || exit 1; rm -f *.bmp *.png crash.txt settings.txt
[ -n "$SETTINGS" ] && printf "$SETTINGS" > settings.txt
timeout ${T:-200} "$root/build_shot/ui_look.exe" "$@"; rc=$?
ls *.bmp >/dev/null 2>&1 && powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; Get-ChildItem *.bmp | % { \$i=[System.Drawing.Image]::FromFile(\$_.FullName); \$i.Save((\$_.BaseName+'.png'),'Png'); \$i.Dispose() }" && rm -f *.bmp
[ -f crash.txt ] && cat crash.txt
echo "$name rc=$rc $(ls -d $d/*.png 2>/dev/null | wc -l) pictures"
