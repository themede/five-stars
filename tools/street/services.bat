@echo off
rem tools\street\services.bat : tests\services_people.cpp on the objects of build_city (tools\city\build.bat first); runs it.
cd /d "%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
set "OUT=build_city\view\services"
if not exist %OUT% mkdir %OUT%
dir /s /b build_city\CMakeFiles\person.dir\src\*.obj | findstr /v /i "\\main.cpp.obj" > %OUT%\objs.rsp
cl /nologo /std:c++17 /EHsc /O2 /MD /W3 /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" tests\services_people.cpp /Fo%OUT%\ /Fe:build_city\services_people.exe @%OUT%\objs.rsp /link user32.lib gdi32.lib gdiplus.lib shell32.lib ole32.lib comctl32.lib winhttp.lib ws2_32.lib xaudio2.lib winmm.lib advapi32.lib && build_city\services_people.exe
