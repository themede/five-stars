@echo off
rem build_people\people_view.exe : tests\people_view.cpp on the forge's engine library.
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cd /d "%~dp0..\.."
if not defined VULKAN_SDK for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
if not exist build_people\obj mkdir build_people\obj
cl /nologo /std:c++17 /EHsc /O2 /W3 /MP /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" tests\people_view.cpp src\game\Soldier.cpp src\game\Wardrobe.cpp src\game\WardrobeFit.cpp src\render\BlockCompress.cpp src\render\MeshBuilder.cpp /Fobuild_people\obj\ /Fe:build_people\people_view.exe /link build\forge\forge_engine.lib user32.lib gdi32.lib gdiplus.lib
