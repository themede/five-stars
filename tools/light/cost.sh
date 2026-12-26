#!/bin/bash
# What the light costs: the old light, signs alone, the light now, rays low and high in turn
# within one run, so that whatever else runs on the card weighs on all alike.
#   bash tools/light/cost.sh <folder with person.exe> <out> [frames, 1200]
# Lifts the game's own load limit (PM_FULL_LOAD) for this one short run, and waits for a
# card that is nearly idle first: FREE megabytes, 6000, and at most BUSY percent, 15.
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; exe=$1; out=$2; frames=${3:-1200}
d=$root/build_light/cost/$out; mkdir -p "$d"; cd "$d" || exit 1
[ -e assets ] || cmd //c mklink //J assets "$(cygpath -w "$root/build_light/assets")" >/dev/null
rm -f bench.txt crash.txt
end=$((SECONDS + ${WAIT:-1800})); calm=0
while [ $calm -lt 3 ]; do
    IFS=', ' read -r busy _ free _ < <(nvidia-smi --query-gpu=utilization.gpu,memory.free --format=csv,noheader)
    [ "${busy:-100}" -le "${BUSY:-15}" ] && [ "${free:-0}" -ge "${FREE:-6000}" ] && calm=$((calm + 1)) || calm=0
    [ $SECONDS -gt $end ] && { echo "the card stays busy: $busy %, $free MB free"; exit 2; }
    sleep 2
done
PM_FULL_LOAD=1 PM_GFX_PROFILE=1 timeout ${T:-420} "$root/$exe/person.exe" -newyork -rain -nohud -afoot -quality ultra -nodof \
    -res 1600x900 -novsync -bench "$frames" -lightcost -hour 21.3 -cam "-51,1.9,-120,-62,12,-400" > run.log 2>&1
echo "exit $?"; grep -E '^(gpu|resolution|light_)' bench.txt; [ ! -f crash.txt ] || cat crash.txt
