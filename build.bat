@echo off
setlocal enabledelayedexpansion

set "PF86=%ProgramFiles(x86)%"
set "VSWHERE=%PF86%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VS=%PF86%\Microsoft Visual Studio\18\BuildTools"

if not exist "%VS%\VC\Auxiliary\Build\vcvars64.bat" goto findvs
goto havevs

:findvs
if not exist "%VSWHERE%" goto novs
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VS=%%i"
if exist "%VS%\VC\Auxiliary\Build\vcvars64.bat" goto havevs

:novs
echo [build] Visual Studio C++ build tools not found.
exit /b 1

:havevs
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1

set "CMAKE=cmake"
where cmake >nul 2>nul || set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"

set "NINJA=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

set "CFG=%1"
if "%CFG%"=="" set "CFG=Release"

pushd "%~dp0"
"%CMAKE%" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=%CFG% -DCMAKE_MAKE_PROGRAM="%NINJA%"
if errorlevel 1 (popd & exit /b 1)
"%CMAKE%" --build build
if errorlevel 1 (popd & exit /b 1)
popd

echo.
echo [build] ok  -^>  build\person.exe
