@echo off
rem tools\street\view.bat : tests\street_view.cpp on the objects of build_city (tools\city\build.bat first), into build_city.
rem VIEW_NAME: an exe and objects of its own; VIEW_SRC: sources newer than build_city, compiled in their place.
cd /d "%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
if not defined VIEW_NAME set "VIEW_NAME=street_view"
set "OUT=build_city\view\%VIEW_NAME%"
if not exist %OUT% mkdir %OUT%
dir /s /b build_city\CMakeFiles\person.dir\src\*.obj | findstr /v /i "\\main.cpp.obj" > %OUT%\objs.rsp
for %%s in (%VIEW_SRC%) do (findstr /v /i /c:"\%%~nxs.obj" %OUT%\objs.rsp > %OUT%\less.rsp & move /y %OUT%\less.rsp %OUT%\objs.rsp >nul)
cl /nologo /std:c++17 /EHsc /O2 /MD /MP4 /W3 /DUNICODE /D_UNICODE /DNOMINMAX /I"%VULKAN_SDK%\Include" tests\street_view.cpp %VIEW_SRC% /Fo%OUT%\ /Fe:build_city\%VIEW_NAME%.exe @%OUT%\objs.rsp /link user32.lib gdi32.lib gdiplus.lib shell32.lib ole32.lib comctl32.lib winhttp.lib ws2_32.lib xaudio2.lib winmm.lib advapi32.lib
