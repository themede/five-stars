@echo off
rem used by test.sh: <test> <library> [sources]
cd /d "%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not exist build_test\%1 mkdir build_test\%1
if "%VULKAN_SDK%"=="" set "VULKAN_SDK=C:\VulkanSDK\1.4.363.1"
set T=%1
set L=%2
set S=
:next
shift
if "%2"=="" goto go
set "S=%S% %2"
goto next
:go
cl /nologo /std:c++17 /O2 /EHsc /MD /MP6 /permissive- /W3 /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE "/I%VULKAN_SDK%\Include" /Itests /Fobuild_test\%T%\ /Febuild_test\%T%\%T%.exe tests\%T%.cpp %S% /link /subsystem:console %L% xaudio2.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib
