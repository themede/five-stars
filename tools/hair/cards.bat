@echo off
rem Cards made from strand hair, src\hair\HairCards.h: builds the test and runs it.  cards [build | run [diff]]
cd /d %~dp0..\..
if /i "%1"=="run" goto run
if exist build\forge\vcenv.txt (for /f "usebackq delims=" %%l in ("build\forge\vcenv.txt") do set "%%l") else call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not defined VULKAN_SDK for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
set "O=build\forge\obj_cards"
if not exist %O% mkdir %O%
cl /nologo /std:c++17 /EHsc /O2 /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /I"%VULKAN_SDK%\Include" tests\hair_cards.cpp src\hair\HairCards.cpp src\hair\HairAsset.cpp src\anim\Skeleton.cpp /Fo%O%\ /Fe:build\forge\hair_cards.exe /link /SUBSYSTEM:CONSOLE || exit /b 1
if /i "%1"=="build" exit /b 0
:run
build\forge\hair_cards.exe %2
exit /b
