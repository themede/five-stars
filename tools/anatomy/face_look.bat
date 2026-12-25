@echo off
rem Builds tools\anatomy\face_look.cpp when asked (first argument "build"), else runs it with the arguments given.
cd /d %~dp0..\..
if /i not "%1"=="build" (build\forge\face_look.exe %* & exit /b)
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /fp:fast tools\anatomy\face_look.cpp /Fobuild\forge\recipes\face_look.obj && link /nologo /SUBSYSTEM:CONSOLE build\forge\recipes\face_look.obj build\forge\forge_core.lib build\forge\forge_engine.lib /OUT:build\forge\face_look.exe user32.lib gdi32.lib
