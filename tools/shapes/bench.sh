#!/bin/bash
# Two builds of the game measured by turns, so that whatever else runs on the card weighs on both alike.
#   bash tools/shapes/bench.sh <old.exe> <new.exe> [rounds, 2]
# Lifts the game's own load limit for these short runs and waits for a card that is nearly idle
# before each: FREE megabytes, 6000, at most BUSY percent, 20. Results in build_shapes/bench/.
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; old=$root/$1; new=$root/$2; out=$root/build_shapes/bench; mkdir -p "$out"; run=$out/run_$$; mkdir -p "$run"
cmd //c mklink //J "$(cygpath -w "$run/assets")" "$(cygpath -w "$root/assets")" >/dev/null
trap 'cd "$root"; cmd //c rmdir "$(cygpath -w "$run/assets")"; rm -rf "$run"' EXIT
cd "$run" || exit 1
end=$((SECONDS + ${WAIT:-2400}))
for r in $(seq "${3:-2}"); do
    for place in ${PLACES:-row:-560,1.7,-801,-450,3,-801 drive:702,1.7,-396,712,2.2,-372}; do
        for who in old new; do
            calm=0
            while [ $calm -lt 2 ]; do
                IFS=', ' read -r busy _ free _ < <(nvidia-smi --query-gpu=utilization.gpu,memory.free --format=csv,noheader)
                [ "${busy:-100}" -le "${BUSY:-20}" ] && [ "${free:-0}" -ge "${FREE:-6000}" ] && calm=$((calm + 1)) || calm=0
                [ $SECONDS -gt $end ] && { echo "the card stays busy: $busy %, $free MB free"; exit 2; }
                sleep 2
            done
            rm -f bench.txt gfx_profile.txt
            PM_FULL_LOAD=1 PM_GFX_PROFILE=1 timeout 200 "${!who}" -newyork -clear -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -novsync -hour 13 -bench "${FRAMES:-500}" -cam "${place#*:}" > run.log 2>&1
            cp bench.txt "$out/${place%%:*}_${who}_$r.txt" 2>/dev/null || { echo "$place $who: no result"; tail -3 run.log; continue; }
            cat gfx_profile.txt >> "$out/${place%%:*}_${who}_$r.txt" 2>/dev/null
            echo "${place%%:*} $who $r: $(grep -ahE '^(median_ms|gpu_ms|draws|vertices_mib|indices_mib|ray_structures_mib|driver_usage_peak_mib) ' "$out/${place%%:*}_${who}_$r.txt" | tr '\n' ';')"
        done
    done
done
