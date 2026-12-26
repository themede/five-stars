@echo off
rem build\wardrobe.exe : tests\wardrobe.cpp on the engine library that forge\build.bat makes.
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cd /d "%~dp0..\.."
for /d %%d in ("C:\VulkanSDK\*") do if not defined VULKAN_SDK set "VULKAN_SDK=%%d"
if not exist build\tobj mkdir build\tobj
cl /nologo /c /std:c++17 /EHsc /O2 /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" tests\wardrobe.cpp /Fobuild\tobj\wardrobe_test.obj
cl /nologo /std:c++17 /EHsc /O2 /MP /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" src\game\Wardrobe.cpp src\game\WardrobeFit.cpp src\game\Save.cpp src\render\BlockCompress.cpp src\render\MeshBuilder.cpp build\tobj\wardrobe_test.obj /Fobuild\tobj\ /Fe:build\wardrobe.exe /link build\forge\forge_engine.lib user32.lib gdi32.lib
