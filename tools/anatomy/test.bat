@echo off
rem Builds only forge\tests\anatomy.cpp (the libraries must exist: forge\build.bat libs), then runs it with the arguments given.
cd /d %~dp0..\..
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /fp:fast forge\tests\anatomy.cpp /Fobuild\forge\recipes\test_anatomy.obj && link /nologo /SUBSYSTEM:CONSOLE build\forge\recipes\test_anatomy.obj build\forge\forge_core.lib build\forge\forge_engine.lib /OUT:build\forge\forge_test_anatomy.exe user32.lib gdi32.lib
if errorlevel 1 exit /b 1
build\forge\forge_test_anatomy.exe %*
