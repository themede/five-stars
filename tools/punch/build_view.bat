@echo off
rem build_punch\punch_view_<name>.exe : tests\punch_view.cpp on the forge's engine library (forge\build.bat libs).
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cd /d "%~dp0..\.."
if not defined VULKAN_SDK for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
if not exist build_punch\vobj_%1 mkdir build_punch\vobj_%1
cl /nologo /std:c++17 /EHsc /O2 /W3 /MP /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" tests\punch_view.cpp src\game\Soldier.cpp src\render\MeshBuilder.cpp src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp src\body\BodyTypes.cpp src\body\HitReact.cpp src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp /Fobuild_punch\vobj_%1\ /Fe:build_punch\punch_view_%1.exe /link build\forge\forge_engine.lib user32.lib gdi32.lib gdiplus.lib
