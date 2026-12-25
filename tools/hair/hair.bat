@echo off
rem Strand hair, docs\anatomy\HAIR.md.  build grow | build look | build test, then  grow ... | look ... | test
cd /d %~dp0..\..
if /i "%1"=="grow" (shift & goto run_grow)
if /i "%1"=="look" (shift & goto run_look)
if /i "%1"=="test" (build\forge\hair_strands.exe & exit /b)
if /i not "%1"=="build" (echo build grow, build look, build test, grow, look, test & exit /b 1)
rem The environment forge saved: the script of Visual Studio itself can take minutes on a busy machine.
if exist build\forge\vcenv.txt (for /f "usebackq delims=" %%l in ("build\forge\vcenv.txt") do set "%%l") else call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not defined VULKAN_SDK for /d %%d in ("C:\VulkanSDK\*") do set "VULKAN_SDK=%%d"
set "O=build\forge\hair"
if not exist %O% mkdir %O%
set F=/nologo /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /I"%VULKAN_SDK%\Include"
set L=/link /SUBSYSTEM:CONSOLE build\forge\forge_core.lib build\forge\forge_engine.lib user32.lib gdi32.lib
if /i "%2"=="grow" cl %F% /MP /fp:fast tools\hair\grow.cpp src\hair\HairAsset.cpp /Fo%O%\ /Fe:build\forge\hair_grow.exe %L% & exit /b
if /i "%2"=="test" cl %F% tests\hair_strands.cpp src\hair\HairAsset.cpp /Fo%O%\ /Fe:build\forge\hair_strands.exe /link /SUBSYSTEM:CONSOLE & exit /b
if /i "%2"=="look" cl %F% /MP tools\hair\look.cpp src\hair\HairAsset.cpp src\render\StrandHair.cpp src\game\HeadHair.cpp src\game\Soldier.cpp src\game\Wardrobe.cpp src\render\BlockCompress.cpp src\game\Character.cpp src\anim\Locomotion.cpp /Fo%O%\ /Fe:build\forge\hair_look.exe %L% & exit /b
exit /b 1
:run_grow
set A=
:args_grow
if not "%~1"=="" (set A=%A% %1& shift & goto args_grow)
build\forge\hair_grow.exe %A%
exit /b
:run_look
set A=
:args_look
if not "%~1"=="" (set A=%A% %1& shift & goto args_look)
build\forge\hair_look.exe %A%
exit /b
