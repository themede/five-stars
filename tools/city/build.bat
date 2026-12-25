@echo off
rem tools\city\build.bat : the whole game into build_city\person.exe
cd /d "%~dp0..\.."
set "VS=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "CMAKE=cmake"
where cmake >nul 2>nul || set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"
if not exist build_city\build.ninja "%CMAKE%" -S . -B build_city -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM="%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
"%CMAKE%" --build build_city -j 8
