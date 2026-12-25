@echo off
rem Builds the texture generator. Run: build_roads\roads_gen.exe build_roads\raw
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "OUT=%HERE%..\..\build_roads"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
cl /nologo /std:c++17 /EHsc /O2 /fp:fast /W3 "%HERE%main.cpp" /Fo"%OUT%\obj\\" /Fe:"%OUT%\roads_gen.exe" || exit /b 1
