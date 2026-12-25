@echo off
setlocal enabledelayedexpansion

rem Only 70% of the cores, so the computer stays usable (CLAUDE.md).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\load\cap.ps1" -Parent >nul 2>nul
set /a JOBS=NUMBER_OF_PROCESSORS*7/10
if %JOBS% lss 1 set JOBS=1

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

rem "build.bat Release package": the build that is handed out, in its own folder.
set "OUT=build"
set "PKG=OFF"
if /i "%2"=="package" (set "OUT=build_pkg" & set "PKG=ON")

pushd "%~dp0"
"%CMAKE%" -S . -B %OUT% -G Ninja -DPM_PACKAGE=%PKG% -DCMAKE_BUILD_TYPE=%CFG% -DCMAKE_MAKE_PROGRAM="%NINJA%"
if errorlevel 1 (popd & exit /b 1)
"%CMAKE%" --build %OUT% --parallel %JOBS%
if errorlevel 1 (popd & exit /b 1)
popd

echo.
echo [build] ok  -^>  %OUT%\person.exe
