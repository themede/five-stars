#!/bin/bash
# Every test of the city against one build of the game, to compare a change with what was before it.
#   bash tools/shapes/tests.sh lib <name>            build_shapes/<name>.lib from the objects in build/
#   bash tools/shapes/tests.sh run <name> [test ...]  links and runs them, three at a time; one line a test
#   bash tools/shapes/tests.sh cost <name>           how much geometry the parts hold with that library
#   bash tools/shapes/tests.sh diff <a> <b>           what one run says and the other does not
cd "$(dirname "$0")/../.." || exit 1
vs="/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC"; vs="$vs/$(ls "$vs" | tail -1)"
kit="/c/Program Files (x86)/Windows Kits/10"; kv=$(ls "$kit/Include" | tail -1); vk=$(ls -d /c/VulkanSDK/* | tail -1)
w() { cygpath -w "$1"; }
export INCLUDE="$(w "$vs/include");$(w "$kit/Include/$kv/ucrt");$(w "$kit/Include/$kv/um");$(w "$kit/Include/$kv/shared");$(w "$kit/Include/$kv/winrt")"
export LIB="$(w "$vs/lib/x64");$(w "$kit/Lib/$kv/ucrt/x64");$(w "$kit/Lib/$kv/um/x64")"
export PATH="$vs/bin/Hostx64/x64:$kit/bin/$kv/x64:$PATH" MSYS2_ARG_CONV_EXCL='*'
do=$1; name=$2; shift 2; d=build_shapes/tests_$name; mkdir -p "$d"
case $do in
lib)
    find build/CMakeFiles/person.dir/src -name "*.obj" | grep -v "/main.cpp.obj" | sed 's#/#\\#g' | sort > "$d/lib.rsp"
    lib /nologo "/OUT:build_shapes\\$name.lib" "@$(w "$d/lib.rsp")" | tail -3; ls -la build_shapes/"$name".lib ;;
run)
    flags="/nologo /std:c++17 /O2 /EHsc /MD /permissive- /W3 /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /I$(w "$vk/Include") /Itests"
    [ $# -gt 0 ] || set -- $(ls tests | sed -n 's/^\(\(ny\|kings\|queens\)_[a-z0-9_]*\)\.cpp$/\1/p' | grep -v _view)   # the viewers open a window
    one() {
        t=$1; s=$SECONDS
        cl $flags "tests\\$t.cpp" "/Fo$(w "$d")\\$t.obj" "/Fe$(w "$d")\\$t.exe" /link /subsystem:console "build_shapes\\$name.lib" xaudio2.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib > "$d/$t.build" 2>&1 \
            || { echo "$t DOES NOT LINK: $(grep -a error "$d/$t.build" | head -1 | cut -c1-140)" | tee "$d/$t.line"; return; }
        b=$((SECONDS - s)); timeout ${TL:-280} "$d/$t.exe" > "$d/$t.log" 2>&1; rc=$?
        rm -f "$d/$t.exe" "$d/$t.obj"
        echo "$t rc=$rc fails=$(grep -acE 'FAIL' "$d/$t.log") $((SECONDS - s - b))s :: $(tail -n1 "$d/$t.log" | tr -d '\r' | cut -c1-110)" | tee "$d/$t.line"
    }
    n=0; for t in "$@"; do one "$t" & n=$((n + 1)); [ $n -ge 3 ] && { wait -n; n=$((n - 1)); }; done; wait ;;
cost)                                                 # what all the parts weigh, and what is drawn from a few places
    cl /nologo /std:c++17 /O2 /EHsc /MD /permissive- /W3 /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE "/I$(w "$vk/Include")" 'tools\shapes\cost.cpp' "/Fo$(w "$d")\\cost.obj" "/Fe$(w "$d")\\cost.exe" /link /subsystem:console "build_shapes\\$name.lib" xaudio2.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib | grep -a "error\|unresolved"
    "$d/cost.exe" $1; rm -f "$d"/cost.* ;;
diff)
    for f in "$d"/*.line; do t=$(basename "$f" .line); o=build_shapes/tests_$1/$t
        [ "$(sed 's/ [0-9]*s ::/ ::/' "$f")" = "$(sed 's/ [0-9]*s ::/ ::/' "$o.line" 2>/dev/null)" ] || { echo "- $(cat "$f")"; echo "+ $(cat "$o.line" 2>/dev/null)"; }
    done ;;
esac
