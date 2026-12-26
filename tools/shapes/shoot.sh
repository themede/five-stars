#!/bin/bash
# Photographs the small shapes of New York from the places in views.txt, before and after a change.
#   bash tools/shapes/shoot.sh <out> [name ...]     pictures in build_shapes/<out>/<name>.jpg
# EXE (build/person.exe), VIEWS (tools/shapes/views.txt), HOUR 13, SKY -clear, MORE extra switches.
# The places are taken in starts of twelve: one start loads for a minute, a place takes seconds.
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; out=$root/build_shapes/$1; shift; run=$out/run_$$; mkdir -p "$run"; exe=$root/${EXE:-build/person.exe}
cmd //c mklink //J "$(cygpath -w "$run/assets")" "$(cygpath -w "$root/assets")" >/dev/null
trap 'cd "$root"; cmd //c rmdir "$(cygpath -w "$run/assets")"; rm -rf "$run"' EXIT          # the link first, or the assets go with it
rows=$(grep -v '^#' "${VIEWS:-tools/shapes/views.txt}" | awk 'NF>1')
[ $# -gt 0 ] && rows=$(for n in "$@"; do echo "$rows" | awk -v n="$n" '$1==n'; done)
cd "$run" || exit 1
echo "$rows" | split -l "${LOT:-12}" - lot_
for lot in lot_*; do
    rm -f ./*.bmp crash.txt
    end=$((SECONDS + ${WAIT:-900}))
    while :; do                                   # room on the card, and the limits of CLAUDE.md
        free=$(nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits | head -1)
        now=$(powershell -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$root/tools/load/cap.ps1")" -Show | tr '\r\n' '  ')
        cpu=$(sed -n 's/.*processor \([0-9]*\)%.*/\1/p' <<<"$now"); gpu=$(sed -n 's/.*card \([0-9]*\)%.*/\1/p' <<<"$now")
        [ "${free:-0}" -ge "${FREE:-5000}" ] && [ "${cpu:-0}" -lt 75 ] && [ "${gpu:-0}" -lt 60 ] && break
        [ $SECONDS -gt $end ] && { echo "no room: $free MB, $now"; exit 2; }
        sleep 4
    done
    from=$SECONDS; cam=$(awk '{printf "%s%s", (NR>1?";":""), $2}' "$lot")

    timeout "${T:-280}" "$exe" -newyork ${SKY:--clear} -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -hz 15 -hour "${HOUR:-13}" -shot "${AT:-3}" $MORE -cam "$cam"; rc=$?
    awk '{print $1}' "$lot" > names.txt
    powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$j=[System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders()|?{\$_.MimeType -eq 'image/jpeg'}; \$q=New-Object System.Drawing.Imaging.EncoderParameters(1); \$q.Param[0]=New-Object System.Drawing.Imaging.EncoderParameter([System.Drawing.Imaging.Encoder]::Quality,[long]93); \$n=@(Get-Content names.txt); \$i=0; Get-ChildItem *.bmp | Sort-Object Name | % { \$p=[System.Drawing.Image]::FromFile(\$_.FullName); if (\$i -lt \$n.Count) { \$p.Save('$(cygpath -m "$out")/'+\$n[\$i]+'.jpg',\$j,\$q) }; \$p.Dispose(); ++\$i }"
    [ -f crash.txt ] && head -5 crash.txt
    echo "$lot: exit $rc, $((SECONDS - from)) s, $(ls ./*.bmp 2>/dev/null | wc -l) of $(wc -l < names.txt) pictures"
    rm -f ./*.bmp
done

