@echo off
rem Builds the car generator. Run city_cars.exe <outdir> [-atlas] [-only name].
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "OUT=%~1"
if "%OUT%"=="" set "OUT=%HERE%..\..\build\city_cars"
if not exist "%OUT%" mkdir "%OUT%"
cl /nologo /std:c++17 /EHsc /O2 /W0 /bigobj /fp:fast /DNOMINMAX "%HERE%main.cpp" /Fo"%OUT%\\" /Fe:"%OUT%\city_cars.exe" || exit /b 1
echo [city_cars] ok
