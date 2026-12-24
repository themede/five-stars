@echo off
rem Builds the generator (city_trees_gen.exe) and the viewer (city_trees_view.exe).
rem   build.bat gen | view | quick (only the plants and the viewer) | all
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "HERE=%~dp0"
set "R=%HERE%..\..\src"
if "%OUT%"=="" set "OUT=%HERE%..\..\build_trees"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
set "SH=%HERE%..\..\shaders\"
set "SH=%SH:\=/%"
set F=/nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS
if "%1"=="view" goto view
if "%1"=="quick" goto quick
cl %F% /W0 /fp:fast "%HERE%gen.cpp" /Fo"%OUT%\gen.obj" || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE "%OUT%\gen.obj" /OUT:"%OUT%\city_trees_gen.exe" || exit /b 1
if "%1"=="gen" goto done
:view
cl %F% /W0 /MP /DPM_SHADER_DIR=L\"%SH%\" "%R%\core\Window.cpp" "%R%\render\*.cpp" "%R%\anim\Skeleton.cpp" "%R%\anim\AnimalRig.cpp" "%R%\game\Physique.cpp" "%R%\world\Wind.cpp" "%R%\world\Water*.cpp" "%R%\world\Roads.cpp" "%R%\world\RoadsLayout.cpp" "%R%\world\Sidewalks.cpp" /Fo"%OUT%\obj\\" || exit /b 1
:quick
cl %F% /W4 /WX /permissive- "%R%\world\Vegetation.cpp" "%R%\world\VegetationRender.cpp" /Fo"%OUT%\obj\\" || exit /b 1
cl %F% /W0 "%HERE%view.cpp" /Fo"%OUT%\obj\\" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup "%OUT%\obj\*.obj" /OUT:"%OUT%\city_trees_view.exe" d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib || exit /b 1
:done
echo [city_trees] ok
