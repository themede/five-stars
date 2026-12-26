#!/bin/bash
# quick.sh <source pattern> <test> [test ...] : like test.sh for a stream that builds the same new
# sources again and again. Compiles only what changed, and calls the compiler directly: vcvars64.bat
# takes minutes on a busy computer. Tests run side by side, at most three. Example:
#   bash tools/city/quick.sh 'src/game/Trade*.cpp' trade_market trade_bank
cd "$(dirname "$0")/../.." || exit 1
pat=$1; shift
lib=build_city/all.lib; [ -f $lib ] || lib=${CITY_LIB:-/c/projects/person/.claude/worktrees/ny-merge/build_ny/base.lib}
vs="/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC"; vs="$vs/$(ls "$vs" | tail -1)"
kit="/c/Program Files (x86)/Windows Kits/10"; kv=$(ls "$kit/Include" | tail -1); vk=$(ls -d /c/VulkanSDK/* | tail -1)
w() { cygpath -w "$1"; }
export INCLUDE="$(w "$vs/include");$(w "$kit/Include/$kv/ucrt");$(w "$kit/Include/$kv/um");$(w "$kit/Include/$kv/shared");$(w "$kit/Include/$kv/winrt")"
export LIB="$(w "$vs/lib/x64");$(w "$kit/Lib/$kv/ucrt/x64");$(w "$kit/Lib/$kv/um/x64")"
export PATH="$vs/bin/Hostx64/x64:$kit/bin/$kv/x64:$PATH" MSYS2_ARG_CONV_EXCL='*'
flags="/nologo /std:c++17 /O2 /EHsc /MD /permissive- /W4 /WX /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /I$(w "$vk/Include") /Itests"
o=build_test/quick; mkdir -p $o
# An object is old when its source or any header of the stream is newer.
newest=$(ls -t $(for p in $pat; do echo "${p%.cpp}.h"; done) src/game/Shops.h 2>/dev/null | head -1)
todo=; objs=
for f in $pat; do
    b=$o/$(basename "${f%.cpp}").obj; objs="$objs $(w $b)"
    [ "$b" -nt "$f" ] && { [ -z "$newest" ] || [ "$b" -nt "$newest" ]; } || todo="$todo $(w $f)"
done
if [ -n "$todo" ]; then
    cl $flags /MP5 /c $todo "/Fo$(w $o)\\" > $o/build.log 2>&1 || { grep -aE "error|warning" $o/build.log | sort -u | head -${LINES_MAX:-25} | cut -c1-230; echo "DOES NOT BUILD"; exit 1; }
fi
one() {
    t=$1; s=$SECONDS
    cl $flags /W3 /WX- tests/$t.cpp $objs "/Fo$(w $o)\\$t.obj" "/Fe$(w $o)\\$t.exe" /link /subsystem:console "$(w $lib)" xaudio2.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib > $o/$t.build 2>&1 || { grep -a error $o/$t.build | head -12 | cut -c1-230; echo "$t DOES NOT BUILD"; return 1; }
    b=$((SECONDS-s)); timeout ${TL:-280} $o/$t.exe > build_test/$t.log 2>&1; rc=$?
    grep -aE "FAIL" build_test/$t.log | head -20
    echo "$t rc=$rc built ${b}s ran $((SECONDS-s-b))s :: $(tail -n1 build_test/$t.log | cut -c1-110)"
    return $rc
}
bad=0; n=0
for t in "$@"; do one $t & n=$((n+1)); [ $((n%3)) = 0 ] && wait; done
wait
