@echo off
rem Builds the forge.
rem   build.bat            engine lib, core lib, the forge program and every recipe
rem   build.bat libs       just the two libraries
rem   build.bat cli        just the forge program (forge\cli\forge.cpp), libs must exist
rem   build.bat soldier    just one recipe (forge\recipes\*\soldier.cpp), libs must exist
rem   build.bat tests      libs, then every forge\tests\*.cpp as forge_test_<name>.exe
rem Output in build\forge: forge_engine.lib, forge_core.lib, forge.exe, forge_<recipe>.exe
rem The forge program builds recipes itself (forge look / watch); this file is
rem for the libraries, the program and a clean build of everything.
setlocal enabledelayedexpansion
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\src"
set "OUT=%HERE%..\build\forge"
if not exist "%OUT%\engine" mkdir "%OUT%\engine"
if not exist "%OUT%\core" mkdir "%OUT%\core"
if not exist "%OUT%\recipes" mkdir "%OUT%\recipes"
set "SH=%HERE%..\shaders\"
set "SH=%SH:\=/%"
rem Vulkan headers: VULKAN_SDK, else the newest C:\VulkanSDK\*. The loader and
rem dxcompiler.dll are opened at run time, so nothing from the SDK is linked.
if not defined VULKAN_SDK for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
if not exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" (echo [forge] Vulkan SDK not found, set VULKAN_SDK & exit /b 1)
set BASE=/nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I"%VULKAN_SDK%\Include"
rem The core and the recipes use /fp:fast: the shipped soldier maps were baked with it.
set FAST=%BASE% /W3 /fp:fast

if /i "%1"=="" goto libs
if /i "%1"=="libs" goto libs
if /i "%1"=="tests" goto libs
if /i "%1"=="cli" goto cli
goto recipes

:libs
cl %BASE% /W0 /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\gpu\Vk.cpp" "%R%\gpu\Gfx.cpp" "%R%\gpu\RayScene.cpp" "%R%\render\Renderer.cpp" "%R%\render\GpuProfiler.cpp" "%R%\render\ShaderUtil.cpp" "%R%\render\PostFX.cpp" "%R%\render\RtEffects.cpp" "%R%\render\IBL.cpp" "%R%\render\Textures.cpp" "%R%\render\SSAO.cpp" "%R%\render\Shadows.cpp" "%R%\render\Surface.cpp" "%R%\render\BlockCompress.cpp" "%R%\render\Png.cpp" "%R%\render\Jpeg.cpp" "%R%\render\DevUI.cpp" "%R%\render\UiMarks.cpp" "%R%\render\Lighting.cpp" "%R%\anim\Skeleton.cpp" "%R%\anim\Hands.cpp" "%R%\game\Physique.cpp" /Fo"%OUT%\engine\\" || exit /b 1
lib /nologo /OUT:"%OUT%\forge_engine.lib" "%OUT%\engine\*.obj" || exit /b 1
cl %FAST% /MP "%HERE%core\*.cpp" "%HERE%lib\parts\*.cpp" /Fo"%OUT%\core\\" || exit /b 1
lib /nologo /OUT:"%OUT%\forge_core.lib" "%OUT%\core\*.obj" || exit /b 1
echo [forge] libs ok
if /i "%1"=="libs" exit /b 0
if /i "%1"=="tests" goto tests

:cli
cl %FAST% "%HERE%cli\forge.cpp" /Fo"%OUT%\recipes\forge_cli.obj" || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE "%OUT%\recipes\forge_cli.obj" "%OUT%\forge_core.lib" "%OUT%\forge_engine.lib" /OUT:"%OUT%\forge.exe" user32.lib gdi32.lib || exit /b 1
echo [forge] forge.exe
if /i "%1"=="cli" exit /b 0

:recipes
set FOUND=0
for /r "%HERE%recipes" %%f in (*.cpp) do (
    set "NAME=%%~nf"
    if /i "%1"=="" call :one "%%f" !NAME! || exit /b 1
    if /i "%1"=="!NAME!" call :one "%%f" !NAME! || exit /b 1
)
if "%FOUND%"=="0" if not "%1"=="" echo [forge] no recipe called %1 & exit /b 1
exit /b 0

:tests
for %%f in ("%HERE%tests\*.cpp") do (
    cl %FAST% "%%f" /Fo"%OUT%\recipes\test_%%~nf.obj" || exit /b 1
    link /nologo /SUBSYSTEM:CONSOLE "%OUT%\recipes\test_%%~nf.obj" "%OUT%\forge_core.lib" "%OUT%\forge_engine.lib" /OUT:"%OUT%\forge_test_%%~nf.exe" user32.lib gdi32.lib || exit /b 1
    echo [forge] forge_test_%%~nf.exe
)
exit /b 0

:one
set FOUND=1
cl %FAST% "%~1" /Fo"%OUT%\recipes\%2.obj" || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE "%OUT%\recipes\%2.obj" "%OUT%\forge_core.lib" "%OUT%\forge_engine.lib" /OUT:"%OUT%\forge_%2.exe" user32.lib gdi32.lib || exit /b 1
echo [forge] forge_%2.exe
exit /b 0
