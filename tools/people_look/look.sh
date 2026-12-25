#!/bin/bash
# tools/people_look/look.sh <name> [export] [views] : photograph the residents in the game's light.
#   "export" first remakes them from the citizen recipe into build_people/exp (assets/ is not touched);
#   WHO=man,woman limits it, PEOPLE=<dir> looks at another export (assets/character = the shipped one).
# Pictures: build_people/<name>/sheet.png and one PNG per view.
cd "$(dirname "$0")/../.."; R=$PWD; W=$R/build_people; N=${1:?name}; O=$W/$N; mkdir -p "$O"
WHO=${WHO:-man,woman}
if [ "$2" = export ]; then shift
  for s in ${WHO//,/ }; do ( D=$W/exp/$s; mkdir -p "$D/body" "$D/head"; cd "$D"
    F=0; [[ $s == *woman ]] && F=1; P=0; [[ $s == ped* ]] && P=1
    "$R/build/forge/forge_citizen.exe" -export -set female=$F -set base=0 -set pedestrian=$P $SET > out.txt 2>&1 || { echo "$s: export failed"; tail -3 out.txt; }
    grep -E "pieces|ppm" forge.log
    for m in Color NormalDX Roughness Metallic AmbientOcclusion; do mv -f tex_citizen/citizen_$m.png body/resident_body_$m.png; mv -f tex_citizen_head/citizen_head_$m.png head/resident_head_$m.png; done; mv -f citizen.mesh resident.mesh ) & done; wait; fi
"$W/people_view.exe" "$(cygpath -w "${PEOPLE:-$W/exp}")" "$(cygpath -w "$O")" "$WHO" "${2:-front,quarter,side,back,eyes,bust,body}"
