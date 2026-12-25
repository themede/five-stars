#!/bin/bash
# tools/wardrobe/body.sh [out] : the body under the clothes, for both people, into <out>/<who>/body.
cd "$(dirname "$0")/../.."; R=$PWD; O=$(realpath -m "${1:-assets/character/wardrobe}"); T=$R/build_people/bare
for s in ${WHO:-man woman}; do ( mkdir -p "$T/$s" "$O/$s/body"; cd "$T/$s"; F=0; [ $s = woman ] && F=1
  "$R/build/forge/forge_citizen.exe" -export -set female=$F -set base=2 -set pedestrian=0 > out.txt 2>&1 || { echo "$s: export failed"; tail -3 out.txt; exit 1; }
  for m in Color NormalDX Roughness Metallic AmbientOcclusion; do cp tex_citizen/citizen_$m.png "$O/$s/body/resident_body_$m.png"; done
  node "$(cygpath -w "$R/tools/wardrobe/bare.js")" citizen.mesh "$(cygpath -w "$O/$s/body/bare.mesh")"
  node "$(cygpath -w "$R/tools/wardrobe/bodymaps.js")" "$(cygpath -w "$O/$s/body")" citizen.mesh tex_citizen_head/citizen_head_Color.png ) & done; wait
