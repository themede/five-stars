@echo off
rem Builds forge\tests\fitness_volume.cpp (the libraries must exist: forge\build.bat libs) and runs it with the arguments given.
cd /d %~dp0..\..
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not exist build\forge\fitness mkdir build\forge\fitness
cl /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /fp:fast forge\tests\fitness_volume.cpp src\game\Fitness.cpp src\game\BodyMass.cpp src\game\Person.cpp src\anim\BodyPlan.cpp /Fobuild\forge\fitness\ && link /nologo /SUBSYSTEM:CONSOLE build\forge\fitness\*.obj build\forge\forge_core.lib build\forge\forge_engine.lib /OUT:build\forge\forge_test_fitness_volume.exe user32.lib gdi32.lib
if errorlevel 1 exit /b 1
build\forge\forge_test_fitness_volume.exe %*
