#!/bin/bash
# shot.sh <name> <flags ...> : runs a copy of build_city/person.exe in build_shot/<name> and turns its
# pictures into PNG (960 x 540). Seconds it may take: T, 200. Example:
#   bash tools/city/shot.sh square -newyork -at 0,0,0,90 -afoot -clear -nodof -hour 13 -shot 8
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; name=$1; shift; d=$root/build_shot/$name; mkdir -p "$d"
share=${CITY_ASSETS:-/c/projects/person/.claude/worktrees/ny-merge/build_run/assets}
[ -e "$d/assets" ] || cmd //c mklink //J "$(cygpath -w "$d/assets")" "$(cygpath -w "$share")" >/dev/null
cp build_city/person.exe build_shot/city_look.exe
cd "$d" || exit 1; rm -f *.bmp *.png crash.txt
timeout ${T:-200} "$root/build_shot/city_look.exe" "$@"; rc=$?
ls *.bmp >/dev/null 2>&1 && powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; Get-ChildItem *.bmp | % { \$i=[System.Drawing.Image]::FromFile(\$_.FullName); \$b=New-Object System.Drawing.Bitmap(\$i,960,540); \$b.Save((\$_.BaseName+'.png'),'Png'); \$b.Dispose(); \$i.Dispose() }" && rm -f *.bmp
[ -f crash.txt ] && cat crash.txt
echo "$name rc=$rc $(ls -d $d/*.png 2>/dev/null)"
