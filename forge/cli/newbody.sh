#!/bin/bash
# forge/cli/newbody.sh [out] : the people of lib/anatomy as the game reads them, into <out>/new_man and <out>/new_woman.
#   MAP=1..4 ours, scan, photo, mix (docs/anatomy/maps.md); WHO="man"; SET="-set muscle=120". Build first: forge\build.bat anatomy_skin
cd "$(dirname "$0")/../.."; R=$PWD; O=$(realpath -m "${1:-assets/character}"); MAP=${MAP:-4}
for s in ${WHO:-man woman}; do ( T=$R/build/forge/newbody/$s$MAP; mkdir -p "$T"; cd "$T"; F=0; [ $s = woman ] && F=1
  "$R/build/forge/forge_anatomy_skin.exe" -export -set game=1 -set map=$MAP -set female=$F $SET > out.txt 2>&1 || { echo "$s: export failed"; tail -3 out.txt; exit 1; }
  for p in body head; do D=tex_anatomy_skin; [ $p = head ] && D=tex_anatomy_skin_head; node "$(cygpath -w "$R/forge/cli/pack.js")" $D "$(cygpath -w "$O/new_$s/$p")" resident_${p}_ > pack_$p.txt & done; wait
  cp anatomy_skin.mesh "$O/new_$s/resident.mesh"; echo "$s: $(grep -E 'lod 0|ppm|exported' forge.log | tr '\n' ' ')" ) & done; wait; du -sm "$O"/new_*
