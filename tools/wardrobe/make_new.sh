#!/bin/bash
# tools/wardrobe/make_new.sh [out] : every garment for the anatomical bodies (docs/anatomy/game.md), into assets/character/wardrobe_new.
#   Needs forge/cli/newbody.sh first (it writes the stand). ITEMS=a,b only some; WHO="man"; JOBS=6. The fabrics are wardrobe/fabrics.bin.
cd "$(dirname "$0")/../.."; O=${1:-assets/character/wardrobe_new}; J=${JOBS:-6}; L=build/forge/newbody/make; mkdir -p "$O" "$L"; rm -f $L/*.log
for s in ${WHO:-man woman}; do mkdir -p "$O/$s"; for ((k=0;k<J;k++)); do build/forge/forge_wardrobe.exe -who $s -out "$O/$s" -stand build/forge/newbody/${s}${MAP:-4}/stand.bin ${ITEMS:+-items $ITEMS} -shard $k/$J > $L/$s.$k.log 2>&1 & done; wait; done
grep -hv "^ok" $L/*.log; echo "$(cat $L/*.log | grep -c '^ok') garments, $(du -sm "$O" | cut -f1) MB"
