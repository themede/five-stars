#!/bin/bash
# Photographs the light of New York from fixed places, before and after a change.
#   bash tools/light/shots.sh <folder with person.exe> <out> <wet|dry> [flags ...]
# Every view of a set is taken in one run: loading the district is most of the cost.
# Waits for room on the graphics card first (FREE megabytes, 5000), at most WAIT seconds.
# RT="off high" takes every view once with each of these ray tracing presets.
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; exe=$1; out=$2; set=$3; shift 3
wet="avenue=-51,1.9,-120,-62,12,-400@21.3 corner=-44,1.8,-70,-90,7,-100@21.3 marquee=-58,1.7,-76,-72,4.5,-67@21.3"
dry="street=60,1.7,-164,100,9,-150@15 low=-51,1.9,-120,-62,12,-400@17.6 night=-51,1.9,-120,-62,12,-400@22"
case $set in wet) views=$wet; sky=-rain ;; dry) views=$dry; sky=-clear ;; *) echo "wet or dry"; exit 1 ;; esac
[ -n "$ONLY" ] && views=$(for v in $views; do case " $ONLY " in *" ${v%%=*} "*) echo "$v" ;; esac; done)
cam=; names=()
for v in $views; do for r in ${RT:-_}; do
    [ "$r" = _ ] && { cam="$cam;${v#*=}"; names+=("${v%%=*}"); } || { cam="$cam;${v#*=}#$r"; names+=("${v%%=*}_$r"); }
done; done
d=$root/build_light/shots/$out; mkdir -p "$d/run_$set"; cd "$d/run_$set" || exit 1
[ -e assets ] || cmd //c mklink //J assets "$(cygpath -w "$root/build_light/assets")" >/dev/null
rm -f ./*.bmp crash.txt
end=$((SECONDS + ${WAIT:-1800}))
while free=$(nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits | head -1); [ "${free:-0}" -lt "${FREE:-5000}" ]; do
    [ $SECONDS -gt $end ] && { echo "no room on the card: $free MB free"; exit 2; }
    sleep 4
done
from=$SECONDS
timeout ${T:-420} "$root/$exe/person.exe" -newyork $sky -nohud -afoot -quality ultra -nodof -res 1600x900 -shot ${AT:-3} -cam "${cam#;}" "$@"; rc=$?
printf '%s\n' "${names[@]}" > names.txt
powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$n=@(Get-Content names.txt); \$i=0; Get-ChildItem *.bmp | Sort-Object Name | % { \$p=[System.Drawing.Image]::FromFile(\$_.FullName); if (\$i -lt \$n.Count) { \$p.Save('$(cygpath -m "$d")/'+\$n[\$i]+'.png','Png') }; \$p.Dispose(); ++\$i }"
rm -f ./*.bmp; [ -f crash.txt ] && cat crash.txt
echo "$out $set: exit $rc, $((SECONDS - from)) s, $(ls "$d"/*.png 2>/dev/null | wc -l) pictures in $d"
