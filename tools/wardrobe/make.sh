#!/bin/bash
# tools/wardrobe/make.sh [out] : every garment for both people, and the fabrics they share.
#   ITEMS=a,b only some; WHO="man"; JOBS=6 programs at a time; BODY=1 also remakes the body under the clothes.
cd "$(dirname "$0")/../.."; O=${1:-assets/character/wardrobe}; J=${JOBS:-6}; mkdir -p "$O" build_people
[ -n "$BODY" ] && tools/wardrobe/body.sh "$O"
[ -z "$ITEMS" ] && build/forge/forge_wardrobe.exe -fabrics "$O"
rm -f build_people/make.[0-9]*.log; : > build_people/make.log
for s in ${WHO:-man woman}; do mkdir -p "$O/$s"; for ((k=0;k<J;k++)); do build/forge/forge_wardrobe.exe -who $s -out "$O/$s" ${ITEMS:+-items $ITEMS} -shard $k/$J > build_people/make.$k.log 2>&1 & done; wait; cat build_people/make.[0-9]*.log >> build_people/make.log; done
rm -f "$O/fabrics_look.png"; grep -v "^ok" build_people/make.log; echo "$(grep -c '^ok' build_people/make.log) garments, $(du -sm "$O" | cut -f1) MB"
