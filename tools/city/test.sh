#!/bin/bash
# test.sh <test> [changed or new sources ...] : builds tests/<test>.cpp and runs it (seconds: TL, 280).
# Everything that is not named comes out of a library, so no build of the game is needed:
# build_city's own once lib.sh has made it, else the one CITY_LIB points to. After a change of
# a header that others include, name those sources as well, or make your own library.
cd "$(dirname "$0")/../.." || exit 1
t=$1; shift; s=$SECONDS
lib=build_city/all.lib
[ -f $lib ] || lib=${CITY_LIB:-/c/projects/person/.claude/worktrees/ny-merge/build_ny/base.lib}
x=; for f in "$@"; do x="$x $(cygpath -w "$f")"; done
mkdir -p build_test; rm -f build_test/$t/$t.exe
MSYS2_ARG_CONV_EXCL='*' cmd /c "tools\\city\\test.bat $t $(cygpath -w "$lib")$x" > build_test/$t.build 2>&1
[ -f build_test/$t/$t.exe ] || { echo "$t DOES NOT BUILD"; grep -a "error" build_test/$t.build | head -${LINES_MAX:-20} | cut -c1-240; exit 1; }
timeout ${TL:-280} build_test/$t/$t.exe > build_test/$t.log 2>&1; rc=$?
grep -aE "FAIL|FAILED" build_test/$t.log | head -30
echo "$t rc=$rc $((SECONDS-s))s :: $(tail -n1 build_test/$t.log | cut -c1-110)"
exit $rc
