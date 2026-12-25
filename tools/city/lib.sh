#!/bin/bash
# lib.sh : build_city/all.lib out of the objects of the last build of the game, for test.sh
cd "$(dirname "$0")/../.." || exit 1
find build_city/CMakeFiles/person.dir/src -name "*.obj" | grep -v "/main.cpp.obj" | sed 's#/#\\#g' | sort > build_city/lib.rsp
printf '@echo off\r\ncall "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul 2>nul\r\nlib /nologo /OUT:build_city\\all.lib @build_city\\lib.rsp\r\n' > build_city/lib.bat
cmd //c "build_city\\lib.bat" | tail -3; ls -la build_city/all.lib
